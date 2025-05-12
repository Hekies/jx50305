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
#include "battery_algo.h"
#include <string.h>
#include "system.h"
#include "hal_iomux.h"
#include "hal_gpadc.h"
#include "hal_gpio.h"
#include "cmsis_os.h"
#include "math.h"
#include "adc.h"
#include "ntc.h"
#include "charge.h"
#include "app_battery.h"
#include "flash_config.h"

#define BATTERY_ZCV_WITH_TEMPERATURE 1
#define BATTERY_ALGO_DEBUG 1
#ifdef BATTERY_ALGO_DEBUG
#define BATTERY_ALGO_TRACE(n, s, ...)            TRACE(n, "[BATTERY]" s, ##__VA_ARGS__)
#else
#define BATTERY_ALGO_TRACE(n, s, ...)            TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

#define BATTERY_AVAILABLE_SOC(soc)    (soc < BATTERY_MIN_SOC) ? BATTERY_MIN_SOC : \
                                          ((soc > BATTERY_FULL_SOC) ? BATTERY_FULL_SOC : soc)

#define BATTERY_AVAILABLE_DATA(data, data_min, data_max)    (data < data_min) ? data_min : \
                                          ((data > data_max) ? data_max : data)

#define FUELGAUGE_CURRNET_2C_MAX (110 + 10)    // mA
#define FUELGAUGE_CURRNET_05C_MAX (27 + 5)    // mA
#define FUELGAUGE_CURRNET_MIN (-20)    // mA

struct BATTERY_RUNNING_DATA {
    uint16_t voltage;
    // uint32_t soc;    // 0.001%
    uint32_t base_soc;    // 0.001%
    uint32_t last_time;
    int16_t temperature;
    int16_t cycle;
    int16_t avg_res;    // mΩ
    int16_t discharge_res[BATTERY_DISCHARGE_RESISTANCE_SIZE];    // mΩ
    int16_t volt_table[BATTERY_VOLT_TABLE_SIZE];
};

static struct BATTERY_RUNNING_DATA g_battery_running_data = {
    .temperature = -32768,
    .avg_res = 2400,
    .discharge_res = {2654, 2683, 2796, 2896, 2979, 3304, 3621, 2821, 2538, 2475, 2571, 2638, 2708, 2608, 2504, 2483, 2463, 2504, 2867, 3675, 9454},
    .volt_table = {-32768,
        4381, 4372, 4363, 4353, 4343, 4332, 4321, 4309, 4298, 4287, 4275, 4264, 4253, 4242, 4230, 4219, 4208, 4197, 4186, 4175,
        4164, 4153, 4143, 4132, 4121, 4110, 4100, 4089, 4078, 4070, 4063, 4051, 4036, 4017, 3999, 3983, 3970, 3960, 3952, 3946,
        3940, 3932, 3924, 3917, 3910, 3903, 3896, 3890, 3884, 3878, 3872, 3866, 3861, 3856, 3851, 3846, 3841, 3836, 3832, 3827,
        3823, 3819, 3814, 3810, 3805, 3800, 3795, 3790, 3784, 3780, 3775, 3770, 3764, 3760, 3755, 3751, 3747, 3743, 3738, 3732,
        3726, 3721, 3716, 3710, 3704, 3698, 3695, 3694, 3693, 3692, 3690, 3686, 3676, 3658, 3630, 3595, 3550, 3497, 3428, 3332,
        3100}
};
static const struct BATTERY_DATA *g_battery_data;

#ifdef BATTERY_ZCV_WITH_TEMPERATURE
static void battery_update_res_volt_table(int16_t temperature)
{
    uint8_t indexL, indexR;

    if (temperature == g_battery_running_data.volt_table[0]) {
        return;
    } else {
        g_battery_running_data.volt_table[0] = temperature;
    }

    if (temperature <= g_battery_data->ocv_table[0]) {
        indexL = 0;
        indexR = 0;
    } else if (temperature >= g_battery_data->ocv_table[BATTERY_RESISTANCE_TEMP_ENUM - 1]) {
        indexL = BATTERY_RESISTANCE_TEMP_ENUM - 1;
        indexR = BATTERY_RESISTANCE_TEMP_ENUM - 1;
    } else {
        for (indexL = 0, indexR = BATTERY_RESISTANCE_TEMP_ENUM - 1; indexL <= indexR - 1;) {
            if (temperature >= g_battery_data->ocv_table[indexL + 1]) {
                indexL++;
            } else if (temperature <= g_battery_data->ocv_table[indexR - 1]) {
                indexR--;
            } else {
                break;
            }
        }
    }

    for (uint8_t i = 1; i < BATTERY_VOLT_TABLE_SIZE; i++) {
        if (indexL == indexR) {
            g_battery_running_data.volt_table[i] = g_battery_data->ocv_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM];
        } else {
            g_battery_running_data.volt_table[i] = g_battery_data->ocv_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM] + \
                (g_battery_running_data.temperature - g_battery_data->ocv_table[indexL]) * \
                (g_battery_data->ocv_table[indexR + i * BATTERY_RESISTANCE_TEMP_ENUM] - g_battery_data->ocv_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM]) / \
                (g_battery_data->ocv_table[indexR] - g_battery_data->ocv_table[indexL]);
        }
    }

    for (uint8_t i = 1; i <= BATTERY_DISCHARGE_RESISTANCE_SIZE; i++) {
        if (indexL == indexR) {
            g_battery_running_data.discharge_res[i - 1] = g_battery_data->discharge_res_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM];
        } else {
            g_battery_running_data.discharge_res[i - 1] = g_battery_data->discharge_res_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM] + \
                (g_battery_running_data.temperature - g_battery_data->discharge_res_table[indexL]) * \
                (g_battery_data->discharge_res_table[indexR + i * BATTERY_RESISTANCE_TEMP_ENUM] - g_battery_data->discharge_res_table[indexL + i * BATTERY_RESISTANCE_TEMP_ENUM]) / \
                (g_battery_data->discharge_res_table[indexR] - g_battery_data->discharge_res_table[indexL]);
        }
    }
    BATTERY_ALGO_TRACE(0, "indexL: %d indexR: %d volt 0: %d volt 1: %d res 0: %d res 1: %d",
        indexL, indexR, g_battery_running_data.volt_table[1], g_battery_running_data.volt_table[2],
        g_battery_running_data.discharge_res[0], g_battery_running_data.discharge_res[1]);

    if (indexL == indexR) {
        g_battery_running_data.avg_res = g_battery_data->avg_res_table[indexL + BATTERY_RESISTANCE_TEMP_ENUM];
    } else {
        g_battery_running_data.avg_res = g_battery_data->avg_res_table[indexL + BATTERY_RESISTANCE_TEMP_ENUM] + \
            (g_battery_running_data.temperature - g_battery_data->avg_res_table[indexL]) * \
            (g_battery_data->avg_res_table[indexR + BATTERY_RESISTANCE_TEMP_ENUM] - g_battery_data->avg_res_table[indexL + BATTERY_RESISTANCE_TEMP_ENUM]) / \
            (g_battery_data->avg_res_table[indexR] - g_battery_data->avg_res_table[indexL]);
    }
}
#endif

static int16_t battery_get_discharge_res(int32_t soc)
{
    uint8_t i = 1;

    if ( soc >= 100) {
        return g_battery_running_data.discharge_res[0];
    }
    for (; i < BATTERY_DISCHARGE_RESISTANCE_SIZE; i++) {
        if (soc >= (100 - 5 * i)) {
            break;
        }
    }

    return g_battery_running_data.discharge_res[i] + \
        (soc - (100 - 5 * i)) * (g_battery_running_data.discharge_res[i - 1] - g_battery_running_data.discharge_res[i]) / 5;
}

static int16_t battery_get_volt_from_soc(uint32_t soc)
{
    int16_t volt;

    if (soc >= 100 * BATTERY_SOC_COEFF) {
        volt = g_battery_running_data.volt_table[1];
    } else {
        uint8_t index = (uint8_t)(BATTERY_VOLT_TABLE_SIZE - 1 - soc / BATTERY_SOC_COEFF);
        volt = g_battery_running_data.volt_table[index] + soc % BATTERY_SOC_COEFF * \
               (g_battery_running_data.volt_table[index - 1] - g_battery_running_data.volt_table[index]) / BATTERY_SOC_COEFF;
    }

    return volt;
}

static uint32_t battery_get_soc_from_volt(uint16_t voltage)
{
    uint32_t soc;
    uint32_t index;

    if (voltage >= g_battery_running_data.volt_table[1]) {
        soc = BATTERY_SOC_MAX;
    } else if (voltage <= g_battery_running_data.volt_table[BATTERY_VOLT_TABLE_SIZE - 1]) {
        soc = BATTERY_SOC_MIN;
    } else {
        for (index = 2; index < BATTERY_VOLT_TABLE_SIZE; index++) {
            if (voltage > g_battery_running_data.volt_table[index]) {
                break;
            }
        }
        soc = (BATTERY_VOLT_TABLE_SIZE - 1 - index) * BATTERY_SOC_COEFF;
        if (g_battery_running_data.volt_table[index - 1] != g_battery_running_data.volt_table[index]) {
            soc += (voltage - g_battery_running_data.volt_table[index]) * BATTERY_SOC_COEFF / \
                (g_battery_running_data.volt_table[index - 1] - g_battery_running_data.volt_table[index]);
        }
    }

    return BATTERY_AVAILABLE_DATA(soc, BATTERY_SOC_MIN, BATTERY_SOC_MAX);
}

static int16_t battery_calculate_current(CHARGE_STATUS_T chargeStatus)
{
    int16_t current, curr_max, resistance;
    int16_t base_volt = battery_get_volt_from_soc(g_battery_running_data.base_soc);

    if (chargeStatus == CHARGE_DISCHARGE) {
        resistance  = battery_get_discharge_res(g_battery_running_data.base_soc / BATTERY_SOC_COEFF);
    } else {
        resistance  = g_battery_running_data.avg_res;
    }
    BATTERY_ALGO_TRACE(0, "base_volt: %d resistance: %d", base_volt, resistance);

    // unit: mA
    current = (g_battery_running_data.voltage - base_volt) * BATTERY_RESISTANCE_COEFF / resistance;

    curr_max = g_battery_running_data.temperature <= 15 ? FUELGAUGE_CURRNET_05C_MAX : FUELGAUGE_CURRNET_2C_MAX;
    return BATTERY_AVAILABLE_DATA(current, FUELGAUGE_CURRNET_MIN, curr_max);
}

static int32_t battery_calculate_delta_soc(int32_t current, int32_t time)
{
    return (int32_t)(current * time * BATTERY_SOC_PERCENT * BATTERY_SOC_COEFF / \
        g_battery_data->capacity / BATTERY_HOUR_TO_S);
}
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
static bool charge_full_state = false;
void ux_set_charge_full_state(bool state)
{
    charge_full_state = state;
    BATTERY_ALGO_TRACE(0, "charge_full_state: %d ", charge_full_state);
}
bool ux_get_charge_full_state(void)
{
    return charge_full_state;
}
uint8_t ux_get_charge_full_soc(void)
{
    return g_battery_running_data.base_soc/BATTERY_SOC_COEFF;
}
#endif
static int32_t battery_CalculateSoc(CHARGE_STATUS_T chargeStatus)
{
    int32_t current = battery_calculate_current(chargeStatus);
    uint32_t curr_tick = system_time_ms_get();    // ms
    int32_t time, socStep, delta_soc;

    if ((current < 0 && chargeStatus != CHARGE_DISCHARGE) || (current > 0 && chargeStatus == CHARGE_DISCHARGE)) {
        BATTERY_ALGO_TRACE(0, "current: %d do not match charge status: %d ", current, chargeStatus);
        g_battery_running_data.last_time = curr_tick;
#ifdef PRODUCT_LAVA
        if (current <= 2 && g_battery_running_data.base_soc > 99000) {   //2mA截止电流、电量达到99%以上
            ux_set_charge_full_state(true); 
        } else {
            ux_set_charge_full_state(false);
        }
#endif
        return -1;
    }

    time = (curr_tick - g_battery_running_data.last_time) / 1000;    // unit: s
    delta_soc = battery_calculate_delta_soc(current, time);

    if (chargeStatus == CHARGE_DISCHARGE) {
        if (delta_soc <= -BATTERY_SOC_MAX_STEP) {
            socStep = -BATTERY_SOC_MAX_STEP;
        } else {
            socStep = delta_soc;
        }
    } else {
        if (delta_soc >= BATTERY_SOC_MAX_STEP) {
            socStep = BATTERY_SOC_MAX_STEP;
        } else {
            socStep = delta_soc;
        }
    }

    g_battery_running_data.base_soc += socStep;
    g_battery_running_data.base_soc = BATTERY_AVAILABLE_DATA(g_battery_running_data.base_soc, BATTERY_SOC_MIN, BATTERY_SOC_MAX);

    BATTERY_ALGO_TRACE(0, "last_time: %d curr_tick: %d current: %d delta_soc: %d soc: %d ", g_battery_running_data.last_time,
        curr_tick, current, delta_soc, g_battery_running_data.base_soc);
    g_battery_running_data.last_time = curr_tick;
    return g_battery_running_data.base_soc;
}

static void battery_CalculateCycle()
{
    static uint32_t last_soc = 0;
    uint32_t delta_soc = 0;

    if (last_soc == 0) {
        last_soc = g_battery_running_data.base_soc;
        return;
    }

    if (last_soc > g_battery_running_data.base_soc) {
        delta_soc += (last_soc - g_battery_running_data.base_soc) / BATTERY_SOC_COEFF;
        last_soc = g_battery_running_data.base_soc;

        if (delta_soc >= 100) {
            g_battery_running_data.cycle += 1;
            delta_soc -= 100;
        }
    }
}

// calculate display soc
static uint8_t battery_CalculateDisplaySoc(uint8_t soc, CHARGE_STATUS_T chargeStatus, bool sync)
{
    static float last_dsoc = -1.0f;
    float dsoc = soc / 0.95f;

    if (g_battery_running_data.voltage == 0) {
        return (dsoc > BATTERY_FULL_SOC) ? BATTERY_FULL_SOC : (uint8_t)dsoc;
    }

    if (last_dsoc < 0 || sync) {
        last_dsoc = dsoc;
    }

    dsoc = BATTERY_DSOC_FILTER_COEFF * dsoc + (1 - BATTERY_DSOC_FILTER_COEFF) * last_dsoc;

    if (chargeStatus == CHARGE_DISCHARGE) {
        if (dsoc > last_dsoc) {
            dsoc = last_dsoc;
        } else if (last_dsoc - dsoc > 1) {
            dsoc = last_dsoc - 1;
        }
    } else {
        if (dsoc < last_dsoc) {
            dsoc = last_dsoc;
        } else if (dsoc - last_dsoc > 1) {
            dsoc = last_dsoc + 1;
        }
    }

    if (dsoc > BATTERY_FULL_SOC) {
        dsoc = BATTERY_FULL_SOC;
    }

    last_dsoc = dsoc;
    return (uint8_t)dsoc;
}

static void battery_write_flash_data(uint8_t soc)
{
    static uint8_t last_soc = 0;

    if (last_soc == 0 || soc != last_soc) {
        last_soc = soc;
        write_falsh_battery_data(soc);
    }
}

static void battery_calculate(CHARGE_STATUS_T chargeStatus, bool sync)
{
    static bool first_in = true;

    g_battery_running_data.voltage = adc_get_battery_voltage();
    g_battery_running_data.temperature = ntc_get_battery_temperature();
    BATTERY_ALGO_TRACE(0, "volt: %d temp: %d ", g_battery_running_data.voltage, g_battery_running_data.temperature);

#ifdef BATTERY_ZCV_WITH_TEMPERATURE
    battery_update_res_volt_table(g_battery_running_data.temperature);
#endif
    if (first_in) {
        g_battery_running_data.last_time = system_time_ms_get();
        if (g_battery_running_data.voltage != 0) {
            uint32_t tmp = battery_get_soc_from_volt(g_battery_running_data.voltage);
            if (ABS(g_battery_running_data.base_soc - tmp) >= BATTERY_SELF_CALIB_LEVEL_LIMIT * BATTERY_SOC_COEFF  \
                && g_battery_running_data.base_soc > tmp) {
                g_battery_running_data.base_soc = tmp;
            }
            first_in = false;
            BATTERY_ALGO_TRACE(0, "soc init: %d", g_battery_running_data.base_soc);
        }
    } else if (sync) {
        g_battery_running_data.last_time = system_time_ms_get();
        g_battery_running_data.base_soc = battery_get_soc_from_volt(g_battery_running_data.voltage);
        BATTERY_ALGO_TRACE(0, "soc sync: %d", g_battery_running_data.base_soc);
    } else {
        battery_CalculateSoc(chargeStatus);
        battery_CalculateCycle();
    }
    battery_write_flash_data(g_battery_running_data.base_soc / BATTERY_SOC_COEFF);
}

void battery_get_measure_data(BATTERY_MEASURE_DATA_T *data, CHARGE_STATUS_T chargeStatus)
{
    battery_calculate(chargeStatus, false);

    data->temperature = g_battery_running_data.temperature;
    data->voltage = g_battery_running_data.voltage;
    data->soc = g_battery_running_data.base_soc / BATTERY_SOC_COEFF;
    data->dsoc = battery_CalculateDisplaySoc(data->soc, chargeStatus, false);
}

void battery_sync_voltage_soc(BATTERY_MEASURE_DATA_T *data)
{
    battery_calculate(CHARGE_DISCHARGE, true);

    data->temperature = g_battery_running_data.temperature;
    data->voltage = g_battery_running_data.voltage;
    data->soc = g_battery_running_data.base_soc / BATTERY_SOC_COEFF;
    data->dsoc = battery_CalculateDisplaySoc(data->soc, CHARGE_DISCHARGE, true);
}

void battery_update_soc(BATTERY_UPDATE_TYPE type, BATTERY_MEASURE_DATA_T *data)
{
    g_battery_running_data.base_soc = (type == BATTERY_LOW) ? BATTERY_SOC_MIN : BATTERY_SOC_MAX;
    battery_write_flash_data(g_battery_running_data.base_soc / BATTERY_SOC_COEFF);
    BATTERY_ALGO_TRACE(0, "update soc: %d", g_battery_running_data.base_soc);

    data->soc = g_battery_running_data.base_soc / BATTERY_SOC_COEFF;
    data->dsoc = battery_CalculateDisplaySoc(data->soc, CHARGE_CHARGEDONE, true);
}

void battery_algo_params_init()
{
    uint8_t flash_soc = 0;

    if (user_battery_flash_init(&flash_soc) == USERFLASH_RET_OK) {
        g_battery_running_data.base_soc = BATTERY_AVAILABLE_DATA(flash_soc * BATTERY_SOC_COEFF, BATTERY_SOC_MIN, BATTERY_SOC_MAX);
    }
    BATTERY_ALGO_TRACE(0, "flash soc: %d", g_battery_running_data.base_soc);
    g_battery_data = battery_get_data();
}

void battery_algo_init(void)
{
    battery_adc_ntc_init();
    battery_algo_params_init();
}

#if 0
uint8_t battery_get_level(uint16_t volt, int16_t temperature, CHARGE_STATUS_T status)
{
    static bool first_in = true;

    g_battery_running_data.voltage = volt;
    g_battery_running_data.temperature = temperature;
    BATTERY_ALGO_TRACE(0, "volt: %d temp: %d ", g_battery_running_data.voltage, g_battery_running_data.temperature);

    battery_update_res_volt_table(g_battery_running_data.temperature);
    if (first_in) {
        g_battery_running_data.last_time = system_time_ms_get();
        g_battery_running_data.base_soc = battery_get_soc_from_volt(g_battery_running_data.voltage);
        first_in = false;
        BATTERY_ALGO_TRACE(0, "soc init: %d", g_battery_running_data.base_soc);
    } else {
        battery_CalculateSoc(chargeStatus);
    }

    return battery_CalculateDisplaySoc(g_battery_running_data.soc, chargeStatus);
}
#endif
