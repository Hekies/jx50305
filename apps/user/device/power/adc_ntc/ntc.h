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
#ifndef __NTC_H__
#define __NTC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

#define NTC_VDD    1700    // mv
#ifdef PRODUCT_PM136
#define NTC_SERIES_RESISTANCE_R1    120    // K ohm
#else
#define NTC_SERIES_RESISTANCE_R1    100    // K ohm
#endif

#define NTC_TABLE_NUM    146

typedef enum {
    REG_N20 = 11500,
    REG_N15 = 8490,
    REG_N10 = 6347,
    REG_N5 = 4745,
    REG_0 = 3597,
    REG_5 = 2745,
    REG_10 = 2114,
    REG_15 = 1640,
    REG_20 = 1286,
    REG_25 = 990,
    REG_30 = 787,
    REG_35 = 628,
    REG_40 = 505,
    REG_45 = 409,
    REG_50 = 331,
    REG_55 = 271,
    REG_60 = 222,
    REG_65 = 183,
    REG_70 = 152,
    REG_75 = 126,
    REG_80 = 106,
    REG_85 = 89,
} NTC_REG_TEMP_TABLE;

typedef struct {
    int16_t temp_min;
    int16_t temp_max;
    float res_table[NTC_TABLE_NUM];
} NTC_TABLE;

void battery_ntc_init(void);

int ntc_capture_run(void);

int16_t ntc_get_battery_temperature();

void ntc_sample_update(uint16_t value);

uint16_t ntc_get_adc_volt(void);

#ifdef __cplusplus
}
#endif
#endif
