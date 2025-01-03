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
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

#define SAMPLE_BUF_SIZE 5

typedef struct {
    uint32_t count;
    uint32_t sum_volt;
    uint16_t volt_buf[SAMPLE_BUF_SIZE];
} ADC_SAMPLE_T;

uint16_t adc_sample_insert(ADC_SAMPLE_T *adc_sample, uint16_t volt);

void battery_adc_ntc_init();

void adc_capture_open(void);

uint16_t adc_get_battery_voltage();

void adc_sample_update(uint16_t value);

void battery_adc_ntc_init();

void battery_adc_ntc_open();

#ifdef __cplusplus
}
#endif
#endif
