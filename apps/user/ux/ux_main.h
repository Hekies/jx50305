/***************************************************************************
 *
 * Copyright 2023-2024 
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __UX_MAIN_H__
#define __UX_MAIN_H__

#include <stdio.h>
#include "ux_main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UX_TRACE_DEBUG_OPEN

#ifdef UX_TRACE_DEBUG_OPEN
#define UX_TRACE_TRACE(n, s, ...)      TRACE(n, "[UX_TRACE]" s, ##__VA_ARGS__)
#else
#define UX_TRACE_TRACE(...)
#endif

void ux_main_init();

typedef enum {
    UX_INVALID_EVENT,
    UX_BT_BASIC_EVENT_START,
    UX_CLOSE_BOX_EVENT = UX_BT_BASIC_EVENT_START,  //1
    UX_OPEN_BOX_EVENT,
    UX_PUT_IN_EVENT,
    UX_PUT_OUT_EVENT,
    UX_WEAR_OFF_EVENT,
    UX_WEAR_ON_EVENT,
    UX_BT_PAIRING_EVENT,
    UX_TWS_PAIRING_EVENT,
    UX_BT_BASIC_EVENT_END,

    UX_SYSTEM_EVENT_START = 0x20,
    UX_SYSTEM_30MS_TIMER_START_EVENT = UX_SYSTEM_EVENT_START,
    UX_SYSTEM_30MS_TIMER_STOP_EVENT,
    UX_SYSTEM_EVENT_END,

    UX_SENSOR_EVENT_START = 0x30,
    UX_SENSOR_WEAR_ON_EVENT,
    UX_SENSOR_WEAR_OFF_EVENT,
    UX_GSENSOR_SIDE_DECTED_DONE_EVENT,
    UX_SENSOR_EVENT_END,

    UX_POWER_EVENT_START = 0x40,
    UX_POWER_BAT_LEVEL_UPDATE,
    UX_POWER_BAT_LEVEL_LOW,
#ifdef BOX_V3_BASEUS
    UX_POWER_BOX_CHARGE_STATUS_UPDATE,
#endif
    UX_VBUS_PLUG_IN,
    UX_VBUS_PLUG_OUT,
    UX_POWER_OFF,
    UX_POWER_RESET,
    UX_POWER_TWS_RESET,
    UX_POWER_SHIP_MODE,
    UX_POWER_DUT,
    UX_POWER_EVENT_END,

    UX_BT_EVENT_START = 0x50,
    UX_TWS_ROLE_SWITCH_CHECK_EVENT,
    UX_BT_EVENT_END,

    UX_FAC_EVENT_START = 0xE0,
    UX_DUT_EVENT,
    UX_DLD_EVENT,
    UX_FAC_EVENT_END,
    UX_CYWEE_EVENT_START = 0xF0,
    UX_CYWEE_EVENT_INIT,
    UX_CYWEE_EVENT_DETECTED,
    UX_CYWEE_EVENT_DETECTED_STOP,
    UX_CYWEE_EVENT_END,
} UX_EVENT_TYPE_T;

typedef enum {
    EAR_INIT_STATE,
    EAR_IN_BOX,
    EAR_OUT_BOX,
    EAR_WEAR,
} UX_EAR_STATUS_TYPE_T;

typedef enum {
    UX_EAR_SIDE_LEFT,
    UX_EAR_SIDE_RIGHT,
} UX_EAR_SIDE_TYPE_T;

typedef enum {
    DISCONNECT_TIMEOUT_POWER_OFF,
    LOW_BATTERY_POWER_OFF,
    PROTECT_POWER_OFF,
    BOX_CMD_POWER_OFF,
    AT_CMD_POWER_OFF,
    POWER_OFF_REASON_MAX,
} POWER_OFF_REASON_T;

typedef enum {
    NORMAL_RESET,
    TWS_PAIRING_RESET,
    APP_RESET,
    AT_CMD_RESET,
    RESET_REASON_MAX,
} SYSTEM_RESET_REASON_T;

typedef struct {
    uint8_t in_box;
    uint8_t wear_on;
    uint8_t battery_level;
    uint8_t box_level;
#ifdef BOX_V3_BASEUS
    uint8_t box_charge_status;
#endif
    uint8_t power_off_reason;
    uint8_t gs_side;
}BASIC_STATUS_T;

typedef struct {
    BASIC_STATUS_T local;
    BASIC_STATUS_T peer;
    uint8_t side;
    uint8_t box_level;
#ifdef BOX_V3_BASEUS
    uint8_t box_charge_status;
#endif
    uint8_t both_level;
    uint8_t local_battery_low;
    uint8_t reset_reason;
}EAR_STATUS_T;

void ux_set_ear_side(uint8_t side);
uint8_t ux_get_ear_side(void);
uint8_t ux_get_power_off_reason_local(void);
uint8_t ux_get_power_off_reason_peer(void);
void ux_set_power_off_reason_peer(uint8_t reason);
uint8_t ux_get_reset_reason(void);

void ux_set_ear_inbox_local_state(uint8_t state);
uint8_t ux_get_ear_inbox_local_state(void);
void ux_set_ear_inbox_peer_state(uint8_t state);
uint8_t ux_get_ear_inbox_peer_state(void);

void ux_set_ear_wear_local_state(uint8_t state);
uint8_t ux_get_ear_wear_local_state(void);
void ux_set_ear_wear_peer_state(uint8_t state);
uint8_t ux_get_ear_wear_peer_state(void);

void ux_set_battery_level_local(uint8_t level);
uint8_t ux_get_battery_level_local(void);

uint8_t ux_get_battery_level_both(void);

#ifndef USER_STEREO_CFG
void ux_set_battery_level_peer(uint8_t level);
uint8_t ux_get_battery_level_peer(void);

void ux_set_battery_level_box_peer(uint8_t level);
void ux_set_battery_level_box_local(uint8_t level);
uint8_t ux_get_battery_level_box_local(void);
uint8_t ux_get_battery_level_box(void);
#ifdef BOX_V3_BASEUS
void ux_set_charge_status_box_peer(uint8_t status);
void ux_set_charge_status_box_local(uint8_t status);
uint8_t ux_get_charge_status_box_local(void);
uint8_t ux_get_charge_status_box(void);
#endif
#endif
uint8_t ux_get_battery_level_bt(void);

uint8_t ux_get_battery_low_local(void);


void ux_ear_state_tws_update_handle(UX_EVENT_TYPE_T ear_state);
void ux_ear_state_change_handle(uint8_t type, UX_EAR_STATUS_TYPE_T ear_state);

void ux_tws_role_switch_check_handle(void);


void ux_power_off(POWER_OFF_REASON_T reason);
void ux_sync_power_off(void);
void ux_power_reset(SYSTEM_RESET_REASON_T reason);
void ux_sync_power_reset(SYSTEM_RESET_REASON_T reason);
void ux_power_dut(void);

void ux_set_low_volume(uint8_t init_abs_volume, uint8_t init_local_volume, uint8_t device_id);

void ux_cywee_init(void);
void ux_cywee_algo_detect_start(void);
void ux_cywee_algo_detect_stop(void);

#ifdef __cplusplus
}
#endif
#endif

