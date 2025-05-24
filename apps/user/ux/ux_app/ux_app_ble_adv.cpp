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
/*file: ux_app_ble_adv.cpp*/
/*brief: 通信层 初始化ble广播数据用于ios app搜索连接 不要在这里直接处理业务层业务*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "gatt_service.h"
#include "app_ble.h"
#include "bes_gap_api.h"
#include "ux_bt.h"
#include "gfps_ble.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

static ble_adv_config_t g_ble_adv_config;
static ux_app_adv_data_update_cb g_adv_data_update_cb = NULL;

bool ux_app_ble_adv_data_prepare(ble_adv_activity_t *ble_adv_activity)
{
    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare \n");

    if (!ble_adv_is_allowed())
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare ble_adv_is_allowed false \n");
        return false;
    }

#if defined(IBRT)
    if (!app_ble_check_ibrt_allow_adv(USER_BLE_CUSTOMER_0))
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare app_ble_check_ibrt_allow_adv false \n");
        return false;
    }
#endif

#if 0 // for test
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare local_addr:%02x:%02x:%02x:%02x:%02x:%02x \n",
                p_ibrt_ctrl->local_addr.address[0], p_ibrt_ctrl->local_addr.address[1],
                p_ibrt_ctrl->local_addr.address[2], p_ibrt_ctrl->local_addr.address[3],
                p_ibrt_ctrl->local_addr.address[4], p_ibrt_ctrl->local_addr.address[5]);
#endif

    if (g_adv_data_update_cb != NULL)
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare calling update callback");
        g_adv_data_update_cb(&g_ble_adv_config);
    }

    bool ret = false;
    uint16_t adv_data_len = 0;
    uint16_t scan_rsp_data_len = 0;
    uint8_t *ble_name;
    ble_name = (uint8_t *)app_ble_get_dev_name();
    uint16_t name_len = strlen((const char *)ble_name);
    g_ble_adv_config.adv_param = &ble_adv_activity->adv_param;

    // 1.设置广播的基本参数
    ble_adv_activity->user = (BLE_ADV_USER_E)g_ble_adv_config.user;
    g_ble_adv_config.adv_param->connectable = true;    // 必须true 可连
    g_ble_adv_config.adv_param->scannable = true;      // 必须true 可见
    g_ble_adv_config.adv_param->use_legacy_pdu = true; // 为了兼容旧的ble手机 经典ble(ble 4.x) adv_data和scan_rsp_data的长度限制为31字节  Ext Ble(ble 5.x) 长度限制为251字节

    g_ble_adv_config.adv_param->include_tx_power_data = true; // 可选 广播包中是否包含tx power level 如果为了节省广播包长度可以设置为false
    g_ble_adv_config.adv_param->fast_advertising = false;     // 广播间隔 功耗考虑设置为false

    g_ble_adv_config.adv_param->use_custom_local_addr = false;
    g_ble_adv_config.adv_param->use_fake_btc_rpa_when_no_irk_exist = true;

    // 使用public地址
    g_ble_adv_config.adv_param->own_addr_use_rpa = false;
    g_ble_adv_config.adv_param->own_addr_type = BT_ADDR_TYPE_PUBLIC;

    // 设置ble广播地址 要求双耳同一个地址(适用于主从切换)
    memcpy(g_ble_adv_config.adv_param->custom_local_addr.address, bt_get_ble_local_address(), GAP_BD_ADDR_LEN);
    btif_me_set_ble_bd_address(g_ble_adv_config.adv_param->custom_local_addr.address);

    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare ble_addr:%02x:%02x:%02x:%02x:%02x:%02x \n",
                g_ble_adv_config.adv_param->custom_local_addr.address[0], g_ble_adv_config.adv_param->custom_local_addr.address[1],
                g_ble_adv_config.adv_param->custom_local_addr.address[2], g_ble_adv_config.adv_param->custom_local_addr.address[3],
                g_ble_adv_config.adv_param->custom_local_addr.address[4], g_ble_adv_config.adv_param->custom_local_addr.address[5]);

    // 2.设置广播发射功率
    uint8_t txPwr[3];
    memcpy(txPwr, APP_GFPS_ADV_POWER_UUID, 3); // {0x02,0x0a,0xf5}
    uint8_t tx_power = txPwr[2];
    app_ble_set_adv_tx_power_level(ble_adv_activity, BLE_ADV_TX_POWER_LEVEL_1);

    // 3.设置adv_data
    // 添加 Flags
    app_ble_dt_set_flags(g_ble_adv_config.adv_param, true); // 必须设置 AD type:0x01 GAP_DT_FLAGS
    adv_data_len += 3;                                      // Flags 一般占用3字节

    // 添加 TX Power Level
    ret = gap_dt_add_tx_power(&g_ble_adv_config.adv_param->adv_data, tx_power); // 建议设置 AD type:0x0A GAP_DT_TX_POWER_LEVEL
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare Failed to add tx power level to adv");
    }
    else
    {
        adv_data_len += 3; // AD type (1) + length (1) + value (1)
    }

    // 根据协议需求决定是否添加 128-bit Service UUID
    if (g_ble_adv_config.need_service_uuid && g_ble_adv_config.service_uuid_len > 0)
    {
        ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->adv_data, GAP_DT_SRVC_UUID_128_CMPL_LIST,
                                   g_ble_adv_config.service_uuid, g_ble_adv_config.service_uuid_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare Failed to add service uuid to adv");
        }
        else
        {
            adv_data_len += 2 + g_ble_adv_config.service_uuid_len; // AD type (1) + length (1) + value (16)
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare service uuid added len=%d", g_ble_adv_config.service_uuid_len);
        }
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare skip service uuid, need=%d len=%d",
                    g_ble_adv_config.need_service_uuid, g_ble_adv_config.service_uuid_len);
    }

    uint16_t manufacturer_data_total_len = 0;
    if (g_ble_adv_config.manufacturer_data_len > 0)
    {
        manufacturer_data_total_len = 2 + g_ble_adv_config.manufacturer_data_len;
    }

    uint16_t name_total_len = 2 + name_len;
    bool manufacturer_data_added = false;
    bool name_added = false;

    // 优先添加manufacturer data到adv_data
    uint16_t adv_data_remaining = ADV_DATA_LEN_MAX - adv_data_len;
    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare before manufacturer: adv_data used=%d remain=%d", adv_data_len, adv_data_remaining);

    if (manufacturer_data_total_len > 0 && manufacturer_data_total_len <= adv_data_remaining)
    {
        ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->adv_data, GAP_DT_MANUFACTURER_DATA,
                                   g_ble_adv_config.manufacturer_data, g_ble_adv_config.manufacturer_data_len);
        if (ret)
        {
            adv_data_len += manufacturer_data_total_len;
            adv_data_remaining -= manufacturer_data_total_len;
            manufacturer_data_added = true;
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare manufacturer data added to adv_data");
        }
    }

    // 如果manufacturer data没有添加到adv_data，则必须放入scan_rsp_data
    if (!manufacturer_data_added && manufacturer_data_total_len > 0)
    {
        // 先检查scan_rsp_data是否有足够空间
        uint16_t scan_rsp_remaining = ADV_DATA_LEN_MAX - scan_rsp_data_len;
        if (manufacturer_data_total_len > scan_rsp_remaining)
        {
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare ERROR: manufacturer to scan_rsp_data need=%d available=%d", manufacturer_data_total_len, scan_rsp_remaining);
            return false;
        }

        ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->scan_rsp_data, GAP_DT_MANUFACTURER_DATA,
                                   g_ble_adv_config.manufacturer_data, g_ble_adv_config.manufacturer_data_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare ERROR: Failed to add manufacturer data to scan rsp");
            return false;
        }
        else
        {
            scan_rsp_data_len += manufacturer_data_total_len;
            manufacturer_data_added = true;
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare manufacturer data added to scan_rsp_data");
        }
    }

    // 添加name
    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare after manufacturer: adv_data_remain=%d scan_rsp_data_len=%d", adv_data_remaining, scan_rsp_data_len);

    uint16_t scan_rsp_remaining = ADV_DATA_LEN_MAX - scan_rsp_data_len;

    bool try_complete_name_in_adv = (name_total_len <= adv_data_remaining);
    bool try_complete_name_in_scan_rsp = (name_total_len <= scan_rsp_remaining);

    if (try_complete_name_in_scan_rsp)
    {
        ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->scan_rsp_data, GAP_DT_COMPLETE_LOCAL_NAME,
                                   ble_name, name_len);
        if (ret)
        {
            scan_rsp_data_len += name_total_len;
            name_added = true;
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare complete name added to scan_rsp_data");
        }
    }
    else if (try_complete_name_in_adv)
    {
        ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->adv_data, GAP_DT_COMPLETE_LOCAL_NAME,
                                   ble_name, name_len);
        if (ret)
        {
            adv_data_len += name_total_len;
            name_added = true;
            APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare complete name added to adv_data");
        }
    }
    else
    {
        // complete name 都无法放入，尝试添加 short name
        uint16_t short_name_len = 0;

        if (adv_data_remaining >= 3 && adv_data_remaining >= scan_rsp_remaining)
        {
            short_name_len = adv_data_remaining - 2;
            ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->adv_data, GAP_DT_SHORT_LOCAL_NAME,
                                       ble_name, short_name_len);
            if (ret)
            {
                adv_data_len += (2 + short_name_len);
                name_added = true;
                APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare short name added to adv_data, len=%d", short_name_len);
            }
        }
        else if (scan_rsp_remaining >= 3)
        {
            short_name_len = scan_rsp_remaining - 2;
            ret = gap_dt_add_data_type(&g_ble_adv_config.adv_param->scan_rsp_data, GAP_DT_SHORT_LOCAL_NAME,
                                       ble_name, short_name_len);
            if (ret)
            {
                scan_rsp_data_len += (2 + short_name_len);
                name_added = true;
                APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare short name added to scan_rsp_data, len=%d", short_name_len);
            }
        }
    }

    APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare final adv_data_len=%d, scan_rsp_data_len=%d", adv_data_len, scan_rsp_data_len);

    if (!manufacturer_data_added && g_ble_adv_config.manufacturer_data_len > 0)
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare ERROR: manufacturer data not add no space");
        return false;
    }

    if (!name_added)
    {
        APP_LOG_DBG(0, "ux_app_ble_adv_data_prepare WARNING: name not add no space");
        return false;
    }

    return true;
}

bool ux_app_ble_adv_init(ble_adv_config_t *ble_adv_config)
{
    memcpy(&g_ble_adv_config, ble_adv_config, sizeof(ble_adv_config_t));

    if (app_ble_register_advertising(g_ble_adv_config.adv_handle, ux_app_ble_adv_data_prepare))
    {
        APP_LOG_DBG(0, "BLE_ADV ux_app_ble_adv_init success \n");
        return true;
    }
    else
    {
        APP_LOG_DBG(0, "BLE_ADV ux_app_ble_adv_init failed \n");
        return false;
    }
}

void ux_app_ble_adv_register_update_callback(ux_app_adv_data_update_cb callback)
{
    APP_LOG_DBG(0, "ux_app_ble_adv_register_update_callback \n");
    g_adv_data_update_cb = callback;
}

void ux_app_ble_adv_start(void)
{
    APP_LOG_DBG(0, "ux_app_ble_adv_start \n");
}

void ux_app_ble_adv_stop(void)
{
    APP_LOG_DBG(0, "ux_app_ble_adv_stop \n");
}