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
/*brief: 业务层用于spp和gatt的初始化 spp需要设置uuid/rfcomm channel gatt需要设置service uuid/scan uuid/tx uuid/rx uuid */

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

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_public.h"
#include "ux_app_common_init.h"

/****************************************************************************/
// SPP init

void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

void ux_app_common_spp_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_spp_connect_cb \n");
    ux_app_protocol_manager_notify_battery_level();
}

void ux_app_common_spp_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_spp_disconnect_cb \n");

    user_timer_ctrl_start((uint32_t)SLEEP_MODE_TIMER, (uint32_t)ux_app_protocol_manager_stop_sleep_mode, 0, 0, 0);
}

void ux_app_common_gatt_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_connect_cb \n");
}

void ux_app_common_gatt_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_disconnect_cb \n");
}

spp_client_config_t spp_client_config = {
    .max_packet_num = MAX_COMMON_PACKET_NUM,
    .max_packet_size = MAX_COMMON_PACKET_SIZE,
    .uuid = {0xCC, 0x52, 0xF1, 0x7C, 0x48, 0x34, 0x3A, 0x84, 0x8F, 0x49, 0xF5, 0xDF, 0x03, 0x4A, 0x52, 0xCC},
    .rfcomm_channel = {RFCOMM_CHANNEL_RED, RFCOMM_CHANNEL_GREEN},
    .receive_cb = ux_app_common_spp_recv_data,
    .connect_cb = ux_app_common_spp_connect_callback,
    .disconnect_cb = ux_app_common_spp_disconnect_callback};

bool ux_app_common_spp_init(void)
{
    APP_LOG_DBG(0, "ux_app_common_spp_init connect_type:%d \n", nv_userdata_get_connect_type());

    uint8_t spp_chan_num = 0;

    if (nv_userdata_get_connect_type())
    {
        spp_chan_num = 2;
    }
    else
    {
        spp_chan_num = 1;
    }

    return ux_app_spp_client_init(&spp_client_config, spp_chan_num);
}

/****************************************************************************/
// GATT init

void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

gatt_service_config_t gatt_service_config = {
    .scan_uuid = {0},
    .service_uuid_16 = {0xFD, 0x90},
    .service_uuid_128 = {0},
    .tx_character_uuid_128 = {0xCE, 0x45, 0xBC, 0xA3, 0x8C, 0xFC, 0x26, 0x83, 0xE6, 0x45, 0x10, 0x18, 0x43, 0x59, 0x23, 0xCA},
    .rx_character_uuid_128 = {0x9b, 0x2c, 0x65, 0x1b, 0xb2, 0xc1, 0xa2, 0x83, 0x13, 0x4b, 0x10, 0x18, 0x53, 0x53, 0x74, 0x68},
    .receive_cb = ux_app_common_gatt_recv_data,
    .connect_cb = ux_app_common_gatt_connect_callback,
    .disconnect_cb = ux_app_common_gatt_disconnect_callback};

bool ux_app_common_gatt_init(void)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_init connect_type:%d \n", nv_userdata_get_connect_type());

    uint8_t spp_chan_num = 0;

    if (nv_userdata_get_connect_type())
    {
        spp_chan_num = 2;
    }
    else
    {
        spp_chan_num = 1;
    }

    return ux_app_gatt_service_init(&gatt_service_config, spp_chan_num);
}