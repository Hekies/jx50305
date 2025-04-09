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
#ifndef __POWER_PROCESS_H__
#define __POWER_PROCESS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "plat_types.h"
#include "battery_algo.h"
#include "power_state.h"
#include "power_protect.h"

typedef struct {
    uint8_t enable;
    uint32_t soc;
} POWER_SIMULATE_T;

struct POWER_MEASURE_T {
    POWER_STATE_T state;
    CHARGE_STAGE_CTRL_T charge_ctl;
    bool need_charge;
    CHARGER_STATUS_T charger_status;
    BATTERY_MEASURE_DATA_T bat_data;
    POWER_PROTECT_T protect;
    uint8_t cmd_charge_disable;
    uint8_t cmd_charge_current;
    POWER_SIMULATE_T cmd_simulate;
};

extern struct POWER_MEASURE_T g_power_measure;

void power_measure_process(void);

void power_heart_handle(void);

void power_status_process(void);

void power_bat_adc_process(uint16_t value);

void power_ntc_process(uint16_t value);

void power_sync_soc(void);

#ifdef __cplusplus
}
#endif
#endif
