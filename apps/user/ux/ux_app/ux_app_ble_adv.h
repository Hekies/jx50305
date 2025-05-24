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
/*file: ux_app_ble_adv.h*/
/*brief: 通信层供业务层调用*/

#ifndef __UX_APP_BLE_ADV_H__
#define __UX_APP_BLE_ADV_H__

#include "bluetooth_bt_api.h"

#define ADV_DATA_LEN_MAX 31

typedef struct
{
    uint8_t user;       // see BLE_ADV_USER_E
    uint8_t adv_handle; // see BLE_CUSTOMER0_ADV_HANDLE etc
    uint8_t manufacturer_data[ADV_DATA_LEN_MAX];
    uint8_t manufacturer_data_len;
    uint8_t service_uuid[ADV_DATA_LEN_MAX];
    uint8_t service_uuid_len;
    bool need_service_uuid; // 是否需要添加service UUID
    gap_adv_param_t *adv_param;
} ble_adv_config_t;

typedef void (*ux_app_adv_data_update_cb)(ble_adv_config_t *config);

bool ux_app_ble_adv_init(ble_adv_config_t *ble_adv_config);
void ux_app_ble_adv_start(void);
void ux_app_ble_adv_stop(void);
void ux_app_ble_adv_register_update_callback(ux_app_adv_data_update_cb callback);

#endif //__UX_APP_BLE_ADV_H__