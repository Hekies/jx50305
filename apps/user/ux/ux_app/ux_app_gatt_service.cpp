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
/*file: ux_app_gatt_service.cpp*/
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

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

gatt_channel_info_t gatt_channels[GATT_SERVICE_MAX_CONDIXS] = {0};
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

void ux_app_gatt_service_init_gatt_channels(gatt_channel_info_t gatt_channels[])
{
    // 0x00 0x01 0x30 0x31 是gatt和ble的固定conidx
    uint8_t conidx_values[] = {0x00, 0x01, 0x30, 0x31};
    for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
    {
        gatt_channels[i].connect_info.device_id = 0;
        gatt_channels[i].connect_info.connhdl = 0;
        gatt_channels[i].connect_info.conidx = conidx_values[i];
        gatt_channels[i].connect_info.is_connected = false;
    }
}

#ifndef USER_STEREO_CFG
void ux_app_gatt_service_sync_ble_info(const uint8_t *ptrData, uint16_t length)
{
    gatt_sync_ble_info_t ble_data;

    if (length > sizeof(ble_data.data))
    {
        APP_LOG_DBG(0, "GATT_SERVICE sync data length error %d", length);
        return;
    }

    if (ptrData != NULL)
    {
        memcpy(ble_data.data, ptrData, length);
    }

    ble_data.len = length;

    memcpy(&ble_data.connect_info, gatt_channels, sizeof(gatt_channels));

    user_tws_msg_send(TWS_MSG_APP, (uint8_t)(sizeof(gatt_sync_ble_info_t)), (uint8_t *)&ble_data);
}
#endif

int ux_app_gatt_service_recv_callback(gatt_svc_t *svc, gatt_server_event_t event, gatt_server_callback_param_t param)
{
    char device_name[32] = {0};
    uint8_t nameLen = 0;
    POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = NULL;

    ble_remote = gap_get_peer_resolved_address(svc->connhdl);
    memcpy(remote.address, ble_remote.addr, 6);
    curr_device = bt_adapter_get_connected_device_byaddr(&remote);

#if 0
    if (curr_device == NULL)
    {
        APP_LOG_DBG(0, "GATT_SERVICE recv data: no device");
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
                return false;
            }

            APP_LOG_DBG(0, "GATT_SERVICE recv data con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                        device_name);

            // 按每16字节为一组dump接收到的数据
            APP_LOG_DBG(0, "GATT_SERVICE received data (%d bytes):", gatt_server_char_write->value_len);
            for (uint32_t offset = 0; offset < gatt_server_char_write->value_len; offset += 16)
            {
                uint32_t line_size = ((offset + 16) <= gatt_server_char_write->value_len) ? 16 : (gatt_server_char_write->value_len - offset);
                APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
                APP_LOG_DUMP(&gatt_server_char_write->value[offset], line_size);
            }

            for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
            {
                if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                {
                    if (gatt_channels[i].receive_cb != NULL)
                    {
                        memcpy(gatt_channels[i].connect_info.remote.address, remote.address, 6);
                        gatt_channels[i].connect_info.is_connected = true;
                        gatt_channels[i].receive_cb(remote, gatt_server_char_write->value, gatt_server_char_write->value_len);
                    }
                    break;
                }
            }

            //    将接收数据同步给对耳
#ifndef USER_STEREO_CFG
            if (bt_tws_is_connected())
            {
                if (bt_get_tws_role() == TWS_MASTER_ROLE)
                {
                    ux_app_gatt_service_sync_ble_info(gatt_server_char_write->value, gatt_server_char_write->value_len);
                }
            }
#endif

            // 标准协议规范 需要原数据回复write rsp
            bt_thread_call_func_3(gatts_send_defer_write_rsp, bt_fixed_param(svc->connhdl),
                                  bt_fixed_param(gatt_server_char_write->ctx->token),
                                  bt_fixed_param(0));
            return true;
        }

        case GATT_SERV_EVENT_CHAR_READ: // dongle 使用 可以不关注
        {
            APP_LOG_DBG(0, "GATT_SERVICE GATT_SERV_EVENT_CHAR_READ con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);
            gatt_server_char_read_t *gatt_server_char_read = param.char_read;
            if (gatt_server_char_read->value_offset != 0)
            {
                return false;
            }

            return true;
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
                for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
                {
                    if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                    {
                        memcpy(gatt_channels[i].connect_info.remote.address, remote.address, 6);
                        gatt_channels[i].connect_info.is_connected = true;

                        if (gatt_channels[i].connect_cb != NULL)
                        {
                            APP_LOG_DBG(0, "GATT_SERVICE connected con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                        device_name);

                            gatt_channels[i].connect_cb(remote, NULL, 0);
                        }
                        break;
                    }
                }
            }
            else
            {
                for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
                {
                    if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                    {
                        gatt_channels[i].connect_info.is_connected = false;

                        if (gatt_channels[i].disconnect_cb != NULL)
                        {
                            APP_LOG_DBG(0, "GATT_SERVICE notify_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                        remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                        device_name);

                            gatt_channels[i].disconnect_cb(remote, NULL, 0);
                        }
                        break;
                    }
                }
            }

            // 将连接状态同步给对耳
#ifndef USER_STEREO_CFG
            if (bt_tws_is_connected())
            {
                if (bt_get_tws_role() == TWS_MASTER_ROLE)
                {
                    ux_app_gatt_service_sync_ble_info(NULL, 0);
                }
            }
#endif

            bt_thread_call_func_3(gatts_send_defer_write_rsp, bt_fixed_param(svc->connhdl),
                                  bt_fixed_param(gatt_server_desc_write->ctx->token),
                                  bt_fixed_param(0));
            return true;
        }

        case GATT_SERV_EVENT_NTF_TX_DONE:
        case GATT_SERV_EVENT_INDICATE_CFM:
        {
            return true;
        }

        case GATT_SERV_EVENT_MTU_CHANGED:
        {
            APP_LOG_DBG(0, "GATT_SERVICE GATT_SERV_EVENT_MTU_CHANGED con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);
            return true;
        }

        case GATT_SERV_EVENT_CONN_CLOSED: // 关闭经典蓝牙则会到此状态 同时gatt/ble也会断开
        {
            for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
            {
                if (gatt_channels[i].connect_info.conidx == svc->con_idx)
                {
                    gatt_channels[i].connect_info.is_connected = false;

                    if (gatt_channels[i].disconnect_cb != NULL)
                    {
                        APP_LOG_DBG(0, "GATT_SERVICE close_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", svc->con_idx, svc->connhdl,
                                    remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                                    device_name);

                        gatt_channels[i].disconnect_cb(remote, NULL, 0);
                    }
                    break;
                }
            }
            return true;
        }

        case GATT_SERV_EVENT_CONN_OPENED: // 该状态不代表gatt/ble一定连接上
        {
            APP_LOG_DBG(0, "GATT_SERVICE GATT_SERV_EVENT_CONN_OPENED con_idx:%02x connhdl:%d \n", svc->con_idx, svc->connhdl);
            return true;
        }

        default:
        {
            break;
        }
    }
    return false;
}

bool ux_app_gatt_service_init(const gatt_service_config_t *config)
{

    if (config == NULL)
    {
        return false;
    }

    ux_app_gatt_service_init_gatt_channels(gatt_channels);

    for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
    {
        gatt_channels[i].connect_info.is_connected = false;
        gatt_channels[i].connect_cb = config->connect_cb;
        gatt_channels[i].disconnect_cb = config->disconnect_cb;
        gatt_channels[i].receive_cb = config->receive_cb;
    }

    gatts_register_service(g_ble_datapath_attr_list, ARRAY_SIZE(g_ble_datapath_attr_list), ux_app_gatt_service_recv_callback, NULL);
    APP_LOG_DBG(0, "GATT_SERVICE ux_app_gatt_service_init success \n");

    return true;
}

bool ux_app_gatt_service_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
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
        APP_LOG_DBG(0, "GATT_SERVICE send data: no device");
        return false;
    }
#endif

    app_ui_get_remote_name(&remote, device_name, &nameLen);

    // 通过remote遍历gatt_channels找到对应的conidx
    for (int i = 0; i < GATT_SERVICE_MAX_CONDIXS; i++)
    {
        if (memcmp(gatt_channels[i].connect_info.remote.address, remote.address, 6) == 0)
        {
            conidx = gatt_channels[i].connect_info.conidx;
            break;
        }
    }

    APP_LOG_DBG(0, "GATT_SERVICE send to len:%d condix:%02x %02x:%02x:%02x:%02x:%02x:%02x %s \n", length, conidx,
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
        APP_LOG_DBG(0, "GATT_SERVICE send data: write failed");
        return false;
    }
    else
    {
        APP_LOG_DBG(0, "GATT_SERVICE send data: write success");
        return true;
    }
}
