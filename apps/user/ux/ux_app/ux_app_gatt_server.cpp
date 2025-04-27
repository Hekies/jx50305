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
/*file: ux_app_gatt_server.cpp*/
/*brief: 通信层 初始化GATT服务 用于ios app收发数据 不要在这里直接处理业务层业务*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_conn.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "gatt_service.h"
#include "app_ble.h" 
#include "bes_gap_api.h"
#include "app_ibrt_customif_cmd.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

gatt_channel_info_t gatt_channels[GATT_SERVER_MAX_CONDIXS] = {0};
static ble_bdaddr_t ble_remote;
static bt_bdaddr_t remote;

#if USE_16BIT_SERVICE_UUID
// service uuid 16bit
static const uint8_t service_uuid_16bit[] = {
    ATT_16BIT_UUID(GATT_UUID_PRI_SERVICE, ATT_RD_PERM),
    CO_SPLIT_UINT16_LE(service_uuid_16),
};

#else
// service uuid 128bit
static const uint8_t service_uuid_128bit[] = {
    ATT_16BIT_UUID(GATT_UUID_PRI_SERVICE, ATT_RD_PERM),
    service_uuid_128,
};
#endif

// Rx characteristic
static const uint8_t rx_characteristic[] = {
    ATT_16BIT_UUID(GATT_UUID_CHAR_DECLARE, ATT_RD_PERM),
    CO_UINT8_VALUE(GATT_WR_REQ | GATT_WR_CMD | GATT_RD_REQ),
    CO_UINT8_VALUE(ATT_FLAG_IS_128_UUID),
    CO_UINT8_VALUE(ATT_RW_PERM_FROM_PROP(GATT_WR_REQ | GATT_WR_CMD | GATT_RD_REQ) | ATT_SEC_NONE), // rx特征支持write和read
    rx_character_uuid_128,                                                                         // rx uuid
};

// Rx cudd 描述符
static const uint8_t rx_cudd[] = {
    ATT_16BIT_UUID(GATT_DESC_UUID_CHAR_USER_DESC, ATT_RD_PERM | ATT_SEC_NONE),
};

// Tx characteristic
static const uint8_t tx_characteristic[] = {
    ATT_16BIT_UUID(GATT_UUID_CHAR_DECLARE, ATT_RD_PERM),
    CO_UINT8_VALUE(GATT_NTF_PROP),
    CO_UINT8_VALUE(ATT_FLAG_IS_128_UUID),
    CO_UINT8_VALUE(ATT_RW_PERM_FROM_PROP(GATT_NTF_PROP) | ATT_SEC_NONE), // GATT_NTF_PROP支持notify通知属性  ATT_SEC_NONE没有加密
    tx_character_uuid_128,                                               // tx uuid
};

// Tx cccd 描述符 允许客户端(手机)设备决定是否启用来自服务器的通知 手机后台杀掉app就会通知0x0,打开app连接上就会通知0x1
static const uint8_t tx_cccd[] = {
    ATT_16BIT_UUID(GATT_DESC_UUID_CHAR_CLIENT_CONFIG, ATT_RD_PERM | ATT_WR_PERM | (ATT_WR_ENC)), // ATT_WR_ENC 加密连接
};

// Tx cudd 描述符
static const uint8_t tx_cudd[] = {
    ATT_16BIT_UUID(GATT_DESC_UUID_CHAR_USER_DESC, ATT_RD_PERM | ATT_WR_ENC),
};

static const gatt_attribute_t g_ble_datapath_attr_list[] = {
// Service uuid
#if USE_16BIT_SERVICE_UUID
    gatt_attribute(service_uuid_16bit),
#else
    gatt_attribute(service_uuid_128bit),
#endif

    // Rx
    gatt_attribute(rx_characteristic),
    gatt_attribute(rx_cudd),

    // Tx
    gatt_attribute(tx_characteristic),
    gatt_attribute(tx_cccd),
    gatt_attribute(tx_cudd),
};

void ux_app_gatt_server_init_gatt_channels(gatt_channel_info_t gatt_channels[])
{
    // 0x00 0x01 0x30 0x31 是gatt和ble的固定conidx
    uint8_t conidx_values[] = {0x00, 0x01, 0x30, 0x31};
    for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        gatt_channels[i].connect_info.device_id = 0;
        gatt_channels[i].connect_info.connhdl = 0;
        gatt_channels[i].connect_info.conidx = conidx_values[i];
        gatt_channels[i].connect_info.is_connected = false;
    }
}

void ux_app_gatt_server_sync_ble_info(gatt_connect_info_t connect_info, gatt_server_event_t event, const uint8_t *ptrData, uint16_t length)
{
    // 检查是否已禁用GATT同步
    if (!g_ux_app_gatt_sync_enabled)
    {
        APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: GATT sync disabled, skip syncing \n");
        return;
    }

    if (!app_tws_ibrt_tws_link_connected())
    {
        APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: TWS not connected, skip syncing \n");
        return;
    }

    if (bt_get_tws_role() != TWS_MASTER_ROLE)
    {
        APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: not master, skip syncing \n");
        return;
    }
    gatt_sync_ble_info_t sync_ble_info;
    memset(&sync_ble_info, 0, sizeof(gatt_sync_ble_info_t));
    memcpy(&sync_ble_info.connect_info, &connect_info, sizeof(gatt_connect_info_t));
    sync_ble_info.event = event;

    // 新增：复制数据（注意可能为NULL，这是正常情况，例如GATT_SERV_EVENT_CONN_OPENED/GATT_SERV_EVENT_CONN_CLOSED事件）
    if (ptrData != NULL && length > 0)
    {
        uint16_t copy_len = (length > sizeof(sync_ble_info.ptrData)) ? sizeof(sync_ble_info.ptrData) : length;
        memcpy(sync_ble_info.ptrData, ptrData, copy_len);
        sync_ble_info.length = copy_len;

        if (copy_len < length)
        {
            APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: data truncated from %d to %d bytes \n", length, copy_len);
        }
    }
    else
    {
        // 对于连接和断开事件，正常情况下ptrData为NULL，length为0
        sync_ble_info.length = 0;
        APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: no data to sync (event=%d) \n", event);
    }

    // 新增：通过TWS链接发送同步信息给从耳
    APP_LOG_DBG(0, "GATT_SERVER sync_ble_info: sending to slave, conidx=%02x event=%d len=%d \n", connect_info.conidx, event, sync_ble_info.length);

    // 调用TWS消息同步接口发送数据给从耳
    app_ibrt_master_ble_info_send((uint8_t *)&sync_ble_info, sizeof(gatt_sync_ble_info_t));
}

int ux_app_gatt_server_recv_callback(gatt_svc_t *svc, gatt_server_event_t event, gatt_server_callback_param_t param)
{
    char device_name[32] = {0};
    uint8_t nameLen = 0;
    bool ret = false;
    POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = NULL;

    ble_remote = gap_get_peer_resolved_address(svc->connhdl);
    memcpy(remote.address, ble_remote.addr, 6);
    curr_device = bt_adapter_get_connected_device_byaddr(&remote);

#if 0
    if (curr_device == NULL)
    {
        APP_LOG_DBG(0, "GATT_SERVER recv data: no device");
        return false;
    }
#endif
    app_ui_get_remote_name(&remote, device_name, &nameLen);

    switch (event)
        {
        case GATT_SERV_EVENT_CHAR_WRITE: // 接收数据
        {
            gatt_server_char_write_t *gatt_server_char_write = param.char_write;
            if (gatt_server_char_write->value_offset != 0 || gatt_server_char_write->value_len == 0 || gatt_server_char_write->value == NULL)
            {
                ret = false;
                break;
            }

            APP_LOG_DBG(0, "GATT_SERVER recv data con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                        device_name);

            // 按每16字节为一组dump接收到的数据
            APP_LOG_DBG(0, "GATT_SERVER received data (%d bytes):", gatt_server_char_write->value_len);
            for (uint32_t offset = 0; offset < gatt_server_char_write->value_len; offset += 16)
            {
                uint32_t line_size = ((offset + 16) <= gatt_server_char_write->value_len) ? 16 : (gatt_server_char_write->value_len - offset);
                APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
                APP_LOG_DUMP(&gatt_server_char_write->value[offset], line_size);
            }

            for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
            {
                if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                {
                    if (gatt_channels[i].receive_cb != NULL)
                    {
                        memcpy(gatt_channels[i].connect_info.remote.address, remote.address, 6);
                        gatt_channels[i].connect_info.is_connected = true;
                        gatt_channels[i].receive_cb(remote, gatt_server_char_write->value, gatt_server_char_write->value_len);
                    }

                    // 新增：同步给从耳
                    ux_app_gatt_server_sync_ble_info(gatt_channels[i].connect_info, GATT_SERV_EVENT_CHAR_WRITE,
                                                    gatt_server_char_write->value, gatt_server_char_write->value_len);
                    break;
                }
            }

            // 标准协议规范 需要原数据回复write rsp
            bt_thread_call_func_3(gatts_send_defer_write_rsp, bt_fixed_param(svc->connhdl),
                                bt_fixed_param(gatt_server_char_write->ctx->token),
                                bt_fixed_param(0));

            ret = true;
            break;
        }

        case GATT_SERV_EVENT_CHAR_READ: // dongle 使用 可以不关注
        {
            APP_LOG_DBG(0, "GATT_SERVER GATT_SERV_EVENT_CHAR_READ con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);
            gatt_server_char_read_t *gatt_server_char_read = param.char_read;
            if (gatt_server_char_read->value_offset != 0)
            {
                ret = false;
                break;
            }

            ret = true;
            break;
        }

        case GATT_SERV_EVENT_DESC_WRITE: // 后台杀掉app 通知0x0,打开app连接上就会通知0x1
        {
            gatt_server_desc_write_t *gatt_server_desc_write = param.desc_write;
            uint16_t config = CO_COMBINE_UINT16_LE(gatt_server_desc_write->value);

            bool is_connected = false;
            if (config & GATT_CCCD_SET_NOTIFICATION)
            {
                is_connected = true;
            }

            if (is_connected)
            {
                for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
                {
                    if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                    {
                        memcpy(gatt_channels[i].connect_info.remote.address, remote.address, 6);
                        gatt_channels[i].connect_info.is_connected = true;

                        if (gatt_channels[i].connect_cb != NULL)
                        {
                            APP_LOG_DBG(0, "GATT_SERVER connected con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                        device_name);

                            gatt_channels[i].connect_cb(remote, NULL, 0);
                        }

                        // 新增：同步给从耳
                        ux_app_gatt_server_sync_ble_info(gatt_channels[i].connect_info, GATT_SERV_EVENT_DESC_WRITE, NULL, 0);
                        break;
                    }
                }
            }
            else
            {
                for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
                {
                    if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                    {
                        gatt_channels[i].connect_info.is_connected = false;

                        if (gatt_channels[i].disconnect_cb != NULL)
                        {
                            APP_LOG_DBG(0, "GATT_SERVER notify_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                        device_name);

                            gatt_channels[i].disconnect_cb(remote, NULL, 0);
                        }

                        // 新增：同步给从耳
                        ux_app_gatt_server_sync_ble_info(gatt_channels[i].connect_info, GATT_SERV_EVENT_DESC_WRITE, NULL, 0);
                        break;
                    }
                }
            }

            bt_thread_call_func_3(gatts_send_defer_write_rsp, bt_fixed_param(svc->connhdl),
                                bt_fixed_param(gatt_server_desc_write->ctx->token),
                                bt_fixed_param(0));
            ret = true;
            break;
        }

        case GATT_SERV_EVENT_NTF_TX_DONE:
        case GATT_SERV_EVENT_INDICATE_CFM:
        {
            ret = true;
            break;
        }

        case GATT_SERV_EVENT_MTU_CHANGED:
        {
            APP_LOG_DBG(0, "GATT_SERVER GATT_SERV_EVENT_MTU_CHANGED con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);
            ret = true;
            break;
        }

        case GATT_SERV_EVENT_CONN_CLOSED: // 关闭经典蓝牙则会到此状态 同时gatt/ble也会断开
        {
            for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
            {
                if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                {
                    gatt_channels[i].connect_info.is_connected = false;

                    if (gatt_channels[i].disconnect_cb != NULL)
                    {
                        APP_LOG_DBG(0, "GATT_SERVER close_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                    remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                    device_name);

                        gatt_channels[i].disconnect_cb(remote, NULL, 0);
                    }

                    // 新增：同步给从耳
                    ux_app_gatt_server_sync_ble_info(gatt_channels[i].connect_info, GATT_SERV_EVENT_CONN_CLOSED, NULL, 0);
                    break;
                }
            }
            ret = true;
            break;
        }

        case GATT_SERV_EVENT_CONN_OPENED: // 该状态不代表gatt/ble一定连接上
        {
            APP_LOG_DBG(0, "GATT_SERVER GATT_SERV_EVENT_CONN_OPENED con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);

            // 新增：同步给从耳
            for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
            {
                if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                {
                    // 更新连接信息
                    gatt_channels[i].connect_info.connhdl = svc->connhdl;
                    memcpy(gatt_channels[i].connect_info.remote.address, remote.address, 6);

                    ux_app_gatt_server_sync_ble_info(gatt_channels[i].connect_info, GATT_SERV_EVENT_CONN_OPENED, NULL, 0);
                    break;
                }
            }

            ret = true;
            break;
        }

        default:
        {
            break;
        }
    }

    return ret;
}

bool ux_app_gatt_server_init(const gatt_server_config_t *config)
{

    if (config == NULL)
    {
        return false;
    }

    ux_app_gatt_server_init_gatt_channels(gatt_channels);

    for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        gatt_channels[i].connect_info.is_connected = false;
        gatt_channels[i].connect_cb = config->connect_cb;
        gatt_channels[i].disconnect_cb = config->disconnect_cb;
        gatt_channels[i].receive_cb = config->receive_cb;
    }

    gatts_register_service(g_ble_datapath_attr_list, ARRAY_SIZE(g_ble_datapath_attr_list), ux_app_gatt_server_recv_callback, NULL);
    APP_LOG_DBG(0, "GATT_SERVER ux_app_gatt_server_init success \n");

    return true;
}

bool ux_app_gatt_server_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bt_status_t ret = BT_STS_SUCCESS;
    POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    char device_name[32] = {0};
    uint8_t nameLen = 0;
    uint8_t conidx = 0x00;
    curr_device = bt_adapter_get_connected_device_byaddr(&remote);

    gatt_char_notify_t char_notify =
        {
#if USE_16BIT_SERVICE_UUID
            .service = service_uuid_16bit,
#else
            .service = service_uuid_128bit,
#endif
            .character = tx_characteristic,
            .service_inst_id = 0,
            .char_instance_id = 0,
        };

#if 0
    if (curr_device == NULL)
    {
        APP_LOG_DBG(0, "GATT_SERVER send data: no device");
        return false;
    }
#endif

    app_ui_get_remote_name(&remote, device_name, &nameLen);

    // 通过remote遍历gatt_channels找到对应的conidx
    for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        if (memcmp(gatt_channels[i].connect_info.remote.address, remote.address, 6) == 0)
        {
            conidx = gatt_channels[i].connect_info.conidx;
            break;
        }
    }

    APP_LOG_DBG(0, "GATT_SERVER send to len:%d condix:%02x %02x:%02x:%02x:%02x:%02x:%02x %s \n", length, conidx,
                remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5], device_name);

    // 按每16字节为一组dump发出去的数据
    APP_LOG_DBG(0, "GATT_SERVER send data (%d bytes):", length);
    for (uint32_t offset = 0; offset < length; offset += 16)
    {
        uint32_t line_size = ((offset + 16) <= length) ? 16 : (length - offset);
        APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
        APP_LOG_DUMP(&ptrData[offset], line_size);
    }

    ret = gatts_send_value_notification(gap_conn_bf(conidx), &char_notify, ptrData, (uint16_t)length);

    if ((BT_STS_SUCCESS != ret) && (BT_STS_PENDING != ret))
    {
        APP_LOG_DBG(0, "GATT_SERVER send data: write failed");
        return false;
    }
    else
    {
        APP_LOG_DBG(0, "GATT_SERVER send data: write success");
        return true;
    }
}
