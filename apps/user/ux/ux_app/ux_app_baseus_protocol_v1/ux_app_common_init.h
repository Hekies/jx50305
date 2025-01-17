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

#ifndef __UX_APP_COMMON_INIT_H__
#define __UX_APP_COMMON_INIT_H__

#include "bluetooth_bt_api.h"

#define MAX_COMMON_PACKET_SIZE 664
#define MAX_COMMON_PACKET_NUM 2

bool ux_app_common_spp_init(void);
bool ux_app_common_gatt_init(void);
bool ux_app_common_adv_init(void);
void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);
void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

#endif //__UX_APP_COMMON_INIT_H__