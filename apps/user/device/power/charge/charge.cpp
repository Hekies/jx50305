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

#include <string.h>
#include "charge.h"
#include "driver_charger.h"
#include "gpio_config.h"
#include "system.h"
#include "uart.h"
#include "user_debug.h"
#include "device_adapter.h"
#include "ux_main.h"

#define CHARGER_DEBUG_OPEN

#ifdef CHARGER_DEBUG_OPEN
#define CHARGER_TRACE(n, s, ...)      USER_TRACE(n, "[CHGR]" s, ##__VA_ARGS__)
#else
#define CHARGER_TRACE(...)
#endif

static CHARGE_STAGE_T charge_strategy_table[] = {
#ifdef PRODUCT_LAVA
    {-32768, -1, {
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
    }},
    {0, 15, {
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
    }},
    {16, 45, {
        {true, 4185, 100, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 100, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 100, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 100, 2},
    }},
    {46, 55, {
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 25, 2},
    }},
    {56, 32767, {
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
    }}
#else
    {-32768, -1, {
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
    }},
    {0, 15, {
        {true, CHARGE_FULL_VOLTAGE_MAX, 27, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 27, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 27, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 27, 2},
    }},
    {16, 34, {
        {true, 4185, 110, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 2},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 2},
    }},
    {35, 45, {
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 6},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 6},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 6},
        {true, CHARGE_FULL_VOLTAGE_MAX, 60, 6},
    }},
    {46, 32767, {
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
        {false, 0, 0, 0},
    }}
#endif
};

void charger_get_charge_strategy_table(CHARGE_STAGE_T **charge_table, uint8_t *number)
{
    *charge_table = charge_strategy_table;
    *number = sizeof(charge_strategy_table) / sizeof(CHARGE_STAGE_T);
}

uint16_t charger_get_charge_full_voltage(int16_t temp)
{
    int8_t num = sizeof(charge_strategy_table) / sizeof(CHARGE_STAGE_T);;

    for (uint8_t i = 0; i < num; i++) {
        if (temp < charge_strategy_table[i].up_temp) {
            return charge_strategy_table[i].stage[CHARGE_STAGE_MAX - 1].voltage;
        }
    }
    return charge_strategy_table[num - 1].stage[CHARGE_STAGE_MAX - 1].voltage;
}

void charger_interrupt_handle(void);

uint32_t charger_init(void)
{
    CHARGER_TRACE(0, "charger_init");
    uint32_t ret;

    //gpio_charger_irq_int(charger_interrupt_handle); //no extern charger

    if (charger_opt.init == NULL) {
        return 0;
    }

    ret = charger_opt.init();
    if (ret == 0) {
        charger_interrupt_handle();
    }
    return ret;
}

uint32_t charger_get_charge_params(CHARGE_PARAMS_T *charge_params)
{
    if (charger_opt.get_charge_params == NULL) {
        return 0;
    }
    return charger_opt.get_charge_params(charge_params);
}

uint32_t charger_set_charge_params(CHARGE_PARAMS_T *charge_params)
{
    CHARGER_TRACE(0, "charge set params: enable:%d voltage:%d current:%d term_current:%d", charge_params->enable, charge_params->voltage,
        charge_params->current, charge_params->term_current);
    if (charger_opt.set_charge_params == NULL) {
        return 0;
    }
    return charger_opt.set_charge_params(charge_params);
}

uint32_t charger_get_status(CHARGER_STATUS_T *charger_status)
{
    if (charger_opt.get_state == NULL) {
        return 0;
    }
    return charger_opt.get_state(charger_status);
}

uint32_t charger_enter_shipmode(void)
{
    CHARGER_TRACE(0, "charger enter shipmode");
    if (charger_opt.enter_shipmode == NULL) {
        return 0;
    }
    return charger_opt.enter_shipmode();
}

uint32_t charger_pass_through(uint8_t state)
{
    CHARGER_TRACE(0, "charger_pass_through %d", state);
    if (charger_opt.pass_through == NULL) {
        return 0;
    }
    return charger_opt.pass_through(state);
}

#define CHARGER_INTERRUPT_INTERVAL 200
void charger_interrupt_handle(void)
{
    static uint32_t time = 0;
    uint32_t now_time = system_time_ms_get();
    CHARGER_TRACE(0, "charger_interrupt_handle %d %d", now_time, time);

    if (time == 0 || now_time - time > CHARGER_INTERRUPT_INTERVAL) {
        device_msg_send(CHG_GET_POWER_STATUS, NULL, 0);
        time = now_time;
    }
}

void charger_uart_send_msg_to_box(uint8_t *data, uint16_t len)
{
    charger_uart_data_send_process(data, len);
    //device_msg_send(CHG_SEND_UART_DATA, data, len);
}

void charger_uart_data_send_process(uint8_t *data, uint16_t len)
{
    charger_pass_through(0);
    send_msg_to_box(data, len);
}

