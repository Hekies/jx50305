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
#ifndef __UX_WEAR_H__
#define __UX_WEAR_H__

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void ux_bt_wear_tws_sync_process(uint8_t* p_buff, uint16_t length);
void ux_wear_process(uint32_t event);
void ux_wear_handle(bool type, uint8_t wear_state);
void ux_audio_channel_select(void);
void ux_channel_set(uint8_t cfg);
void ux_wear_init(void);

#ifdef __cplusplus
}
#endif
#endif

