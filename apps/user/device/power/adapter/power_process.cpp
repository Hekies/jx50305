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

#include <stdlib.h>
#include "system.h"
#include "string.h"
#include "power_process.h"
#include "power_public.h"
#include "power_protect.h"
#include "device_adapter.h"
#include "battery_algo.h"
#include "adc.h"
#include "ntc.h"
#include "ux_main.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#include "power_mass_data.h"
#endif

#define IN_OUT_STATE_INIT 2
#define POWER_STATUS_INIT 2
#define POWER_DSOC_INIT   0

bool at_ctrl_box = false;
static void set_at_ctrl_box_status(bool enable);
static bool get_at_ctrl_box_status(void);

static void set_at_ctrl_box_status(bool enable)
{
    at_ctrl_box = enable;
}

static bool get_at_ctrl_box_status(void)
{
    return at_ctrl_box;
}
struct POWER_MEASURE_T g_power_measure = {
    .state = POWER_STATE_DEFUALT,
    .charge_ctl = {
        .temp_range = 0,
        .charge_stage = 0,
        .stage_need_change = false
    },
    .need_charge = true,
};

#ifdef MASS_DATA_DOT_ENABLED
#define POWER_MASS_DATA_TEMP_ABNORMAL_THRESHOLD 5 //°C
#define POWER_MASS_DATA_ABNORMAL_DURATION  13000  //ms
#define POWER_MASS_DATA_DISCHARGE_ABNORMAL_THRESHOLD 10 //10percent
static void power_mass_data_dot_abnormal(POWER_MEASURE_T *power_measure)
{
    static POWER_MEASURE_T last_power_measure = {.state = POWER_STATE_DEFUALT,};
    static uint32_t last_time = 0;
    uint32_t now_time = system_time_ms_get();
    if (last_power_measure.state == POWER_STATE_DEFUALT) {
        //first in
        memcpy(&last_power_measure, power_measure, sizeof(POWER_MEASURE_T));
        last_time = now_time;
        return;
    }

    if (last_power_measure.charger_status.charge_status == CHARGE_CHARGING && power_measure->charger_status.charge_status == CHARGE_CHARGING && last_power_measure.bat_data.soc > power_measure->bat_data.soc) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_ABNORMAL, EVENT_INFO2_POWER_ABNORMAL_SOC, ERROR_INFO3_REDUCED_CHARGING);
    }

    if (power_measure->charger_status.charge_status == CHARGE_DISCHARGE && last_power_measure.charger_status.charge_status == CHARGE_DISCHARGE) {
        if (last_power_measure.bat_data.soc < power_measure->bat_data.soc) {
            mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_ABNORMAL, EVENT_INFO2_POWER_ABNORMAL_SOC, ERROR_INFO3_INCREASED_DISCHARGE);
        } else if((last_power_measure.bat_data.soc - power_measure->bat_data.soc) >  POWER_MASS_DATA_DISCHARGE_ABNORMAL_THRESHOLD \
                && (now_time > last_time && (now_time - last_time) < POWER_MASS_DATA_ABNORMAL_DURATION)) {
            mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_ABNORMAL, EVENT_INFO2_POWER_ABNORMAL_SOC, ERROR_INFO3_BATTERY_CHANGE_10PERCENT_IN_10S);
        }

        if (power_measure->bat_data.soc == 0) {
            if(ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
                mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_BAT_LOW, EVENT_INFO3_L_BATTRY_RUNS_OUT);
            } else {
                mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_BAT_LOW, EVENT_INFO3_R_BATTRY_RUNS_OUT);
            }
        }
    }

    if (ABS(last_power_measure.bat_data.temperature - power_measure->bat_data.temperature) > POWER_MASS_DATA_TEMP_ABNORMAL_THRESHOLD \
        && (now_time > last_time && (now_time - last_time) < POWER_MASS_DATA_ABNORMAL_DURATION)) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_ABNORMAL, EVENT_INFO2_POWER_ABNORMAL_TEMPERATURE, (uint8_t)last_power_measure.bat_data.temperature);
    }

    memcpy(&last_power_measure, power_measure, sizeof(POWER_MEASURE_T));
    last_time = now_time;
}

static void power_mass_data_dot_protect(POWER_MEASURE_T *power_measure)
{
    static POWER_PROTECT_T last_protect_status = {0};
    
    if (power_measure->protect.otp && last_protect_status.otp != power_measure->protect.otp) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_PROTECT, EVENT_INFO2_POWER_PROTECT_OT, 0);
    }

    if (power_measure->protect.utp && last_protect_status.utp != power_measure->protect.utp) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_PROTECT, EVENT_INFO2_POWER_PROTECT_UT, 0);
    }

    if (power_measure->protect.uvp && last_protect_status.uvp != power_measure->protect.uvp) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_PROTECT, EVENT_INFO2_POWER_PROTECT_UV, 0);
        power_mass_data_dot_inbox_bat(ux_get_ear_inbox_local_state());
    }

    if (power_measure->protect.otc && last_protect_status.otc != power_measure->protect.otc) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_CHARGE, EVENT_INFO2_POWER_PROTECT_OT, 0);
    }

    if (power_measure->protect.utc && last_protect_status.utc != power_measure->protect.utc) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER_CHARGE, EVENT_INFO2_POWER_PROTECT_UT, 0);
    }

    memcpy(&last_protect_status, &power_measure->protect, sizeof(POWER_PROTECT_T));
}

void power_mass_data_dot_idle_timeout(void)
{
    if(ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_IDLE_TIMEOUT, EVENT_INFO3_L_STANDBY_TIMEOUT_POWER_OFF);
    } else {
        mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_IDLE_TIMEOUT, EVENT_INFO3_R_STANDBY_TIMEOUT_POWER_OFF);
    }
}

void power_mass_data_dot_inbox_bat(uint8_t inout_state)
{
    if(inout_state) {
        if(ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
            mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_INBOX_BAT, EVENT_INFO3_L_IN_BOX_BATTRY_INFO);
        } else {
            mass_data_dot_add_event_info(EVENT_ID_POWER, EVENT_INFO1_POWER, EVENT_INFO2_INBOX_BAT, EVENT_INFO3_R_IN_BOX_BATTRY_INFO);
        }
    }
}
#endif

int32_t power_get_data(POWER_DATA_T type)
{
    int32_t data = 0;
    switch (type) {
        case POWER_PLUG_INOUT:
            data = g_power_measure.charger_status.plug_inout;
            break;

        case POWER_CHARGE_STATUS:
            data = g_power_measure.charger_status.charge_status;
            break;

        case POWER_DSOC:
            data = g_power_measure.bat_data.dsoc;
            break;

        case POWER_BATTERY_VOLTAGE:
            data = g_power_measure.bat_data.voltage;
            break;

        case POWER_BATTERY_TEMPERATURE:
            data = g_power_measure.bat_data.temperature;
            break;
    }
    return data;
}

void power_flush_need_charge()
{
    uint16_t full_voltage;

    full_voltage = charger_get_charge_full_voltage(g_power_measure.bat_data.temperature);
    if (full_voltage >= CHARGE_FULL_VOLTAGE_MAX) {
        if (g_power_measure.bat_data.dsoc < 100) {
            g_power_measure.need_charge = true;
        }
    } else {
        if (g_power_measure.bat_data.voltage < full_voltage) {
            g_power_measure.need_charge = true;
        }
    }

    if (g_power_measure.charge_ctl.charge_stage < CHARGE_STAGE_MAX - 1) {
        g_power_measure.need_charge = true;
    }

    // soc limit
    // AT charge control
}

void power_measure_process()
{
    battery_adc_ntc_open();
}

void power_bat_adc_process(uint16_t value)
{
    adc_sample_update(value);
}

void power_ntc_process(uint16_t value)
{
    ntc_sample_update(value);
}

static void power_measure_update()
{
    POWER_STATE_T curr_state = power_get_fsm_state();
    static uint8_t last_dsoc = POWER_DSOC_INIT;

    charger_get_status(&g_power_measure.charger_status);
    battery_get_measure_data(&(g_power_measure.bat_data), (CHARGE_STATUS_T)g_power_measure.charger_status.charge_status);

    if (g_power_measure.cmd_simulate.enable) {
        g_power_measure.bat_data.dsoc = g_power_measure.cmd_simulate.soc;
    }

    if (last_dsoc != g_power_measure.bat_data.dsoc) {
        ux_set_battery_level_local(g_power_measure.bat_data.dsoc);
        last_dsoc = g_power_measure.bat_data.dsoc;
    }

    if (curr_state == POWER_STATE_DEFUALT) {
        if (g_power_measure.charger_status.power_status == CHARGER_POWER_GOOD) {
            device_msg_send(CHG_VIN, NULL, 0);
        } else {
            device_msg_send(CHG_VOUT, NULL, 0);
        }
    } else if (curr_state == POWER_STATE_DISCHARGE) {
        if (g_power_measure.charger_status.power_status == CHARGER_POWER_GOOD) {
            device_msg_send(CHG_VIN, NULL, 0);
        }
    } else {
        if (g_power_measure.charger_status.power_status == CHARGER_POWER_FAIL) {
            device_msg_send(CHG_VOUT, NULL, 0);
        }
    }

    if (g_power_measure.charger_status.charge_status == CHARGE_CHARGEDONE) {
        device_msg_send(CHG_CHARGE_DONE, NULL, 0);
    }
}

static void power_protect_monitor()
{
    g_power_measure.protect.otp = power_protect_detct(POWER_OTP, g_power_measure.bat_data.temperature);
    g_power_measure.protect.utp = power_protect_detct(POWER_UTP, g_power_measure.bat_data.temperature);

    if ((g_power_measure.protect.otp || g_power_measure.protect.utp) &&
        (g_power_measure.charger_status.power_status == CHARGER_POWER_FAIL)) {
        ux_power_off(PROTECT_POWER_OFF);
    }
}

static void power_periodic_print()
{
    POWER_TRACE(0, "fsm:%d, plug:%d vbus:%d, charge:%d, need_charge:%d", g_power_measure.state, g_power_measure.charger_status.plug_inout,
        g_power_measure.charger_status.power_status, g_power_measure.charger_status.charge_status, g_power_measure.need_charge);
    POWER_TRACE(0, "voltage:%d, temperature:%d, rsoc:%d, dsoc:%d, cycle:%d, protect:%d",
        g_power_measure.bat_data.voltage, g_power_measure.bat_data.temperature, g_power_measure.bat_data.soc,
        g_power_measure.bat_data.dsoc, g_power_measure.bat_data.cycle, g_power_measure.protect.all);
}

void power_heart_handle()
{
    power_measure_update();
    power_flush_need_charge();

    power_protect_monitor();
    power_fsm_dispatch(power_get_fsm(), POWER_EVENT_HEART);

#ifdef MASS_DATA_DOT_ENABLED
    power_mass_data_dot_abnormal(&g_power_measure);
    power_mass_data_dot_protect(&g_power_measure);
#endif
    power_periodic_print();
}

static void power_in_out_debunce_timer(void)
{
    static uint8_t cnt = 0;
    if (cnt < 1) {
        cnt++;
        return;
    } else {
        cnt = 0;
    }
    device_msg_send(CHG_GET_POWER_STATUS, NULL, 0);
}

#define PLUG_IN_DEBUNCE_CNT     2
#define PLUG_OUT_DEBUNCE_CNT     20
#define VBUS_IN_DEBUNCE_CNT     25
#define PLUG_IN_OUT_DEBUNCE_CNT_DEFAULT     30
#define PLUG_IN_OUT_DEBUNCE_PERIOD    30    // ms

#define PLUG_IN_OUT_DEBUNCE_TIME_DEFAULT    PLUG_IN_OUT_DEBUNCE_CNT * PLUG_IN_OUT_DEBUNCE_TIME
#define PLUG_IN_DEBUNCE_TIME    PLUG_IN_DEBUNCE_CNT * PLUG_IN_DEBUNCE_CNT

static bool power_in_out_handle(uint8_t plug, uint8_t vbus)
{
    static uint8_t temp_plug = IN_OUT_STATE_INIT;
    static uint8_t temp_vbus = POWER_STATUS_INIT;
    static int16_t debunce_count_plug = 0;
    static int16_t debunce_count_vbus = 0;
    static uint8_t last_plug = IN_OUT_STATE_INIT;
    static uint8_t last_vbus = POWER_STATUS_INIT;

    //POWER_TRACE(1, "%s %d, %d, %d, %d", __func__, debunce_count_plug, debunce_count_vbus, plug, vbus);
    if (plug != temp_plug) {
        temp_plug = plug;
        debunce_count_plug = 0;
    }
    if (vbus != temp_vbus) {
        temp_vbus = vbus;
        debunce_count_vbus = 0;
    }
    if (debunce_count_plug <= PLUG_IN_OUT_DEBUNCE_CNT_DEFAULT || debunce_count_vbus <= PLUG_IN_OUT_DEBUNCE_CNT_DEFAULT) {
        if (debunce_count_plug <= PLUG_IN_OUT_DEBUNCE_CNT_DEFAULT) {
            debunce_count_plug++;
        }
        if (debunce_count_vbus <= PLUG_IN_OUT_DEBUNCE_CNT_DEFAULT) {
            debunce_count_vbus++;
        }
        device_timer_start(DEVICE_TIMER_CHARGER, PLUG_IN_OUT_DEBUNCE_PERIOD, power_in_out_debunce_timer);
    } else {
        debunce_count_plug = 0;
        debunce_count_vbus = 0;
        device_timer_stop(DEVICE_TIMER_CHARGER);
        return true;
    }
    if (get_at_ctrl_box_status() == false) {
        if (plug == CHARGER_PLUGIN && debunce_count_plug == PLUG_IN_DEBUNCE_CNT) {
            if (last_plug != plug) {
                system_event_send(UX_PUT_IN_EVENT);
                last_plug = plug;
            }
        } else if (plug == CHARGER_PLUGOUT && debunce_count_plug == PLUG_OUT_DEBUNCE_CNT) {
            if (last_plug != plug) {
                system_event_send(UX_PUT_OUT_EVENT);
                last_plug = plug;
            }
        }

        if (debunce_count_vbus == VBUS_IN_DEBUNCE_CNT && last_vbus != vbus) {
            last_vbus = vbus;
            if (vbus == CHARGER_POWER_GOOD) {
#ifdef TEST_VERSION
                TRACE(0, "TEST_VERSION CHARGER_POWER_GOOD");
                ux_set_ear_plugin_local_state(1);
#else
                system_event_send(UX_CLOSE_BOX_EVENT);
#endif
            }else if (vbus == CHARGER_POWER_FAIL) {
                if(system_time_ms_get() < 6000){
                    system_event_send(UX_OPEN_BOX_EVENT);
                }
#ifdef TEST_VERSION
                TRACE(0, "TEST_VERSION CHARGER_POWER_FAIL");
                ux_set_ear_plugin_local_state(0);
#endif
            }
        }
    }
    return false;
}

void power_status_process(void)
{
    CHARGER_STATUS_T status;
    charger_get_status(&status);

    if (power_in_out_handle((uint8_t)status.plug_inout, (uint8_t)status.power_status)) {
        device_msg_send(POWER_EVENT_HEART, NULL, 0);
    }
}

void power_sync_soc(void)
{
    battery_sync_voltage_soc(&(g_power_measure.bat_data));
}

void power_cmd_charge_ctrl(uint8_t enable)
{
    g_power_measure.cmd_charge_disable = enable > 0 ? 0 : 1;
    device_msg_send(POWER_EVENT_HEART, NULL, 0);
}

void power_cmd_charge_current_ctrl(uint8_t current)
{
    g_power_measure.cmd_charge_current = current;
    device_msg_send(POWER_EVENT_HEART, NULL, 0);
}

uint8_t power_cmd_charge_current_get(void)
{
    return g_power_measure.cmd_charge_current;
}

uint8_t simulate_enable = 0;
static void power_cmd_set_enable_status(uint8_t enable);
void power_cmd_set_enable_status(uint8_t enable)
{
    simulate_enable = enable;
}

uint8_t power_cmd_get_enable_status()
{
    return simulate_enable;
}

uint8_t simulate_soc = 0;
static void power_cmd_set_soc_status(uint8_t soc);
void power_cmd_set_soc_status(uint8_t soc)
{
    simulate_soc = soc;
}

uint8_t power_cmd_get_soc_status()
{
    return simulate_soc;
}

void power_cmd_soc_ctrl(uint8_t enable, uint8_t soc)
{
    power_cmd_set_enable_status(enable);
    power_cmd_set_soc_status(soc);
    g_power_measure.cmd_simulate.enable = enable;
    g_power_measure.cmd_simulate.soc = soc;
    device_msg_send(POWER_EVENT_HEART, NULL, 0);
}

void at_box_status_ctrl(bool enable)
{
    set_at_ctrl_box_status(enable);
}