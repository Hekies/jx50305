/***************************************************************************
 *
 * Copyright 2023-2024 liwei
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
#ifndef __APP_AT_FLASH_H__
#define __APP_AT_FLASH_H__

#include <stdio.h>
#include "user_audio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SN_LENTH 16

typedef struct 
{
    FACTORY_IIR_CFG_T eq_cfg;
    uint16_t crc16;
    uint16_t eq_len;
}factory_speaker_iir_eq_config;

typedef struct
{
    uint8_t market_region;//jx503-05项目，用于船运的标志
    uint8_t ear_color;
    uint16_t factory_wear_offset0_no_use;
	uint16_t factory_wear_offset1_no_use;
    uint8_t ear_sn[SN_LENTH];
    factory_speaker_iir_eq_config at_eq;
    uint32_t baseline_value_p[8];
    uint32_t baseline_value_n[4];
    uint8_t bt_name_flag;
	int factory_wear_offset0;
	int factory_wear_offset1;
}odm_factory_record_type_t;

#ifdef SDK_WITH_USER_PROGRAM
// ������ɫ �ʺϱ�˼Э��
typedef enum
{
    ERA_COLOR_INVALID = 0,              // 无效
    EAR_COLOR_BLACK = 1,                // 黑色
    EAR_COLOR_WHITE = 2,                // 白色
    EAR_COLOR_GRAY = 3,                 // 灰色
    EAR_COLOR_BLUE = 4,                 // 蓝色
    EAR_COLOR_PINK = 5,                 // 粉色
    EAR_COLOR_GREEN = 6,                // 绿色
    EAR_COLOR_PURPLE = 7,               // 紫色 
    EAR_COLOR_RED = 8,                  // 红色
    EAR_COLOR_GOLD = 9,                 // 金色
    EAR_COLOR_SILVER = 10,              // 银色
    EAR_COLOR_GRADIENT = 11,            // 渐变色
    EAR_COLOR_TRANSPARENT_GRAY = 12,    // 透明灰色
    EAR_COLOR_TRANSLUCENT_WHITE = 13    // 透白色
} ear_color_enum_t;
#endif
typedef struct
{
    uint8_t ear_tx_power;
}pcba_factory_record_type_t;

extern odm_factory_record_type_t odm_factory_data;
extern pcba_factory_record_type_t pcba_factory_data;

uint8_t at_tx_power_read_to_flash(void);

void at_tx_power_write_to_flash(uint8_t power);

int at_spk_calib_write_to_flash(FACTORY_IIR_CFG_T *eq_buf,uint16_t crc16,uint16_t len);

int at_spk_calib_read_to_flash(factory_speaker_iir_eq_config *at_eq_cmd_buff);

uint8_t at_market_region_read_to_flash(void);

void at_market_region_write_to_flash(uint8_t region);

uint8_t at_ear_color_read_to_flash(void);

void at_ear_color_write_to_flash(uint8_t color);

int at_wear_offset0_read_to_flash(void);

int at_wear_offset0_write_to_flash(uint8_t offset);

int at_wear_offset1_read_to_flash(void);

int at_wear_offset1_write_to_flash(uint8_t offset);

void at_sn_read_to_flash(uint8_t *buff);

int at_sn_write_to_flash(uint8_t *buff);

void at_eq_read_to_flash(FACTORY_IIR_CFG_T *buff);

uint8_t at_bt_name_read_to_flash(void);

void at_bt_name_write_to_flash(uint8_t flag);

#ifdef __cplusplus
}
#endif

#endif

