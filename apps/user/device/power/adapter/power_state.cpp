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
#include <string.h>
#include "system.h"
#include "power_state.h"
#include "power_process.h"
#include "power_public.h"
#include "device_adapter.h"
#include "ux_main.h"

static POWER_FSM_T g_power_fsm = {false, power_state_process_defualt, power_state_process_defualt};

POWER_FSM_T *power_get_fsm(void)
{
    return &g_power_fsm;
}

POWER_STATE_T power_get_fsm_state()
{
    if (g_power_fsm.curr_state_process == power_state_process_discharge) {
        return POWER_STATE_DISCHARGE;
    } else if (g_power_fsm.curr_state_process == power_state_process_charging) {
        return POWER_STATE_CHARGING;
    } else if (g_power_fsm.curr_state_process == power_state_process_connect) {
        return POWER_STATE_CONNECT;
    } else {
        return POWER_STATE_DEFUALT;
    }
}

void power_fsm_dispatch(POWER_FSM_T *fsm, uint32_t event)
{
    if (fsm->transfer) {
        fsm->last_state_process(fsm, POWER_EVENT_STATE_EXIT);
        fsm->curr_state_process(fsm, POWER_EVENT_STATE_ENTER);
        fsm->transfer = false;
        return;
    }
    fsm->curr_state_process(fsm, event);
}

static void power_fsm_transfer(POWER_FSM_T *fsm, POWER_STATE_PROCESS_T state_process)
{
    fsm->transfer = true;
    fsm->last_state_process = fsm->curr_state_process;
    fsm->curr_state_process = state_process;

    power_fsm_dispatch(fsm, POWER_EVENT_HEART);
}

void power_state_process_defualt(POWER_FSM_T *fsm, uint32_t event)
{
    POWER_TRACE(0, "%s event:%d", __func__, event);

    switch (event) {
        case CHG_VIN:
            power_fsm_transfer(fsm, power_state_process_charging);
            break;

        case CHG_VOUT:
            power_fsm_transfer(fsm, power_state_process_discharge);
            break;

        default:
            break;
    }
}

void power_discharge_heart()
{
    if (g_power_measure.bat_data.voltage == 0) {
        return;
    }
    g_power_measure.protect.uvp = power_protect_detct(POWER_UVP, g_power_measure.bat_data.voltage);
    if (g_power_measure.protect.uvp) {
        battery_update_soc(BATTERY_LOW, &(g_power_measure.bat_data));
        ux_power_off(LOW_BATTERY_POWER_OFF);
    }
}

void power_state_process_discharge(POWER_FSM_T *fsm, uint32_t event)
{
    POWER_TRACE(0, "%s event:%d", __func__, event);

    switch (event) {
        case POWER_EVENT_STATE_ENTER:
            g_power_measure.state = POWER_STATE_DISCHARGE;
            power_protect_discharge_init();
            break;

        case POWER_EVENT_STATE_EXIT:
            break;

        case POWER_EVENT_HEART:
            power_discharge_heart();
            break;

        case CHG_VIN:
            // POWER_TRACE(1,"normal-->charge input :%d", g_power_measure.charger_status.plug_inout);
            if (g_power_measure.need_charge) {
                power_fsm_transfer(fsm, power_state_process_charging);
            } else {
                power_fsm_transfer(fsm, power_state_process_connect);
            }
            break;

        default:
            break;
    }
}

static bool power_new_charge_cycle(POWER_FSM_T *fsm)
{
    static bool reboot_flag = true;

    if (reboot_flag || fsm->last_state_process != power_state_process_connect) {
        reboot_flag = false;
        return true;
    }
    return false;
}

#define POWER_RECHARGE_INTERVAL_TIME 60000    // 60s
static void power_charge_strategy(int16_t curr_temp, uint16_t curr_vol, CHARGE_PARAMS_T *charge_params)
{
    CHARGE_STAGE_T *charge_table;
    uint8_t num, temp_range, charge_stage;
    static uint32_t cv_start = 0;
    static uint32_t last_tick = 0;
    static uint32_t cv_cnt = 0;
    uint32_t curr_tick = system_time_ms_get();
    CHARGE_PARAMS_T charge_init = {CHARGE_PARAM_INIT_EN, CHARGE_PARAM_INIT_VOLT, CHARGE_PARAM_INIT_CUR, CHARGE_PARAM_INIT_TERM_CUR};

    if (curr_vol == 0) {
        *charge_params = charge_init;
        return;
    }

    if (curr_tick - last_tick > POWER_RECHARGE_INTERVAL_TIME) {
        cv_start = 0;
        cv_cnt = 0;
    }
    last_tick = curr_tick;

    charger_get_charge_strategy_table(&charge_table, &num);
    for (temp_range = 0; temp_range < num; temp_range++) {
        if (curr_temp <= charge_table[temp_range].up_temp) {
            break;
        }
    }

    if (g_power_measure.charge_ctl.temp_range != temp_range) {
        for (charge_stage = 0; charge_stage < CHARGE_STAGE_MAX - 1; charge_stage++) {
            if (curr_vol < charge_table[temp_range].stage[charge_stage].voltage) {
                break;
            }
        }
    } else {
        charge_stage = g_power_measure.charge_ctl.charge_stage;
        if (g_power_measure.charge_ctl.stage_need_change == true) {
            charge_stage += 1;
            g_power_measure.charge_ctl.stage_need_change = false;
        } else {
            if (curr_vol >= charge_table[temp_range].stage[charge_stage].voltage) {
                cv_cnt++;
                if (cv_start == 0) {
                    cv_start = curr_tick;
                } else {
                    if (charge_stage < (CHARGE_STAGE_MAX - 1) && (curr_tick - cv_start) >= CHARGE_CV_TIMEOUT  && cv_cnt >= 3) {
                        charge_stage += 1;
                    } else if (charge_stage == (CHARGE_STAGE_MAX - 1) && (curr_tick - cv_start) >= CHARGE_DONE_TIMEOUT) {
                        POWER_TRACE(0, "%s soft charge done", __func__);
                        return device_msg_send(CHG_CHARGE_DONE, NULL, 0);
                    }
                }
            } else {
                cv_cnt = 0;
            }
        }
    }

    for (; charge_stage < CHARGE_STAGE_MAX - 1; charge_stage++) {
        if (memcmp(&charge_table[temp_range].stage[charge_stage], &charge_table[temp_range].stage[charge_stage + 1], sizeof(CHARGE_PARAMS_T))) {
            break;
        }
    }
    if (g_power_measure.charge_ctl.temp_range != temp_range || g_power_measure.charge_ctl.charge_stage != charge_stage) {
        cv_start = 0;
        g_power_measure.charge_ctl.temp_range = temp_range;
        g_power_measure.charge_ctl.charge_stage = charge_stage;
    }

    *charge_params = charge_table[g_power_measure.charge_ctl.temp_range].stage[g_power_measure.charge_ctl.charge_stage];
    POWER_TRACE(0, "temp_range:%d, charge_stage:%d", g_power_measure.charge_ctl.temp_range, g_power_measure.charge_ctl.charge_stage);
}

static void power_charging_enter(POWER_FSM_T *fsm, CHARGE_PARAMS_T *last_charge_params, CHARGE_STATUS_CHANGE_T *charge_change)
{
    CHARGE_PARAMS_T charge_params = {false, 0, 0, 0};

    if (g_power_measure.cmd_charge_disable) {
        last_charge_params->enable = false;
        charger_set_charge_params(&charge_params);
        power_fsm_transfer(fsm, power_state_process_connect);
        return;
    }

    if (power_new_charge_cycle(fsm) == true) {
        g_power_measure.charge_ctl.temp_range = -1;
        g_power_measure.charge_ctl.charge_stage = -1;
    }

    power_charge_strategy(g_power_measure.bat_data.temperature, g_power_measure.bat_data.voltage, &charge_params);

    if (g_power_measure.cmd_charge_current) {
        charge_params.enable = true;
        charge_params.current = g_power_measure.cmd_charge_current == 1 ? 25 : 100;
    }

    charger_set_charge_params(&charge_params);
    *last_charge_params = charge_params;

    memset(charge_change, 0, sizeof(CHARGE_STATUS_CHANGE_T));
    charge_change->last_status = g_power_measure.charger_status.charge_status;
}

static void power_charging_heart(POWER_FSM_T *fsm, CHARGE_PARAMS_T *last_charge_params, CHARGE_STATUS_CHANGE_T *charge_change)
{
    CHARGE_PARAMS_T charge_params = {false, 0, 0, 0};
    uint32_t curr_tick = system_time_ms_get();

    g_power_measure.protect.ovp = power_protect_detct(POWER_OVP, g_power_measure.bat_data.voltage);
    // g_power_measure.protect.otc = power_protect_detct(POWER_OTC, g_power_measure.bat_data.temperature);
    // g_power_measure.protect.utc = power_protect_detct(POWER_UTC, g_power_measure.bat_data.temperature);

    if (g_power_measure.need_charge == false || g_power_measure.protect.all != 0 ||
        g_power_measure.cmd_charge_disable) {
        last_charge_params->enable = false;
        charger_set_charge_params(&charge_params);
        power_fsm_transfer(fsm, power_state_process_connect);
        return;
    }

    // check battery full
    if (g_power_measure.bat_data.voltage > BATTERY_FULL_VOLT_LOWER_LIMIT && last_charge_params->enable == true &&
        charge_change->last_status == CHARGE_CHARGING && g_power_measure.charger_status.charge_status == CHARGE_DISCHARGE) {
        charge_change->status_trans = true;
        charge_change->trans_time = curr_tick;
    } else if (charge_change->status_trans) {
        if (g_power_measure.charger_status.charge_status == CHARGE_CHARGING) {    // recharge
            charge_change->status_trans = false;
        } else if (curr_tick - charge_change->trans_time > CHARGE_STOPED_DURATION) {
            battery_update_soc(BATTERY_FULL, &(g_power_measure.bat_data));
            charge_change->status_trans = false;
        }
    }
    charge_change->last_status = g_power_measure.charger_status.charge_status;

    power_charge_strategy(g_power_measure.bat_data.temperature, g_power_measure.bat_data.voltage, &charge_params);

    if (g_power_measure.cmd_charge_current) {
        charge_params.enable = true;
        charge_params.current = g_power_measure.cmd_charge_current == 1 ? 25 : 100;
    }

    if (memcmp(&charge_params, last_charge_params, sizeof(CHARGE_PARAMS_T))) {
        charger_set_charge_params(&charge_params);
        *last_charge_params = charge_params;
    }
}

void power_state_process_charging(POWER_FSM_T *fsm, uint32_t event)
{
    static CHARGE_PARAMS_T last_charge_params = {false, 0, 0, 0};
    static CHARGE_STATUS_CHANGE_T charge_change = {0};

    POWER_TRACE(0, "%s event:%d", __func__, event);
    switch (event) {
        case POWER_EVENT_STATE_ENTER:
            power_charging_enter(fsm, &last_charge_params, &charge_change);
            g_power_measure.state = POWER_STATE_CHARGING;
            power_protect_charging_init();
            break;

        case POWER_EVENT_STATE_EXIT:
            break;

        case POWER_EVENT_HEART:
            power_charging_heart(fsm, &last_charge_params, &charge_change);
            break;

        case CHG_CHARGE_DONE:
            if (g_power_measure.charge_ctl.charge_stage < CHARGE_STAGE_MAX - 1) {
                g_power_measure.charge_ctl.stage_need_change = true;
            } else {
                g_power_measure.need_charge = false;

                if (charger_get_charge_full_voltage(g_power_measure.bat_data.temperature) >= CHARGE_FULL_VOLTAGE_MAX) {
                    battery_update_soc(BATTERY_FULL, &(g_power_measure.bat_data));
                }
            }
            power_fsm_transfer(fsm, power_state_process_connect);
            break;

        case CHG_VOUT:
            power_fsm_transfer(fsm, power_state_process_discharge);
            break;

        default:
            break;
    }
}

static void power_connect_heart(POWER_FSM_T *fsm)
{
    g_power_measure.protect.ovp = power_protect_detct(POWER_OVP, g_power_measure.bat_data.voltage);
    g_power_measure.protect.otc = power_protect_detct(POWER_OTC, g_power_measure.bat_data.temperature);
    g_power_measure.protect.utc = power_protect_detct(POWER_UTC, g_power_measure.bat_data.temperature);

    if (g_power_measure.need_charge && g_power_measure.protect.all == 0 &&
        !g_power_measure.cmd_charge_disable) {
        power_fsm_transfer(fsm, power_state_process_charging);
    }
}

// charger plugin, but charge disenable.
void power_state_process_connect(POWER_FSM_T *fsm, uint32_t event)
{
    POWER_TRACE(0, "%s event:%d", __func__, event);
    switch (event) {
        case POWER_EVENT_STATE_ENTER:
            g_power_measure.state = POWER_STATE_CONNECT;
            break;

        case POWER_EVENT_HEART:
            power_connect_heart(fsm);
            break;

        case CHG_VOUT:
            power_fsm_transfer(fsm, power_state_process_discharge);
            break;

        default:
            break;
    }
}

