/***************************************************************************
 *
 * Copyright 2023-2024
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_protocol_manager.cpp*/
/*brief: 调度层 可以调用业务层的接口比如电量组包，不要直接调用功能层接口，封装的接口可供业务层和其它模块使用如BT/Audio*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "ux_bt.h"
#include "ux_sdk_adapt.h"
#include "system.h"
#include "ux_key.h"
#include "ota_control.h"
#include "app_ibrt_customif_cmd.h"
#include "app_ble.h"
#include "bes_gap_api.h"
#include "app_tws_ibrt.h"
#include "ux_main.h"
#include "app_hfp.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

#include "bts_core_if.h"

static ux_app_protocol_interface_t current_protocol_interface;
static device_connect_timer_ctx_t g_device_connect_timer_ctx = {0};
bool g_ux_app_gatt_sync_enabled = true;

void ux_app_protocol_manager_init()
{
    APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_init ");

    current_protocol_interface.spp_client_init = ux_app_common_spp_init;
    current_protocol_interface.gatt_service_init = ux_app_common_gatt_init;
    current_protocol_interface.ble_adv_init = ux_app_common_adv_init;

    if (current_protocol_interface.spp_client_init)
    {
        current_protocol_interface.spp_client_init();
    }

    if (current_protocol_interface.gatt_service_init)
    {
        current_protocol_interface.gatt_service_init();
    }

    if (current_protocol_interface.ble_adv_init)
    {
        current_protocol_interface.ble_adv_init();
    }
    
    ux_app_protocol_manager_start_timer_print_info();
    app_bt_mobile_connection_status_callback_register(ux_app_protocol_manager_mobile_connection_cb);
}

bool ux_app_protocol_manager_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bool is_sent = false;
    bool ret = false;

    if (bt_get_tws_role() == TWS_SLAVE_ROLE)
    {
        APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_send_data: slave can't send data\n");
        return false;
    }

    // 1. 尝试通过 GATT 发送数据
    for (size_t i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        if (memcmp(&gatt_channels[i].connect_info.remote, &remote, sizeof(bt_bdaddr_t)) == 0 &&
            gatt_channels[i].connect_info.is_connected)
        {
            ret = ux_app_gatt_server_send_data(remote, ptrData, length);
            if (!ret)
            {
                APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_send_data: send response via GATT error\n");
                return false;
            }
            is_sent = true;
            break;
        }
    }

    // 2. 如果没通过GATT发送成功，再尝试通过SPP发送数据
    if (!is_sent)
    {
        for (size_t i = 0; i < SPP_CLIENT_MAX_CHANNELS; i++)
        {
            if (spp_channels[i].channel && spp_channels[i].is_connected &&
                memcmp(&spp_channels[i].channel->remote, &remote, sizeof(bt_bdaddr_t)) == 0)
            {
                ret = ux_app_spp_client_send_data(remote, ptrData, length);
                if (!ret)
                {
                    APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_send_data: send response via SPP error\n");
                    return false;
                }
                is_sent = true;
                break;
            }
        }
    }

    // 3. 如果没有通过任一通道发送数据，则返回false
    if (!is_sent)
    {
        APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_send_data: no connected channel found\n");
        return false;
    }

    return true;
}

bool ux_app_protocol_manager_print_bt_addr(const bt_bdaddr_t *addr, char *buffer, size_t buffer_size)
{
    if (addr == NULL || buffer == NULL)
    {
        APP_LOG_DBG(0, "APP_MNG printf addr invalid parameter \n");
        return false;
    }

    if (buffer_size < BT_ADDR_STR_LEN)
    {
        APP_LOG_DBG(0, " APP_MNG printf addr buffer too small \n");
        return false;
    }

    int ret = snprintf(buffer, buffer_size, "%02X:%02X:%02X:%02X:%02X:%02X",
                       addr->address[0], addr->address[1],
                       addr->address[2], addr->address[3],
                       addr->address[4], addr->address[5]);

    if (ret < 0 || ret >= (int)buffer_size)
    {
        APP_LOG_DBG(0, "APP_MNG printf addr snprintf failed \n");
        return false;
    }

    return true;
}

void ux_app_protocol_manager_print_all_device_info(void)
{
    int mobile_record_cnt = 0;
    uint8_t connected = 0;
    uint8_t nameLen = 0;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    char paired_device_name[32] = {0};
    char print_addr_str[18] = {0};
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record(); // get mobile link count

    for (int i = 0; i < 8; i++) // nv record 8 max
    {
        nv_record_enum_dev_records(i, &record);
        link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);
        app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
        connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);

        if (ux_app_protocol_manager_print_bt_addr(&record.bdAddr, print_addr_str, sizeof(print_addr_str)))
        {
            if (link_type == MOBILE_LINK)
            {
                curr_device = bt_adapter_get_connected_device_byaddr(&record.bdAddr);
                if (curr_device != NULL)
                {
                    // if acl connected, print device id and acl conn handle
                    APP_LOG_DBG(0, "APP_MNG dev[%d] connected:%d d[%d] hdl:%04x %s %s \n", i, connected, curr_device->device_id, curr_device->acl_conn_hdl, print_addr_str, paired_device_name);
                }
                else
                {
                    APP_LOG_DBG(0, "APP_MNG dev[%d] connected:%d %s %s \n", i, connected, print_addr_str, paired_device_name);
                }
            }
        }

        if (MOBILE_LINK == link_type)
        {
            mobile_record_cnt++;
        }

        if (mobile_record_cnt == paired_dev_count)
        {
            break; // all mobile info has been printed
        }
    }
}

bool ux_app_protocol_manager_is_mobile_link_connected(void)
{
    int mobile_record_cnt = 0;
    uint8_t connected = 0;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record();

    APP_LOG_DBG(0, "ux_app_protocol_manager_is_mobile_link_connected paired_dev_count:%d", paired_dev_count);

    if (paired_dev_count == 0)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_is_mobile_link_connected no paired mobile device");
        return false;
    }

    for (int i = 0; i < 8; i++)
    {
        if (nv_record_enum_dev_records(i, &record) == BT_STS_SUCCESS)
        {
            link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);

            if (link_type == MOBILE_LINK)
            {

                connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);

                if (connected)
                {
                    APP_LOG_DBG(0, "ux_app_protocol_manager_is_mobile_link_connected found connected mobile %02x:%02x:%02x:%02x:%02x:%02x",
                                record.bdAddr.address[0], record.bdAddr.address[1], record.bdAddr.address[2],
                                record.bdAddr.address[3], record.bdAddr.address[4], record.bdAddr.address[5]);
                    return true;
                }

                mobile_record_cnt++;
                if (mobile_record_cnt == paired_dev_count)
                {
                    break;
                }
            }
        }
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_is_mobile_link_connected no connected mobile link");
    return false;
}

// 指定地址的SPP是否连接
bool ux_app_protocol_manager_is_spp_connected_by_addr(bt_bdaddr_t *addr)
{
    for (size_t i = 0; i < SPP_CLIENT_MAX_CHANNELS; i++)
    {
        if (spp_channels[i].channel && spp_channels[i].is_connected &&
            memcmp(&spp_channels[i].channel->remote, addr, sizeof(bt_bdaddr_t)) == 0)
        {
            APP_LOG_DBG(0, "APP_MNG SPP is_connected by addr:%02x:%02x:%02x:%02x:%02x:%02x \n", addr->address[0], addr->address[1], addr->address[2], addr->address[3], addr->address[4], addr->address[5]);
            return true;
        }
    }
    return false;
    APP_LOG_DBG(0, "APP_MNG SPP not connected by addr \n");
}

// 指定地址的GATT是否连接
bool ux_app_protocol_manager_is_gatt_connected_by_addr(bt_bdaddr_t *addr)
{
    for (size_t i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        if (memcmp(&gatt_channels[i].connect_info.remote, addr, sizeof(bt_bdaddr_t)) == 0 &&
            gatt_channels[i].connect_info.is_connected)
        {
            APP_LOG_DBG(0, "APP_MNG GATT is_connected by addr:%02x:%02x:%02x:%02x:%02x:%02x \n", addr->address[0], addr->address[1], addr->address[2], addr->address[3], addr->address[4], addr->address[5]);
            return true;
        }
    }
    return false;
    APP_LOG_DBG(0, "APP_MNG GATT not connected by addr \n");
}

// spp是否连接如果存在连接则返回true和连接的地址
bool ux_app_protocol_manager_is_spp_connected(bt_bdaddr_t *addr)
{
    for (size_t i = 0; i < SPP_CLIENT_MAX_CHANNELS; i++)
    {
        if (spp_channels[i].channel && spp_channels[i].is_connected)
        {
            if (addr != NULL)
            {
                memcpy(addr, &spp_channels[i].channel->remote, sizeof(bt_bdaddr_t));
            }

            APP_LOG_DBG(0, "APP_MNG SPP connected addr:%02x:%02x:%02x:%02x:%02x:%02x \n", spp_channels[i].channel->remote.address[0], spp_channels[i].channel->remote.address[1],
                        spp_channels[i].channel->remote.address[2], spp_channels[i].channel->remote.address[3], spp_channels[i].channel->remote.address[4], spp_channels[i].channel->remote.address[5]);
            return true;
        }
    }
    return false;
}

// gatt是否连接如果存在连接则返回true和连接的地址
bool ux_app_protocol_manager_is_gatt_connected(bt_bdaddr_t *addr)
{
    for (size_t i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        if (gatt_channels[i].connect_info.is_connected)
        {
            if (addr != NULL)
            {
                memcpy(addr, &gatt_channels[i].connect_info.remote, sizeof(bt_bdaddr_t));
            }

            APP_LOG_DBG(0, "APP_MNG GATT connected addr:%02x:%02x:%02x:%02x:%02x:%02x \n", gatt_channels[i].connect_info.remote.address[0], gatt_channels[i].connect_info.remote.address[1],
                        gatt_channels[i].connect_info.remote.address[2], gatt_channels[i].connect_info.remote.address[3], gatt_channels[i].connect_info.remote.address[4], gatt_channels[i].connect_info.remote.address[5]);
            return true;
        }
    }
    return false;
}

bool ux_app_protocol_manager_is_app_connected(bt_bdaddr_t *addr)
{
    if (ux_app_protocol_manager_is_spp_connected(addr))
    {
        return true;
    }
    else if (ux_app_protocol_manager_is_gatt_connected(addr))
    {
        return true;
    }

    APP_LOG_DBG(0, "APP_MNG APP not connected \n");
    return false;
}

bt_bdaddr_t ux_app_protocol_manager_get_remote_gatt_addr(void)
{
    bt_bdaddr_t gatt_remote_addr = {0};
    uint8_t connected = 0;
    uint8_t nameLen = 0;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record();
    int mobile_record_cnt = 0;
    char paired_device_name[32] = {0};

    // APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr paird_dev_count:%d \n", paired_dev_count);

    // 遍历所有配对设备记录
    for (int i = 0; i < 8; i++) // nv记录最多8个设备
    {
        if (nv_record_enum_dev_records(i, &record) == BT_STS_SUCCESS)
        {
            link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);

            if (MOBILE_LINK == link_type)
            {
                app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
                connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);
                // APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr mobile addr found \n");

                if (connected)
                {
                    if (app_bt_check_is_ios_device(&record.bdAddr))
                    {
                        memcpy(&gatt_remote_addr, &record.bdAddr, sizeof(bt_bdaddr_t));
                        // APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr gatt addr found \n");

#if 0 // 调试使用
                        APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr ios addr:%02x:%02x:%02x:%02x:%02x:%02x \n",
                                    gatt_remote_addr.address[0], gatt_remote_addr.address[1], gatt_remote_addr.address[2],
                                    gatt_remote_addr.address[3], gatt_remote_addr.address[4], gatt_remote_addr.address[5]);
                        APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr ios name:%s \n", paired_device_name);
#endif

                        return gatt_remote_addr;
                    }
                }

                mobile_record_cnt++;
                if (mobile_record_cnt == paired_dev_count)
                {
                    break; // 所有移动设备记录已处理完毕
                }
            }
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr get record failed \n");
            continue;
        }
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_get_remote_gatt_addr: no gatt device \n");
    return gatt_remote_addr; // 返回GATT连接的地址，但未在配对列表中找到对应设备
}

bool ux_app_protocol_manager_notify_battery_level(void)
{
    return ux_app_common_notify_battery_level();
}

bool ux_app_protocol_manager_notify_left_battery_level(void)
{
    return ux_app_common_notify_left_battery_level();
}

bool ux_app_protocol_manager_notify_box_battery_level(void)
{
    return ux_app_common_notify_box_battery_level();
}

bool ux_app_protocol_manager_notify_anc_mode(void)
{
    return ux_app_common_notify_anc_mode();
}

bool ux_app_protocol_manager_notify_spatial_sound(void)
{
    return ux_app_common_notify_spatial_sound();
}

bool ux_app_protocol_manager_notify_eq_mode(void)
{
    return ux_app_common_notify_eq_mode();
}

bool ux_app_protocol_manager_notify_dynamic_sound(void)
{
    return ux_app_common_notify_dynamic_sound();
}

void ux_app_protocol_manager_notify_ota_failed(void)
{
    ux_app_common_notify_ota_failed();
}

bool ux_app_protocol_manager_notify_paired_list(void)
{
    return ux_app_common_notify_paired_list();
}

bool ux_app_protocol_manager_notify_multipoint_switch(void)
{
    return ux_app_common_notify_multipoint_switch();
}

bool ux_app_protocol_manager_notify_device_mac(void)
{
    return ux_app_common_notify_device_mac();
}

bool ux_app_protocol_manager_notify_low_latency_switch(void)
{
    return ux_app_common_notify_low_latency_switch();
}

bool ux_app_protocol_manager_notify_ldac_switch(void)
{
    return ux_app_common_notify_ldac_switch();
}

bool ux_app_protocol_manager_notify_button(key_event gesture)
{
    return ux_app_common_notify_button(gesture);
}

bool ux_app_protocol_manager_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success)
{
    return ux_app_common_notify_device_connected_state(addr, is_success);
}

bool ux_app_protocol_manager_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success)
{
    return ux_app_common_notify_device_disconnected_state(addr, is_success);
}

bool ux_app_protocol_manager_notify_factory_reset(void)
{
    return ux_app_common_notify_factory_reset();
}

bool ux_app_protocol_manager_notify_bt_state(bool is_connected)
{
    return ux_app_common_notify_bt_state(is_connected);
}

// 是否在通话中
bool ux_app_protocol_manager_is_in_call(void)
{
    HFCALL_MACHINE_ENUM hfcall_machine = bt_get_hfcall_machine();
    APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_is_in_call hfcall_machine:%d \n", hfcall_machine);
    APP_LOG_DBG(0, "APP_MNG ux_app_protocol_manager_is_in_call is_call_active:%d \n", btapp_hfp_is_call_active());
    if (hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
    {
        return true;
    }
    else
    {
        return false;
    }
}

// 打印用户按键信息
void ux_app_protocol_manager_printf_user_key_info(void)
{
    APP_LOG_DBG(0, "===== KEY_DBG USER KEY CONFIG=====");

    for (uint8_t ear = 0; ear < 2; ear++) // 遍历左右耳
    {
        APP_LOG_DBG(0, "KEY_DBG EAR %d (0=LEFT, 1=RIGHT):", ear);
        // 打印单击事件 (KEY_CLICK_EVENT = 0)
        uint32_t click_val = g_user_key_cfg.ear_role[ear].key_attr[KEY_CLICK_EVENT].key_val;
        uint16_t click_rsp = g_user_key_cfg.ear_role[ear].key_attr[KEY_CLICK_EVENT].key_rsp;
        APP_LOG_DBG(0, "KEY_DBG key_event:%d(CLICK) key_val:0x%x key_rsp:0x%x", KEY_CLICK_EVENT, click_val, click_rsp);

        // 打印双击事件 (KEY_DOUBLECLICK_EVENT = 1)
        uint32_t doubleclick_val = g_user_key_cfg.ear_role[ear].key_attr[KEY_DOUBLECLICK_EVENT].key_val;
        uint16_t doubleclick_rsp = g_user_key_cfg.ear_role[ear].key_attr[KEY_DOUBLECLICK_EVENT].key_rsp;
        APP_LOG_DBG(0, "KEY_DBG key_event:%d(DOUBLECLICK) key_val:0x%x key_rsp:0x%x", KEY_DOUBLECLICK_EVENT, doubleclick_val, doubleclick_rsp);

        // 打印三击事件 (KEY_TRIPLECLICK_EVENT = 2)
        uint32_t tripleclick_val = g_user_key_cfg.ear_role[ear].key_attr[KEY_TRIPLECLICK_EVENT].key_val;
        uint16_t tripleclick_rsp = g_user_key_cfg.ear_role[ear].key_attr[KEY_TRIPLECLICK_EVENT].key_rsp;
        APP_LOG_DBG(0, "KEY_DBG key_event:%d(TRIPLECLICK) key_val:0x%x key_rsp:0x%x", KEY_TRIPLECLICK_EVENT, tripleclick_val, tripleclick_rsp);

        // 打印长按事件 (KEY_LONGPRESS_EVENT = 5)
        uint32_t longpress_val = g_user_key_cfg.ear_role[ear].key_attr[KEY_LONGPRESS_EVENT].key_val;
        uint16_t longpress_rsp = g_user_key_cfg.ear_role[ear].key_attr[KEY_LONGPRESS_EVENT].key_rsp;
        APP_LOG_DBG(0, "KEY_DBG key_event:%d(LONGPRESS) key_val:0x%x key_rsp:0x%x", KEY_LONGPRESS_EVENT, longpress_val, longpress_rsp);
    }

    APP_LOG_DBG(0, "======KEY_DBG INFO======");
}

// 用于主从切换测试 仅主耳调用
void ux_app_protocol_manager_role_switch_cycle(void)
{
    APP_LOG_DBG(0, "APP_MNG role switch cycle \n");
    uint8_t role = bts_core_get_ui_role();
    if (role == TWS_UI_MASTER)
    {
        if (app_ui_user_role_switch(false))
        {
            APP_LOG_DBG(0, "APP_MNG role switch to slave success \n");
        }
        else
        {
            APP_LOG_DBG(0, "APP_MNG role switch to slave failed \n");
        }
    }
}

void ux_app_protocol_manager_print_common_info(void)
{
    // EQ_MODE_E eq_mode = (EQ_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);
    //APP_LOG_DBG(0, "print_cycle_info nv_is_multipoint:%d sdk_is_multipoint:%d \n", nv_userdata_get_connect_type(), app_ui_support_multipoint());
    ux_app_protocol_manager_role_switch_cycle();
    user_timer_ctrl_start((uint32_t)15000, (uint32_t)ux_app_protocol_manager_print_common_info, 0, 0, 0);
}

// 定时器打印常用信息
void ux_app_protocol_manager_start_timer_print_info(void)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_start_timer_print_info \n");
    // user_timer_ctrl_start((uint32_t)5000, (uint32_t)ux_app_protocol_manager_print_common_info, 0, 0, 0);
}

// 将指定地址反转大端->小端 或者 小端->大端
void ux_app_protocol_manager_reverse_addr(uint8_t *addr)
{
    uint8_t addr_reverse[BD_ADDR_LEN];
    memcpy(addr_reverse, addr, BD_ADDR_LEN);
    for (uint8_t i = 0; i < BD_ADDR_LEN; i++)
    {
        *(addr + i) = addr_reverse[BD_ADDR_LEN - i - 1];
    }
}

// 更安全的反转地址函数，避免传入NULL指针
void ux_app_protocol_manager_reverse_addr_safe(const uint8_t *src, uint8_t *dst)
{
    if (src == NULL || dst == NULL)
    {
        return;
    }

    for (uint8_t i = 0; i < BD_ADDR_LEN; i++)
    {
        dst[i] = src[BD_ADDR_LEN - i - 1];
    }
}

bool ux_app_protocol_manager_ota_start(uint32_t total_size)
{
    // 禁用GATT同步 避免底层gatt又再一次同步ota数据包
    ux_app_protocol_manager_gatt_sync_set_enabled(false);
    bool result = ota_process_start(total_size);

    if (!result)
    {
        APP_LOG_DBG(0, "OTA start failed, restoring GATT sync");
        ux_app_protocol_manager_gatt_sync_restore();
    }

    return result;
}

bool ux_app_protocol_manager_ota_data(uint8_t *data, uint32_t length)
{
    return ota_process_data(data, length);
}

bool ux_app_protocol_manager_ota_verify(void)
{
    return ota_process_verify();
}

bool ux_app_protocol_manager_ota_apply(void)
{
    bool result = ota_process_apply();
    ux_app_protocol_manager_gatt_sync_restore(); // OTA应用完成后 无论成功与否都恢复GATT同步
    return result;
}

bool ux_app_protocol_manager_ota_reset_env(void)
{
    return ota_process_reset_env();
}

void ux_app_protocol_manager_ota_timeout_handler(void)
{

    g_ota_info.is_need_resend = true;
    g_ota_info.ota_status = OTA_STATUS_TIMEOUT;
    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);

    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
    ux_app_common_ota_timeout_handler();
}

void ux_app_protocol_manager_ota_data_recv(uint8_t *buf, uint16_t len)
{
    ux_app_common_ota_data_recv(buf, len);
}

void ux_app_protocol_manager_ota_reset_all_env(void)
{
    ux_app_common_ota_reset_all_env();
}

// 当前是否处于ota升级状态(分包传输状态) 用于外部判断当前的ota升级状态 执行某些操作 如提频/限制某些业务等
bool ux_app_protocol_manager_ota_is_in_progress(void)
{
    return g_ota_info.is_ota_transfer;
}

void ux_app_protocol_manager_queue_clear(void)
{
    ux_app_common_queue_clear();
}

void ux_app_protocol_manager_gatt_sync_set_enabled(bool enabled)
{
    g_ux_app_gatt_sync_enabled = enabled;
    APP_LOG_DBG(0, "APP_MNG GATT sync %s", enabled ? "enabled" : "disabled");
}

void ux_app_protocol_manager_gatt_sync_restore(void)
{
    ux_app_protocol_manager_gatt_sync_set_enabled(true);
    APP_LOG_DBG(0, "APP_MNG GATT sync restored after OTA");
}

void ux_app_protocol_manager_refresh_adv_state(void)
{
    app_ble_refresh_adv_state_generic();
}

void ux_app_protocol_manager_stop_adv(void)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_stop_adv is_adv_state:%d \n", bes_ble_gap_is_in_advertising_state());
    if (bes_ble_gap_is_in_advertising_state())
    {
        app_ble_stop_adv_generic();
    }
}

int32_t ux_app_protocol_manager_find_key_word(uint8_t *targetArray, uint32_t targetArrayLen,
                                              uint8_t *keyWordArray,
                                              uint32_t keyWordArrayLen)
{
    if ((keyWordArrayLen > 0) && (targetArrayLen >= keyWordArrayLen))
    {
        uint32_t index = 0, targetIndex = 0;
        for (targetIndex = 0; targetIndex < targetArrayLen; targetIndex++)
        {
            for (index = 0; index < keyWordArrayLen; index++)
            {
                if (targetArray[targetIndex + index] != keyWordArray[index])
                {
                    break;
                }
            }

            if (index == keyWordArrayLen)
            {
                return targetIndex;
            }
        }

        return -1;
    }
    else
    {
        return -1;
    }
}

int ux_app_protocol_manager_get_build_date(uint8_t *buildDate, uint32_t maxLen)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_get_build_date: enter function");

    if (NULL == buildDate || maxLen < 32)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_get_build_date: invalid parameter");
        return -1;
    }

    const char *build_date_key_word = "BUILD_DATE=";
    const uint32_t search_len = 512;

    extern const char sys_build_info[];
    int32_t found = ux_app_protocol_manager_find_key_word((uint8_t *)&sys_build_info,
                                                          search_len,
                                                          (uint8_t *)build_date_key_word,
                                                          strlen(build_date_key_word));

    if (-1 == found)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_get_build_date: keyword not found");
        return -1;
    }

    memset(buildDate, 0, maxLen);
    uint32_t copy_len = (maxLen > 20) ? 20 : maxLen - 1;
    memcpy(buildDate, (uint8_t *)&sys_build_info + found + strlen(build_date_key_word), copy_len);
    APP_LOG_DBG(1, "ux_app_protocol_manager_get_build_date: success, build date: %s", buildDate);

    return 0;
}

POSSIBLY_UNUSED static void ux_app_protocol_manager_mobile_connect_callback(bt_bdaddr_t *addr, bt_mobile_connect_result_t result, uint8_t profile_mask)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: result=%d, profile_mask=0x%02x\n", result, profile_mask);

    switch (result)
    {
        case BT_MOBILE_CONNECT_SUCCESS:
            if (BT_PROFILE_IS_CORE_CONNECTED(profile_mask))
            {
                APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: core profiles connected\n");
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: partial profiles connected 0x%02x\n", profile_mask);
            }
            break;

        case BT_MOBILE_CONNECT_IN_PROGRESS:
            APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: connect in progress, profiles: 0x%02x\n", profile_mask);
            break;

        case BT_MOBILE_CONNECT_FAILED:
            APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: connect failed\n");
            break;

        case BT_MOBILE_CONNECT_ALREADY_CONNECTED:
            APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: already connected\n");
            break;

        default:
            APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connect_callback: unknown result %d\n", result);
        break;
    }
}

bool ux_app_protocol_manager_connect_mobile(bt_bdaddr_t *addr, uint8_t retry_count)
{
    if (addr == NULL)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_connect_mobile: invalid parameter\n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_connect_mobile: %02x:%02x:%02x:%02x:%02x:%02x\n",
                addr->address[0], addr->address[1], addr->address[2],
                addr->address[3], addr->address[4], addr->address[5]);

    // 检查是否已连接核心profile
    uint8_t profile_mask = app_bt_check_mobile_profile_connected(addr);
    if (BT_PROFILE_IS_CORE_CONNECTED(profile_mask))
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_connect_mobile: already connected (mask=0x%02x)\n", profile_mask);
        return true;
    }

    // 直接开始连接
    bt_mobile_connect_result_t result = app_bt_connect_mobile(addr, retry_count, NULL); // 不传回调

    if (result != BT_MOBILE_CONNECT_SUCCESS && result != BT_MOBILE_CONNECT_IN_PROGRESS)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_connect_mobile: failed to start, result=%d\n", result);
        return false;
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_connect_mobile: connection initiated\n");
    return true;
}

bool ux_app_protocol_manager_disconnect_mobile(bt_bdaddr_t *addr)
{
    if (addr == NULL)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_disconnect_mobile: invalid parameter\n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_disconnect_mobile: %02x:%02x:%02x:%02x:%02x:%02x\n",
                addr->address[0], addr->address[1], addr->address[2],
                addr->address[3], addr->address[4], addr->address[5]);

    if (!app_bt_is_acl_connected_byaddr(addr))
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_disconnect_mobile: device not connected\n");
        return true; // 未连接也认为是成功
    }

    bt_mobile_connect_result_t result = app_bt_disconnect_mobile(addr);

    if (result == BT_MOBILE_CONNECT_SUCCESS)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_disconnect_mobile: disconnect initiated\n");
        return true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_disconnect_mobile: disconnect failed, result=%d\n", result);
        return false;
    }
}

void ux_app_protocol_manager_delete_device_record_by_mac(uint8_t *mac_address)
{
    if (mac_address == NULL)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_delete_device_record_by_mac: invalid mac address\n");
        return;
    }

    uint8_t zero_addr[BTIF_BD_ADDR_SIZE] = {0};
    if (memcmp(mac_address, zero_addr, BTIF_BD_ADDR_SIZE) == 0)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_delete_device_record_by_mac: zero mac address\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_protocol_manager_delete_device_record_by_mac: deleting device ");
    APP_LOG_DUMP(mac_address, BTIF_BD_ADDR_SIZE);

    bt_delete_device_record_by_mac_with_disconnect(mac_address);
}

void ux_app_protocol_manager_mobile_connection_cb(bt_bdaddr_t *addr, bool is_connected, uint8_t profile_mask)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb is_connected=%d, profile_mask=0x%02x",
                is_connected, profile_mask);

    // app下发耳机发起回连 需要停止定时器
    if (g_device_connect_timer_ctx.timer_active &&
        memcmp(addr, &g_device_connect_timer_ctx.target_addr, sizeof(bt_bdaddr_t)) == 0)
    {
        // 检查是否是预期的状态变化
        bool is_expected_state = (is_connected && g_device_connect_timer_ctx.is_connect_operation) ||
                                 (!is_connected && !g_device_connect_timer_ctx.is_connect_operation);

        if (is_expected_state)
        {
            APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb stop connect timer \n");
            ux_app_protocol_manager_stop_device_connect_timer();
        }
    }

    uint8_t connected_count = app_bt_count_connected_device();                                          // 获取当前已连接的设备数量
    bool is_mobile_connected = ux_app_protocol_manager_is_mobile_link_connected();                      // 检查是否有mobile link连接
    APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb connected_count=%d", connected_count); // 与实际不符
    APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb is_mobile_connected=%d", is_mobile_connected);

    // 无论是手机/耳机 发起连接/断连 均需耳机通知app
    if (is_connected)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb connected %02x:%02x:%02x:%02x:%02x:%02x",
                    addr->address[0], addr->address[1], addr->address[2],
                    addr->address[3], addr->address[4], addr->address[5]);

        ux_app_protocol_manager_notify_device_connected_state(addr, true);
        ux_app_protocol_manager_notify_bt_state(true);
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_mobile_connection_cb disconnected %02x:%02x:%02x:%02x:%02x:%02x",
                    addr->address[0], addr->address[1], addr->address[2],
                    addr->address[3], addr->address[4], addr->address[5]);

        ux_app_protocol_manager_notify_device_disconnected_state(addr, true);

        if (!is_mobile_connected) // 当前没有任何的br/edr连接
        {
            ux_app_protocol_manager_notify_bt_state(false);
        }
    }
}

void ux_app_protocol_manager_start_device_connect_timer(bt_bdaddr_t *addr, bool is_connect)
{
    if (addr == NULL)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_start_device_connect_timer invalid addr\n");
        return;
    }

    // 停止之前的定时器
    ux_app_protocol_manager_stop_device_connect_timer();

    memcpy(&g_device_connect_timer_ctx.target_addr, addr, sizeof(bt_bdaddr_t));
    g_device_connect_timer_ctx.is_connect_operation = is_connect;
    g_device_connect_timer_ctx.timer_active = true;

    APP_LOG_DBG(0, "ux_app_protocol_manager_start_device_connect_timer start %dms timer for %s \n",
                DEVICE_CONNECT_TIMEOUT, is_connect ? "connect" : "disconnect");

    user_timer_ctrl_start((uint32_t)DEVICE_CONNECT_TIMEOUT,
                          (uint32_t)ux_app_protocol_manager_device_connect_timeout_handler,
                          0, 0, 0);
}

void ux_app_protocol_manager_stop_device_connect_timer(void)
{
    if (g_device_connect_timer_ctx.timer_active)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_stop_device_connect_timer stopping timer\n");
        user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_device_connect_timeout_handler);
        g_device_connect_timer_ctx.timer_active = false;
    }
}

void ux_app_protocol_manager_device_connect_timeout_handler(void)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_device_connect_timeout_handler timeout reached\n");

    if (!g_device_connect_timer_ctx.timer_active)
    {
        APP_LOG_DBG(0, "ux_app_protocol_manager_device_connect_timeout_handler timer not active\n");
        return;
    }

    g_device_connect_timer_ctx.timer_active = false;

    // 检查设备最终的连接状态并通知APP
    uint8_t profile_mask = app_bt_check_mobile_profile_connected(&g_device_connect_timer_ctx.target_addr);
    bool is_connected = BT_PROFILE_IS_CORE_CONNECTED(profile_mask);

    if (g_device_connect_timer_ctx.is_connect_operation)
    {
        // 连接操作超时
        APP_LOG_DBG(0, "ux_app_protocol_manager_device_connect_timeout_handler connect %s timeout\n",
                    is_connected ? "success" : "failed");
        ux_app_protocol_manager_notify_device_connected_state(&g_device_connect_timer_ctx.target_addr, is_connected);
    }
    else
    {
        // 断连操作超时
        APP_LOG_DBG(0, "ux_app_protocol_manager_device_connect_timeout_handler disconnect %s timeout\n",
                    !is_connected ? "success" : "failed");
        ux_app_protocol_manager_notify_device_disconnected_state(&g_device_connect_timer_ctx.target_addr, !is_connected);
    }
}