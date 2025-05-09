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
/*file: ux_app_gatt_server.h*/
/*brief: 通信层供业务层调用*/

#ifndef __UX_APP_GATT_SERVER_H__
#define __UX_APP_GATT_SERVER_H__

#include "bluetooth_bt_api.h"
#include "gatt_service.h"

#define GATT_SERVER_MAX_CHANNELS 2
#define GATT_SERVER_MAX_CONDIXS 4
#define OTA_BUFFER_SIZE_MAX 512 // ota包raw_data大小
#define PAYLOAD_MAX_SIZE (OTA_BUFFER_SIZE_MAX + 11)

typedef void (*ux_app_gatt_server_callback_t)(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

typedef struct
{
    bt_bdaddr_t remote;
    uint8_t device_id;
    uint16_t connhdl; // acl conn handle
    uint8_t conidx;   // 0x00,0x01,0x30,0x31 都是可能的值
    uint8_t is_connected;
} gatt_connect_info_t;

typedef struct
{
    gatt_connect_info_t connect_info;
    ux_app_gatt_server_callback_t receive_cb;
    ux_app_gatt_server_callback_t connect_cb;
    ux_app_gatt_server_callback_t disconnect_cb;
} gatt_channel_info_t;

// for reserve ble只连接主耳所以需要同步给从耳
typedef struct
{
    gatt_connect_info_t connect_info;
    gatt_server_event_t event;
    uint8_t ptrData[PAYLOAD_MAX_SIZE];
    uint16_t length;
} gatt_sync_ble_info_t;

typedef struct
{
    ux_app_gatt_server_callback_t receive_cb;
    ux_app_gatt_server_callback_t connect_cb;
    ux_app_gatt_server_callback_t disconnect_cb;
} gatt_server_config_t;

extern gatt_channel_info_t gatt_channels[GATT_SERVER_MAX_CONDIXS];

bool ux_app_gatt_server_init(const gatt_server_config_t *config);
bool ux_app_gatt_server_recv_callback(uint8_t conidx, uint8_t *ptrData, uint16_t length);
bool ux_app_gatt_server_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

#endif //__UX_APP_GATT_SERVICE_H__