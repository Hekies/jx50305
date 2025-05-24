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
/*file: ux_app_common_init.h*/
/*brief: 业务层用于spp/gatt/adv的初始化 spp需要设置uuid/rfcomm channel gatt需要设置service uuid/scan uuid/tx uuid/rx uuid adv需要设置广播数据*/

#ifndef __UX_APP_COMMON_INIT_H__
#define __UX_APP_COMMON_INIT_H__

#include "bluetooth_bt_api.h"

#define MAX_COMMON_PACKET_SIZE 664
#define MAX_COMMON_PACKET_NUM 2
#define SUPPORT_TWO_APP 0 // 支持两个APP spp需要建立两个通道
#define USE_16BIT_SERVICE_UUID 0 // 使用16bit的service uuid 或者 128bit的service uuid

#if USE_16BIT_SERVICE_UUID
#define service_uuid_16 0x1800
#else
#define service_uuid_128 \
    0xA5, 0xA5, 0x00, 0xB2, 0x25, 0x00, 0x23, 0x9B, 0xE1, 0x11, 0x02, 0xD1, 0x00, 0x11, 0x00, 0x00
#endif

#define tx_character_uuid_128 \
    0xA5, 0xA5, 0x00, 0xB2, 0x25, 0x00, 0x23, 0x9B, 0xE1, 0x11, 0x02, 0xD1, 0x02, 0x11, 0x00, 0x00 // notify 耳机->app
#define rx_character_uuid_128 \
    0xA5, 0xA5, 0x00, 0xB2, 0x25, 0x00, 0x23, 0x9B, 0xE1, 0x11, 0x02, 0xD1, 0x01, 0x11, 0x00, 0x00 // write app->耳机

bool ux_app_common_spp_init(void);
bool ux_app_common_gatt_init(void);
bool ux_app_common_adv_init(void);
void ux_app_common_adv_data_update(ble_adv_config_t *ble_adv_config);
void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);
void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

#endif //__UX_APP_COMMON_INIT_H__