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
#include "adc.h"
#include "ntc.h"
#include <string.h>
#include "cmsis_os.h"
#include "hal_gpadc.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "device_adapter.h"

#define BATTERY_VOLT_COUNT (5)

#define ADC_BATTERY_LOWER_LIMIT_MV    (2800)
#define ADC_BATTERY_SAMPLE_DEFAULT_MV (4200)

#define ADC_INIT_SAMPLE_PERIODIC_MS (100)
#define ADC_SAMPLE_ONCE_MS (500)

static ADC_SAMPLE_T g_adc_sample = { 0 };

static void adc_timer_handler(void const *param);

osTimerDef (adc, adc_timer_handler);
static osTimerId g_adc_timer = NULL;

static void adc_timer_handler(void const *param)
{
    if (g_adc_sample.count < BATTERY_VOLT_COUNT) {
        adc_capture_open();
        ntc_capture_run();
    } else {
        osTimerStop(g_adc_timer);
        device_msg_send(POWER_EVENT_HEART, NULL, 0);
    }
}

void battery_adc_ntc_open()
{
    // adc ntc init
    if (g_adc_timer == NULL || osTimerIsRunning(g_adc_timer)) {
        return;
    }

    osTimerStart(g_adc_timer, ADC_SAMPLE_ONCE_MS);
    adc_capture_open();
    ntc_capture_run();
}

void battery_adc_ntc_init()
{
    return;
    // adc ntc init
    if (g_adc_timer == NULL) {
        g_adc_timer = osTimerCreate(osTimer(adc), osTimerPeriodic, NULL);
    }
    if (!osTimerIsRunning(g_adc_timer)) {
        osTimerStart(g_adc_timer, ADC_INIT_SAMPLE_PERIODIC_MS);
        adc_capture_open();
        ntc_capture_run();
    }
}

uint16_t adc_sample_insert(ADC_SAMPLE_T *adc_sample, uint16_t volt)
{
    if (adc_sample == NULL) {
        return 0;
    }

    uint16_t buf_size = ARRAY_SIZE(adc_sample->volt_buf);

    if (adc_sample->count < buf_size) {
        adc_sample->volt_buf[adc_sample->count] = volt;
        adc_sample->sum_volt += volt;
        adc_sample->count++;
    } else {
        adc_sample->sum_volt -= adc_sample->volt_buf[adc_sample->count % buf_size];
        adc_sample->volt_buf[adc_sample->count % buf_size] = volt;
        adc_sample->count++;
        adc_sample->sum_volt += volt;
    }
    return adc_sample->count;
}

// static int app_battery_charger_handle_process(void);
void app_battery_gpadc_irq_handler(uint16_t irq_val, HAL_GPADC_MV_T volt)
{
    HAL_GPADC_MV_T vbat = volt << 2;

    // POWER_TRACE(0,"%s vbat sample:%d", __func__, vbat);
    if ((volt == HAL_GPADC_BAD_VALUE) || (vbat <= ADC_BATTERY_LOWER_LIMIT_MV)) {
        return;
    }

    adc_sample_insert(&g_adc_sample, volt);
}

void adc_capture_open(void)
{
    return;
    hal_gpadc_open(HAL_GPADC_CHAN_BATTERY, HAL_GPADC_ATP_ONESHOT, app_battery_gpadc_irq_handler);
}

uint16_t adc_battery_voltage()
{
    static int16_t ntc_test = 3670;
    ntc_test -= 5;
    return (ntc_test < 3200) ? 3200 : ntc_test;

    // static int16_t ntc_test = 3700;
    // ntc_test += 5;
    // return (ntc_test > 4400) ? 4400 : ntc_test;

    return ADC_BATTERY_SAMPLE_DEFAULT_MV; // pending
    if (g_adc_sample.count == 0) {
        return ADC_BATTERY_SAMPLE_DEFAULT_MV;
    }
    return (g_adc_sample.count < BATTERY_VOLT_COUNT) ? (g_adc_sample.sum_volt / g_adc_sample.count) : \
                                                       (g_adc_sample.sum_volt / BATTERY_VOLT_COUNT);
}

/***********************************adapte to sdk*****************************************/
uint16_t g_bat_voltage = 0;

uint16_t adc_get_battery_voltage()
{
    return g_bat_voltage;
}

void adc_sample_update(uint16_t value)
{
    g_bat_voltage = value;
}

