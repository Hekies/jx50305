/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*****************************header include********************************/
#include "string.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_customif_cmd.h"
#include "bts_core_if.h"

#ifdef SDK_WITH_USER_PROGRAM
#include "bt.h"
#include "ux_app_protocol_manager.h"
#include "ux_app_gatt_server.h"
#include "app_ui_api.h"
#endif

#if defined(IBRT)

/*********************external function declaration*************************/

/*********************internal function declaration*************************/
static void app_ibrt_customif_test1_cmd_send(uint8_t *p_buff, uint16_t length);
static void app_ibrt_customif_test1_cmd_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

static void app_ibrt_customif_test2_cmd_send(uint8_t *p_buff, uint16_t length);
static void app_ibrt_customif_test2_cmd_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
static void app_ibrt_customif_test2_cmd_send_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
static void app_ibrt_customif_test2_cmd_send_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
static void app_ibrt_customif_test2_cmd_send_tx_done_handler(uint16_t cmdcode, uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen);
static const app_tws_cmd_instance_t g_ibrt_custom_cmd_handler_table[]=
{
    {
        APP_IBRT_CUSTOM_CMD_TEST1,                              "TWS_CMD_TEST1",
        app_ibrt_customif_test1_cmd_send,
        app_ibrt_customif_test1_cmd_send_handler,               0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,           app_ibrt_custom_cmd_rsp_handler_null,
        app_ibrt_custom_cmd_tx_done_handler_null,
        APP_TWS_CMD_PRIO_0
    },
    {
        APP_IBRT_CUSTOM_CMD_TEST2,                              "TWS_CMD_TEST2",
        app_ibrt_customif_test2_cmd_send,
        app_ibrt_customif_test2_cmd_send_handler,               RSP_TIMEOUT_DEFAULT,
        app_ibrt_customif_test2_cmd_send_rsp_timeout_handler,   app_ibrt_customif_test2_cmd_send_rsp_handler,
        app_ibrt_customif_test2_cmd_send_tx_done_handler,
        APP_TWS_CMD_PRIO_0
    },
#ifdef SDK_WITH_USER_PROGRAM
#ifndef USER_STEREO_CFG
    {
        APP_IBRT_CUSTOM_CMD_USER_MSG_SYNC,                   "APP_IBRT_CUSTOM_CMD_USER_MSG_SYNC",
        tws_msg_send,
        tws_msg_receive_handle,                              0,
        app_ibrt_cmd_rsp_timeout_handler_null,               app_ibrt_cmd_rsp_handler_null
    },
    {
        APP_IBRT_CUSTOM_CMD_USER_DATA_SYNC,                   "APP_IBRT_CUSTOM_CMD_USER_DATA_SYNC",
        tws_data_send,
        tws_data_receive_handle,                              0,
        app_ibrt_cmd_rsp_timeout_handler_null,                app_ibrt_cmd_rsp_handler_null
    },
#endif

    {
        APP_IBRT_CUSTOM_CMD_OTA_DATA_SYNC, 						"TWS_CMD_OTA_DATA_SYNC",
        app_ibrt_ota_data_send,
        app_ibrt_ota_data_recv,							     0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,			app_ibrt_custom_cmd_rsp_handler_null
    },

    {
		APP_IBRT_CUSTOM_CMD_BLE_INFO_SYNC, 						"TWS_CMD_SYNC_BLE_INFO",
		app_ibrt_master_ble_info_send,
		app_ibrt_slave_ble_info_recv,							0,
		app_ibrt_custom_cmd_rsp_timeout_handler_null,			app_ibrt_custom_cmd_rsp_handler_null
	},

#endif
};

static app_tws_cmd_timer_instance_t *g_ibrt_custom_cmd_handler_var_table[ARRAY_SIZE(g_ibrt_custom_cmd_handler_table)];
/****************************function defination****************************/
int app_ibrt_customif_cmd_table_get(void **cmd_tbl, void ***cmd_var_tbl, uint16_t *cmd_size)
{
    *cmd_tbl = (void *)&g_ibrt_custom_cmd_handler_table;
    *cmd_size = ARRAY_SIZE(g_ibrt_custom_cmd_handler_table);
    *cmd_var_tbl = (void **)&g_ibrt_custom_cmd_handler_var_table;
    return 0;
}

void app_ibrt_customif_cmd_test(ibrt_custom_cmd_test_t *cmd_test)
{
    tws_ctrl_send_cmd(APP_IBRT_CUSTOM_CMD_TEST1, (uint8_t*)cmd_test, sizeof(ibrt_custom_cmd_test_t));
    tws_ctrl_send_cmd(APP_IBRT_CUSTOM_CMD_TEST2, (uint8_t*)cmd_test, sizeof(ibrt_custom_cmd_test_t));
}

static void app_ibrt_customif_test1_cmd_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_TEST1, p_buff, length);
    EARBUDS_TRACE(1, "%s", __func__);
}

static void app_ibrt_customif_test1_cmd_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    EARBUDS_TRACE(1, "%s", __func__);
}

static void app_ibrt_customif_test2_cmd_send(uint8_t *p_buff, uint16_t length)
{
    EARBUDS_TRACE(1, "%s", __func__);
    app_ibrt_send_cmd_with_rsp(APP_IBRT_CUSTOM_CMD_TEST2, p_buff, length);
}

static void app_ibrt_customif_test2_cmd_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    EARBUDS_TRACE(1, "%s", __func__);
    tws_ctrl_send_rsp(APP_IBRT_CUSTOM_CMD_TEST2, rsp_seq, p_buff, length);
}

static void app_ibrt_customif_test2_cmd_send_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    EARBUDS_TRACE(1, "%s", __func__);
}

static void app_ibrt_customif_test2_cmd_send_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    EARBUDS_TRACE(1, "%s", __func__);
}

static void app_ibrt_customif_test2_cmd_send_tx_done_handler(uint16_t cmdcode, uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    EARBUDS_TRACE(1, "%s", __func__);
}

void app_ibrt_ota_data_send(uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "app_ibrt_ota_data_send: Sending %d bytes OTA data to peer", length);
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTA_DATA_SYNC, ptrData, length);
}

void app_ibrt_ota_data_recv(uint16_t rsp_seq, uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "app_ibrt_ota_data_recv: Received %d bytes OTA data from peer", length);
    ux_app_protocol_manager_ota_data_recv(ptrData, length);
}

#ifdef SDK_WITH_USER_PROGRAM
void app_ibrt_master_ble_info_send(uint8_t *ptrData, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_BLE_INFO_SYNC, ptrData, length);
}


void app_ibrt_slave_ble_info_recv(uint16_t rsp_seq, uint8_t *ptrData, uint16_t length)
{
    if (bt_get_tws_role() != TWS_SLAVE_ROLE)
    {
		APP_LOG_DBG(0, "GATT_SERVER app_ibrt_slave_ble_info_recv not slave, skip processing");
		return;
    }

    if (ptrData == NULL || length < sizeof(gatt_sync_ble_info_t))
    {
        APP_LOG_DBG(0, "GATT_SERVER app_ibrt_slave_ble_info_recv: invalid data pointer or length %d", length);
        return;
    }

    gatt_sync_ble_info_t *sync_ble_info = (gatt_sync_ble_info_t *)ptrData;
    char device_name[32] = {0};
    uint8_t nameLen = 0;
    app_ui_get_remote_name(&sync_ble_info->connect_info.remote, device_name, &nameLen);

    // 根据接收到的事件类型更新从耳的GATT连接状态
    for (int i = 0; i < GATT_SERVER_MAX_CONDIXS; i++)
    {
        if (gatt_channels[i].connect_info.conidx == sync_ble_info->connect_info.conidx)
        {
            // 更新连接信息
            memcpy(&gatt_channels[i].connect_info, &sync_ble_info->connect_info, sizeof(gatt_connect_info_t));

            // 根据事件类型调用对应回调
            switch (sync_ble_info->event)
            {
                case GATT_SERV_EVENT_CHAR_WRITE: // 接收数据
                {
                    if (gatt_channels[i].connect_info.is_connected && gatt_channels[i].receive_cb && sync_ble_info->length > 0)
                    {
                        APP_LOG_DBG(0, "GATT_SERVER recv data con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n", sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl,
                                    sync_ble_info->connect_info.remote.address[0], sync_ble_info->connect_info.remote.address[1], sync_ble_info->connect_info.remote.address[2],
                                    sync_ble_info->connect_info.remote.address[3], sync_ble_info->connect_info.remote.address[4], sync_ble_info->connect_info.remote.address[5],
                                    device_name);

                        // 按每16字节为一组dump接收到的数据
                        APP_LOG_DBG(0, "GATT_SERVER received data (%d bytes):", sync_ble_info->length);
                        for (uint32_t offset = 0; offset < sync_ble_info->length; offset += 16)
                        {
                            uint32_t line_size = ((offset + 16) <= sync_ble_info->length) ? 16 : (sync_ble_info->length - offset);
                            APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
                            APP_LOG_DUMP(&sync_ble_info->ptrData[offset], line_size);
                        }

                        gatt_channels[i].receive_cb(gatt_channels[i].connect_info.remote,
                                                    sync_ble_info->ptrData,
                                                    sync_ble_info->length);
                    }
                    break;
                }

                case GATT_SERV_EVENT_DESC_WRITE: // 后台杀掉app 通知0x0,打开app连接上就会通知0x1
                {
                    bool is_connected = false;
                    is_connected = gatt_channels[i].connect_info.is_connected;

                    if (is_connected && gatt_channels[i].connect_cb)
                    {
                        APP_LOG_DBG(0, "GATT_SERVER connected con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n",
                                    sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl,
                                    sync_ble_info->connect_info.remote.address[0], sync_ble_info->connect_info.remote.address[1], sync_ble_info->connect_info.remote.address[2],
                                    sync_ble_info->connect_info.remote.address[3], sync_ble_info->connect_info.remote.address[4], sync_ble_info->connect_info.remote.address[5],
                                    device_name);

                        gatt_channels[i].connect_cb(gatt_channels[i].connect_info.remote,
                                                    sync_ble_info->length > 0 ? sync_ble_info->ptrData : NULL,
                                                    sync_ble_info->length);
                    }
                    else if (!is_connected && gatt_channels[i].connect_cb)
                    {
                        APP_LOG_DBG(0, "GATT_SERVER notify_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n",
                                    sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl,
                                    sync_ble_info->connect_info.remote.address[0], sync_ble_info->connect_info.remote.address[1], sync_ble_info->connect_info.remote.address[2],
                                    sync_ble_info->connect_info.remote.address[3], sync_ble_info->connect_info.remote.address[4], sync_ble_info->connect_info.remote.address[5],
                                    device_name);

                        gatt_channels[i].disconnect_cb(gatt_channels[i].connect_info.remote,
                                                    sync_ble_info->length > 0 ? sync_ble_info->ptrData : NULL,
                                                    sync_ble_info->length);
                    }

                    break;
                }

                case GATT_SERV_EVENT_MTU_CHANGED:
                {
                    APP_LOG_DBG(0, "GATT_SERVER GATT_SERV_EVENT_MTU_CHANGED con_idx:%02x connhdl:%d \n", sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl);
                    break;
                }

                case GATT_SERV_EVENT_CONN_CLOSED: // 关闭经典蓝牙则会到此状态 同时gatt/ble也会断开
                {
                    if (!gatt_channels[i].connect_info.is_connected && gatt_channels[i].disconnect_cb)
                    {
                        APP_LOG_DBG(0, "GATT_SERVER close_disc con_idx:%02x connhdl:%d %02x:%02x:%02x:%02x:%02x:%02x %s \n",
                                    sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl,
                                    sync_ble_info->connect_info.remote.address[0], sync_ble_info->connect_info.remote.address[1], sync_ble_info->connect_info.remote.address[2],
                                    sync_ble_info->connect_info.remote.address[3], sync_ble_info->connect_info.remote.address[4], sync_ble_info->connect_info.remote.address[5],
                                    device_name);

                        gatt_channels[i].disconnect_cb(gatt_channels[i].connect_info.remote,
                                                    sync_ble_info->length > 0 ? sync_ble_info->ptrData : NULL,
                                                    sync_ble_info->length);
                    }
                    break;
                }

                case GATT_SERV_EVENT_CONN_OPENED: // 该状态不代表gatt/ble一定连接上
                {
                    APP_LOG_DBG(0, "GATT_SERVER GATT_SERV_EVENT_CONN_OPENED con_idx:%02x connhdl:%d \n", sync_ble_info->connect_info.conidx, sync_ble_info->connect_info.connhdl);
                    break;
                }

                default:
                {
                    break;
                }

                break;
            }            
        }
    }
}
#endif

#endif /* IBRT */
