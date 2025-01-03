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
#ifndef __CHARGE_H__
#define __CHARGE_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CHARGE_FULL_VOLTAGE_MAX (4400)

#define CHARGE_STAGE_MAX (4)

#define CHARGE_CV_TIMEOUT (20000)    // 20s
#define CHARGE_DONE_TIMEOUT (3600000)    // 60min

#define CHARGE_PARAM_INIT_EN 1
#define CHARGE_PARAM_INIT_VOLT 4100
#define CHARGE_PARAM_INIT_CUR 30
#define CHARGE_PARAM_INIT_TERM_CUR 5

#define CHARGE_STOPED_DURATION 20000    // 20s

typedef struct {
    uint8_t enable;
    uint32_t voltage;
    uint32_t current;
    uint32_t term_current;
} CHARGE_PARAMS_T;

typedef struct {
    int16_t low_temp;
    int16_t up_temp;
    CHARGE_PARAMS_T stage[CHARGE_STAGE_MAX];
} CHARGE_STAGE_T;

typedef struct {
    int8_t temp_range;
    int8_t charge_stage;
    uint8_t stage_need_change;
} CHARGE_STAGE_CTRL_T;

typedef struct {
    uint8_t last_status;
    uint8_t status_trans;
    uint32_t trans_time;
} CHARGE_STATUS_CHANGE_T;

typedef enum {
    CHARGE_DISCHARGE = 0,
    CHARGE_PRECHARGE,
    CHARGE_CHARGING,
    CHARGE_CHARGEDONE,
} CHARGE_STATUS_T;

typedef enum {
    CHARGER_PLUGOUT = 0,
    CHARGER_PLUGIN,
} CHARGER_POWER_STATE_T;

typedef enum {
    CHARGER_POWER_FAIL = 0,
    CHARGER_POWER_GOOD,
} CHARGER_POWER_STATUS_T;

typedef union {
    uint8_t all;
    struct {
        uint8_t plug_inout : 1;    // 0:plug out; 1:plug in
        uint8_t power_status : 1;    // 0:power fail; 1:power good
        uint8_t charge_status : 2;    // 0:no charging; 1:pre charging; 2:charging 3:charge done
        uint8_t charge_err : 1;
        uint8_t reserve : 3;
    };
} CHARGER_STATUS_T;

typedef uint32_t (*_INIT_P)(void);
typedef uint32_t (*_PARAM_P)(CHARGE_PARAMS_T *);
typedef uint32_t (*_STATE_P)(CHARGER_STATUS_T *);
typedef uint32_t (*_FUNCTION_P)(void);
typedef uint32_t (*_FUNCTION_P1)(uint8_t);
typedef struct {
    _INIT_P init;
    _PARAM_P get_charge_params;
    _PARAM_P set_charge_params;
    _STATE_P get_state;
    _STATE_P set_state;
    _FUNCTION_P enter_shipmode;
    _FUNCTION_P feed_wtd;
    _FUNCTION_P1 pass_through;
} CHARGER_OPERATE_T;

uint32_t charger_init(void);

void charger_get_charge_strategy_table(CHARGE_STAGE_T **charge_table, uint8_t *number);

uint16_t charger_get_charge_full_voltage(int16_t temp);

uint32_t charger_get_status(CHARGER_STATUS_T *charger_status);

uint32_t charger_set_charge_params(CHARGE_PARAMS_T *charge_params);

uint32_t charger_get_charge_params(CHARGE_PARAMS_T *charge_params);

uint32_t charger_enter_shipmode(void);

void charger_interrupt_handle(void);

uint32_t charger_pass_through(uint8_t state);

void charger_uart_send_msg_to_box(uint8_t *data, uint16_t len);

void charger_uart_data_send_process(uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif
#endif