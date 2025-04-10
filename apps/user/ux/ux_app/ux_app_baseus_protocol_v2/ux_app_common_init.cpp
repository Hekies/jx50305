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
/*file: ux_app_common_init.cpp*/
/*brief: 业务层用于spp/gatt/adv的初始化 spp需要设置uuid/rfcomm channel gatt需要设置service uuid/scan uuid/tx uuid/rx uuid adv需要设置广播数据*/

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
#include "system.h"
#include "ble_core_common.h"
#include "ux_bt.h"
#include "app_ble.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

/****************************************************************************/
// SPP init 用于连接Android APP

void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

void ux_app_common_spp_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_protocol_manager_notify_battery_level();
    user_timer_ctrl_stop((uint32_t)SLEEP_MODE_TIMER);
}

void ux_app_common_spp_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_spp_disconnect_cb \n");
    user_timer_ctrl_start((uint32_t)SLEEP_MODE_TIMER, (uint32_t)ux_app_common_stop_sleep_mode, 0, 0, 0);
}

static spp_client_config_t spp_client_config = {
    .max_packet_num = MAX_COMMON_PACKET_NUM,
    .max_packet_size = MAX_COMMON_PACKET_SIZE,
    .uuid = {0xCC, 0x52, 0xF1, 0x7C, 0x48, 0x34, 0x3A, 0x84, 0x8F, 0x49, 0xF5, 0xDF, 0x03, 0x4A, 0x52, 0xCC},
    .rfcomm_channel = {RFCOMM_CHANNEL_RED
#if (SPP_CLIENT_MAX_CHANNELS > 1)
    , RFCOMM_CHANNEL_GREEN},
#else
    },
#endif
    .receive_cb = ux_app_common_spp_recv_data,
    .connect_cb = ux_app_common_spp_connect_callback,
    .disconnect_cb = ux_app_common_spp_disconnect_callback};

bool ux_app_common_spp_init(void)
{
    return ux_app_spp_client_init(&spp_client_config);
}

/****************************************************************************/
// GATT init 用于连接IOS APP

void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

void ux_app_common_gatt_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_connect_cb \n");
    user_timer_ctrl_stop((uint32_t)SLEEP_MODE_TIMER);
}

void ux_app_common_gatt_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_disconnect_cb \n");
    user_timer_ctrl_start((uint32_t)SLEEP_MODE_TIMER, (uint32_t)ux_app_common_stop_sleep_mode, 0, 0, 0);
}

static gatt_service_config_t gatt_service_config = {
    .receive_cb = ux_app_common_gatt_recv_data,
    .connect_cb = ux_app_common_gatt_connect_callback,
    .disconnect_cb = ux_app_common_gatt_disconnect_callback};

bool ux_app_common_gatt_init(void)
{
    return ux_app_gatt_service_init(&gatt_service_config);
}

/****************************************************************************/
// ADV init 用于IOS APP搜索到设备发起连接

static ble_adv_config_t ble_adv_config = {
    .user = USER_BLE_CUSTOMER_0,
    .adv_handle = BLE_CUSTOMER0_ADV_HANDLE,
    .manufacturer_data = {0},
    .manufacturer_data_len = 0,
    .service_uuid = {0},
    .service_uuid_len = 0,
    .adv_param = NULL};

bool ux_app_common_adv_init(void)
{
    uint8_t index = 0;

    uint8_t service_uuid[16] = {
        0x68, 0x25, 0x78, 0x34, 0x73, 0x99, 0x74, 0x4E,
        0x11, 0xAE, 0xF7, 0x29, 0xA4, 0x7A, 0x52, 0x53};

    uint8_t local_bt_mac[6] = {0};
    uint8_t local_ble_mac[6] = {0};
    ux_bt_get_bt_mac_addr(local_bt_mac);
    bt_get_local_ble_address(local_ble_mac);

    //1.根据协议需要构建service_uuid
    for (int i = 0; i < 16; i++)
    {
        ble_adv_config.service_uuid[index++] = service_uuid[i];
    }

    ble_adv_config.service_uuid_len = index;

    if (index > ADV_DATA_LEN_MAX)
    {
        APP_LOG_DBG(0, "ux_app_common_adv_init service_uuid_len error %d", index);
        return false;
    }

    //2.根据协议需要构建manufacturer_data
    index = 0;
    for (int i = 0; i < 6; i++)
    {
        ble_adv_config.manufacturer_data[index++] = local_bt_mac[i];
    }

    // ux_app_protocol_manager_reverse_addr(local_ble_mac);
    for (int i = 0; i < 6; i++)
    {
        ble_adv_config.manufacturer_data[index++] = local_ble_mac[i];
    }

    ble_adv_config.manufacturer_data[index++] = 0x01; // 左耳
    ble_adv_config.manufacturer_data_len = index;

    if (index > ADV_DATA_LEN_MAX)
    {
        APP_LOG_DBG(0, "ux_app_common_adv_init manufacturer_data_len error %d", index);
        return false;
    }

    return ux_app_ble_adv_init(&ble_adv_config);
}