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
#include "power_protect.h"
#include "cmsis_os.h"
#include "system.h"

static const POWER_PROTECT_CFG_T g_power_protect_table[] = {
    [POWER_OVP] = {true, POWER_OVP_TRIGGER, POWER_OVP_TRIGGER_TIMEOUT, POWER_OVP_RECOVER, POWER_OVP_RECOVER_DURATION},
    [POWER_UVP] = {false, POWER_UVP_TRIGGER, POWER_UVP_TRIGGER_TIMEOUT, POWER_UVP_RECOVER, POWER_UVP_RECOVER_DURATION},
    [POWER_OTC] = {true, POWER_OTC_TRIGGER, POWER_OTC_TRIGGER_TIMEOUT, POWER_OTC_RECOVER, POWER_OTC_RECOVER_DURATION},
    [POWER_UTC] = {false, POWER_UTC_TRIGGER, POWER_UTC_TRIGGER_TIMEOUT, POWER_UTC_RECOVER, POWER_UTC_RECOVER_DURATION},
    [POWER_OTP] = {true, POWER_OTP_TRIGGER, POWER_OTP_TRIGGER_TIMEOUT, POWER_OTP_RECOVER, POWER_OTP_RECOVER_DURATION},
    [POWER_UTP] = {false, POWER_UTP_TRIGGER, POWER_UTP_TRIGGER_TIMEOUT, POWER_UTP_RECOVER, POWER_UTP_RECOVER_DURATION},
};

static POWER_PROTECT_DETECT_T g_power_protect_detect[POWER_PROTECT_MAX];

POWER_PROTECT_ACTIVE_T power_protect_detct(POWER_PROTECT_TYPE_T type, int32_t value)
{
    uint32_t curr_tick = system_time_ms_get();    // ms
    POWER_PROTECT_DETECT_T *curr_state = &g_power_protect_detect[type];

    switch (curr_state->status) {
        case POWER_PROTECT_NORMOL:
            if (((g_power_protect_table[type].dirction == true) && (value >= g_power_protect_table[type].trigger)) ||
                ((g_power_protect_table[type].dirction == false) && (value <= g_power_protect_table[type].trigger))) {
                if (g_power_protect_table[type].timeout == 0) {
                    curr_state->status = POWER_PROTECT_PROTECT;
                } else {
                    curr_state->status = POWER_PROTECT_TRIGGER;
                }
                curr_state->time = curr_tick;
            }
            break;
        case POWER_PROTECT_TRIGGER:
            if (g_power_protect_table[type].dirction == true) {
                if ((value >= g_power_protect_table[type].trigger) && (curr_tick - curr_state->time >= g_power_protect_table[type].timeout)) {
                    curr_state->status = POWER_PROTECT_PROTECT;
                    curr_state->time = curr_tick;
                } else if (value < g_power_protect_table[type].trigger) {
                    curr_state->status = POWER_PROTECT_NORMOL;
                    curr_state->time = curr_tick;
                }
            } else {
                if ((value <= g_power_protect_table[type].trigger) && (curr_tick - curr_state->time >= g_power_protect_table[type].timeout)) {
                    curr_state->status = POWER_PROTECT_PROTECT;
                    curr_state->time = curr_tick;
                } else if (value > g_power_protect_table[type].trigger) {
                    curr_state->status = POWER_PROTECT_NORMOL;
                    curr_state->time = curr_tick;
                }
            }
            break;
        case POWER_PROTECT_PROTECT:
            if (((g_power_protect_table[type].dirction == true) && (value <= g_power_protect_table[type].recover)) ||
                ((g_power_protect_table[type].dirction == false) && (value >= g_power_protect_table[type].recover))) {
                if (g_power_protect_table[type].duration == 0) {
                    curr_state->status = POWER_PROTECT_NORMOL;
                } else {
                    curr_state->status = POWER_PROTECT_RECOVER;
                }
                curr_state->time = curr_tick;
            }
            break;
        case POWER_PROTECT_RECOVER:
            if (g_power_protect_table[type].dirction == true) {
                if ((value <= g_power_protect_table[type].recover) && (curr_tick - curr_state->time >= g_power_protect_table[type].duration)) {
                    curr_state->status = POWER_PROTECT_NORMOL;
                    curr_state->time = curr_tick;
                } else if (value > g_power_protect_table[type].recover) {
                    curr_state->status = POWER_PROTECT_PROTECT;
                    curr_state->time = curr_tick;
                }
            } else {
                if ((value >= g_power_protect_table[type].recover) && (curr_tick - curr_state->time >= g_power_protect_table[type].duration)) {
                    curr_state->status = POWER_PROTECT_NORMOL;
                    curr_state->time = curr_tick;
                } else if (value > g_power_protect_table[type].recover) {
                    curr_state->status = POWER_PROTECT_PROTECT;
                    curr_state->time = curr_tick;
                }
            }
            break;

        default:
            break;
    }

    return (curr_state->status == POWER_PROTECT_PROTECT || curr_state->status == POWER_PROTECT_RECOVER) ? \
        POWER_PROTECT_ACTIVE : POWER_PROTECT_INACTIVE;
}

void power_protect_charging_init(void)
{
    g_power_protect_detect[POWER_OVP].status = POWER_PROTECT_NORMOL;
    // g_power_protect_detect[POWER_OTC].status = POWER_PROTECT_NORMOL;
    // g_power_protect_detect[POWER_UTC].status = POWER_PROTECT_NORMOL;
}

void power_protect_discharge_init(void)
{
    g_power_protect_detect[POWER_UVP].status = POWER_PROTECT_NORMOL;
}

