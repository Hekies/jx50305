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
#include "ntc.h"
#include "adc.h"
#include "hal_gpadc.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "device_adapter.h"

#define NTC_CAPTURE_TEMPERATURE_STEP (4)
#define NTC_CAPTURE_TEMPERATURE_REF (15)
#define NTC_CAPTURE_VOLTAGE_REF (1100)

#define NTC_TEMPERATURE_DEFAULT (20)

static ADC_SAMPLE_T g_ntc_sample = { 0 };
static const NTC_TABLE g_ntc_table = {
    .temp_min = -20,
    .temp_max = 125,
    .res_table = {
/*        1135,  1068,  1004,  945,   889.6, 837.8, 789.3, 743.9, 701.3, 661.5, 624.1, 589,   556.2, 525.3, 496.3,
        469.1, 443.5, 419.5, 396.9, 375.6, 355.6, 336.8, 319.1, 302.4, 286.7, 271.8, 257.8, 244.7, 232.2, 220.5,
        209.4, 198.9, 189,   179.7, 170.9, 164.9, 154.6, 147.2, 140.1, 133.4, 127,   121,   115.4, 110,   104.8,
        100,   95.4,  91.04, 86.9,  82.97, 79.23, 75.69, 72.32, 69.12, 66.07, 63.18, 60.42, 57.81, 55.31, 52.94,
        50.68, 48.53, 46.49, 44.53, 42.67, 40.9,  39.21, 37.6,  36.06, 34.6,  33.19, 31.86, 30.58, 29.36, 28.2,
        27.09, 26.03, 25.01, 24.04, 23.11, 22.22, 21.37, 20.56, 19.78, 19.04, 18.32, 17.64, 16.99, 16.36, 15.76,
        15.18, 14.63, 14.1,  13.6,  13.11, 12.64, 12.19, 11.76, 11.35, 10.96, 10.58, 10.21, 9.859, 9.522, 9.198,
        8.887, 8.587, 8.299, 8.022, 7.756, 7.5,   7.254, 7.016, 6.788, 6.568, 6.357, 6.153, 5.957, 5.768, 5.586,
        5.41,  5.241, 5.078, 4.921, 4.769, 4.623, 4.482, 4.346, 4.215, 4.088, 3.966, 3.848, 3.734, 3.624, 3.518,
        3.415, 3.316, 3.22,  3.128, 3.038, 2.952, 2.868, 2.787, 2.709, 2.634, 2.561*/
        1149.551 	,1074.818 	,1016.342 	,952.3548 	,899.5857 	,848.9867 	,799.9286 	,754.5072 	,712.919 	,
        673.0681 	,634.6506 	,595.5909 	,563.6454 	,533.7986 	,502.8129 	,474.5533 	,449.1953 	,424.8225 	,
        401.3467 	,379.829 	,359.6101 	,339.4876 	,321.8514 	,305.3769 	,289.4793 	,274.4975 	,260.2756 	,
        247.1127 	,234.388 	,222.5525 	,211.3783 	,200.809 	,190.9387 	,181.5822 	,172.5997 	,163.9667 	,
        155.9198 	,148.5688 	,141.4519 	,134.7597 	,128.5818 	,122.7726 	,117.3797 	,112.0325 	,104.01 	,
        99.02123 	,94.37716 	,90.1863 	,86.0991 	,82.34827 	,78.64279 	,75.22098 	,71.8488 	,68.65527 	,
        65.73422 	,62.79484 	,60.16609 	,57.58236 	,55.08625 	,52.74331 	,50.5321 	,48.32128 	,46.35014 	,
        44.44222 	,42.60309 	,40.8541 	,39.15062 	,37.53471 	,35.99222 	,34.52881 	,33.12912 	,31.82129 	,
        30.56483 	,29.35312 	,28.19112 	,27.07941 	,26.01338 	,24.98894 	,24.02531 	,23.10112 	,22.21289 	,
        21.30679 	,20.55293 	,19.77566 	,19.03498 	,18.32104 	,17.63391 	,16.97691 	,16.35778 	,15.75412 	,
        15.17522 	,14.61989 	,14.09633 	,13.58281 	,13.09088 	,12.63056 	,12.17812 	,11.75376 	,11.33772 	,
        10.93278 	,10.55806 	,10.18563 	,9.837418 	,9.495083 	,9.174747 	,8.86501 	,8.562467 	,8.275345 	,
        7.994753 	,7.728715 	,7.47273 	,7.222902 	,6.986364 	,6.758345 	,6.538819 	,6.324584 	,6.121049 	,
        5.924526 	,5.735605 	,5.55002 	,5.374827 	,5.205603 	,5.042509 	,4.885282 	,4.733405 	,4.586338 	,
        4.444627 	,4.308118 	,4.176424 	,4.049853 	,3.92729 	,3.808922 	,3.69464 	,3.583898 	,3.476978 	,
        3.372887 	,3.273108 	,3.179483 	,3.086255 	,2.99645 	,2.908906 	,2.82516 	,2.745489 	,2.666299 	,
        2.58983 	,2.51803
    }
};

int16_t ntc_search_temperature(float ntc_r)
{
    int16_t temperature = NTC_TEMPERATURE_DEFAULT;
    int16_t left = 0, mid = 0;
    int16_t right = NTC_TABLE_NUM - 1;

    if (ntc_r <= g_ntc_table.res_table[NTC_TABLE_NUM - 1]) {
        temperature = g_ntc_table.temp_max;
    } else if (ntc_r >= g_ntc_table.res_table[0]) {
        temperature = g_ntc_table.temp_min;
    } else {
        while (left + 1 < right) {
            mid = left + (right - left) / 2;
            if (ntc_r < g_ntc_table.res_table[mid]) {
                left = mid;
            } else if (ntc_r > g_ntc_table.res_table[mid]) {
                right = mid;
            } else {
                return g_ntc_table.temp_min + mid;
            }
        }

        if (ntc_r <= g_ntc_table.res_table[right] + (g_ntc_table.res_table[left] - g_ntc_table.res_table[right]) / 2) {
            temperature = g_ntc_table.temp_min + right;
        } else {
            temperature = g_ntc_table.temp_min + left;
        }
    }

    return temperature;
}

static int16_t ntc_get_temperature(uint16_t ntc_r_1000)
{
    int16_t temperature = 25;

    if (ntc_r_1000 > REG_N20) {
        temperature = -20+1;
    } else if (ntc_r_1000 >= REG_N15 ) {
        temperature = -20 + 5*(REG_N20 - ntc_r_1000)/(REG_N20-REG_N15);
    } else if (ntc_r_1000 >= REG_N10 ) {
        temperature = -15 + 5*(REG_N15 - ntc_r_1000)/(REG_N15-REG_N10);
    } else if (ntc_r_1000 >= REG_N5 ) {
        temperature = -10 + 5*(REG_N10 - ntc_r_1000)/(REG_N10-REG_5);
    } else if (ntc_r_1000 >= REG_0 ) {
        temperature = -5 + 5*(REG_N5 - ntc_r_1000)/(REG_N5-REG_0);
    } else if(ntc_r_1000 >= REG_5) {
        temperature = 0 + 5*(REG_0 - ntc_r_1000)/(REG_0-REG_5);
    } else if(ntc_r_1000 >= REG_10) {
        temperature = 5 + 5*(REG_5 - ntc_r_1000)/(REG_5-REG_10);
    } else if(ntc_r_1000 >= REG_15) {
        temperature = 10 + 5*(REG_10 - ntc_r_1000)/(REG_10-REG_15);
    } else if(ntc_r_1000 >= REG_20) {
        temperature = 15 + 5*(REG_15 - ntc_r_1000)/(REG_15-REG_20);
    } else if(ntc_r_1000 >= REG_25) {
        temperature = 20 + 5*(REG_20 - ntc_r_1000)/(REG_20-REG_25);
    } else if(ntc_r_1000 >= REG_30) {
        temperature = 25 + 5*(REG_25 - ntc_r_1000)/(REG_25-REG_30);
    } else if(ntc_r_1000 >= REG_35) {
        temperature = 30 + 5*(REG_30 - ntc_r_1000)/(REG_30-REG_35);
    } else if(ntc_r_1000 >= REG_40) {
        temperature = 35+ 5*(REG_35 - ntc_r_1000)/(REG_35-REG_40);
    } else if(ntc_r_1000 >= REG_45) {
        temperature = 40+ 5*(REG_40 - ntc_r_1000)/(REG_40-REG_45);
    } else if(ntc_r_1000 >= REG_50) {
        temperature = 45+ 5*(REG_45 - ntc_r_1000)/(REG_45-REG_50);
    } else if(ntc_r_1000 >= REG_55) {
        temperature = 50+ 5*(REG_50 - ntc_r_1000)/(REG_50-REG_55);
    } else if(ntc_r_1000 >= REG_60) {
        temperature = 55+ 5*(REG_55 - ntc_r_1000)/(REG_55-REG_60);
    } else if(ntc_r_1000 >= REG_65) {
        temperature = 60+ 5*(REG_60 - ntc_r_1000)/(REG_60-REG_65);
    } else if(ntc_r_1000 >= REG_70) {
        temperature = 65+ 5*(REG_65 - ntc_r_1000)/(REG_65-REG_70);
    } else if(ntc_r_1000 >= REG_75) {
        temperature = 70+ 5*(REG_70 - ntc_r_1000)/(REG_70-REG_75);
    } else if (ntc_r_1000 >= REG_80) {
        temperature = 75+ 5*(REG_75 - ntc_r_1000)/(REG_75-REG_80);
    } else if (ntc_r_1000 >= REG_85) {
        temperature = 80+ 5*(REG_80 - ntc_r_1000)/(REG_80-REG_85);
    } else {
        temperature = 90;
    }

    //USER_BATTERY_TRACE(1,"ntc_capture_measure.temperature/ntc_r_1000:%d/%d",temperature,ntc_r_1000);
    return temperature;
}

void ntc_capture_irqhandle(uint16_t irq_val, HAL_GPADC_MV_T volt)
{
    // APP_BATTERY_TRACE(3,"%s %d irq:0x%04x",__func__, volt, irq_val);
    if (volt == HAL_GPADC_BAD_VALUE) {
        return;
    }

    adc_sample_insert(&g_ntc_sample, volt);

    // ntc_capture_measure.temperature = ((int32_t)ntc_volt - NTC_CAPTURE_VOLTAGE_REF) / 
    //     NTC_CAPTURE_TEMPERATURE_STEP + NTC_CAPTURE_TEMPERATURE_REF;
    // pmu_ntc_capture_disable();
    // // APP_BATTERY_TRACE(3,"%s temperature:%d current_temp:%d",__func__, ntc_capture_measure.temperature, current_temp);
}

int ntc_capture_run(void)
{
    return 0;
    // pmu_ntc_capture_enable();
    hal_gpadc_open(HAL_GPADC_CHAN_2, HAL_GPADC_ATP_ONESHOT, ntc_capture_irqhandle);
    return 0;
}

int16_t ntc_battery_temperature()
{
    return NTC_TEMPERATURE_DEFAULT; // pending
    uint32_t avg_volt = 0;
    uint16_t ntc_r = 0;

    if (g_ntc_sample.count == 0) {
        return NTC_TEMPERATURE_DEFAULT;
    }

    avg_volt = (g_ntc_sample.count < SAMPLE_BUF_SIZE) ? (g_ntc_sample.sum_volt / g_ntc_sample.count) : \
                                                         (g_ntc_sample.sum_volt / SAMPLE_BUF_SIZE);

    ntc_r = (uint16_t)(1000 * avg_volt * 3.0 / (1675 - avg_volt)); //1740-->1824 //接log线时被上拉到2400
    return ntc_get_temperature(ntc_r);
}

/***********************************adapte to sdk*****************************************/
int16_t g_bat_ntc_temperature = NTC_TEMPERATURE_DEFAULT;
uint16_t g_ntc_adc_volt = 0;

uint16_t ntc_get_adc_volt()
{
    return g_ntc_adc_volt;
}

int16_t ntc_get_battery_temperature()
{
    return g_bat_ntc_temperature;
}

void ntc_sample_update(uint16_t value)
{
    float ntc_r, ntc_volt;
    int16_t temperature;

    if (value >= NTC_VDD) {
        return;
    }
    ntc_volt = value;
    g_ntc_adc_volt = value;
    ntc_r = ntc_volt * NTC_SERIES_RESISTANCE_R1 / (NTC_VDD - ntc_volt);
    temperature = ntc_search_temperature(ntc_r);
    TRACE(3,"%s ad:%d temperature:%d",__func__, value, temperature);

    if (temperature != g_bat_ntc_temperature) {
        g_bat_ntc_temperature = temperature;
        device_msg_send(POWER_EVENT_HEART, NULL, 0);
    }
}

