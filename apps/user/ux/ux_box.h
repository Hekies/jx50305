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
#ifndef __UX_BOX_H__
#define __UX_BOX_H__

#include <stdio.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UX_BOX_DEBUG_OPEN

#ifdef UX_WEAR_DEBUG_OPEN
#define UX_BOX_TRACE(n, s, ...)      TRACE(n, "[UX_BOX]" s, ##__VA_ARGS__)
#else
#define UX_BOX_TRACE(...)
#endif

#if defined(PRODUCT_PM136)
typedef enum {
    EARBUD_CONN_STATUS_INIT = 0x00,
    EARBUD_CONN_STATUS_TWS_CONNECTED = 0x12,
    EARBUD_CONN_STATUS_TWS_DISCONNECTED = 0x13,
    EARBUD_CONN_STATUS_MOBILE_CONNECTED = 0x14,
    EARBUD_CONN_STATUS_MOBILE_DISCONNECTED = 0x15,
    EARBUD_CONN_STATUS_PAIRING = 0x16,
}EARBUD_CONN_STATUS_T;

typedef enum {
    UX_BAUSE_INVAILD = 0x00,
    UX_BAUSE_ENTER_SHIP_MODE = 0x01,
}UX_SHIP_MODE_CMD;
#endif

void ux_box_init(void);
void ux_send_to_box(uint8_t *data, uint16_t lenth);
bool ux_get_lowbattery_openbox_status(void);
#ifdef PRODUCT_LAVA
void ux_set_record_peeraddr(bool enable);
bool ux_get_record_peeraddr(void);
#endif
#ifdef BOX_V3_BASEUS
void factory_touch_test(uint8_t key_event);
void ux_receive_from_box(uint8_t *data, uint8_t lenth);
#endif
#ifdef __cplusplus
}
#endif
#endif

