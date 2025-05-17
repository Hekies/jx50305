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
#include "cmsis_os.h"
#include "charge.h"
#include "power_process.h"
#include "power_public.h"
#include "power_state.h"
#include "device_adapter.h"
#include "ux_main.h"

static int power_init(void)
{
    charger_init();
    battery_algo_init();
    device_msg_send(POWER_EVENT_HEART, NULL, 0);
    return 0;
}

void power_cmd_sync_soc(void)
{
    device_msg_send(POWER_EVENT_SYNC_SOC, NULL, 0);
}

void power_cmd_tmode(POWER_CMD_TMODE_T mode)
{
    switch (mode) {
        case POWER_SOFT_REBOOT:
            ux_power_reset(AT_CMD_RESET);
            break;
        case POWER_SHUTDOWN:
            ux_power_off(AT_CMD_POWER_OFF);
            break;
        case POWER_ENTER_SHIPMODE:
            device_msg_send(CHG_ENTER_SHIP_MODE, NULL, 0);
            break;
        default:
            break;
    }
}

uint32_t power_msg_handle(uint8_t type, uint8_t *value, uint16_t len)
{
    //POWER_TRACE(0, "%s: type %d",__func__, type);
    switch (type) {
        case POWER_INIT:
            power_init();
            break;
        case POWER_EVENT_HEART:
            power_heart_handle();
            break;
        case POWER_EVENT_MEASURE:
            power_measure_process();
            break;
        case POWER_EVENT_SYNC_SOC:
            power_sync_soc();
            break;
        case POWER_EVENT_BAT_V:
            power_bat_adc_process(*(uint16_t *)value);
            break;
        case POWER_EVENT_NTC_V:
            power_ntc_process(*(uint16_t *)value);
            break;
        case CHG_VIN:
        case CHG_VOUT:
        case CHG_CHARGE_DONE:
            power_fsm_dispatch(power_get_fsm(), type);
            break;
        case CHG_GET_POWER_STATUS:
            power_status_process();
            break;
        case CHG_SEND_UART_DATA:
            charger_uart_data_send_process(value, len);
            break;
        case CHG_SEND_UART_DONE:
            charger_pass_through(1);
            break;
        case CHG_ENTER_SHIP_MODE:
            charger_enter_shipmode();
            break;
        default:
            break;
    }

    return 0;
}

