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
#include <string.h>

#ifdef CYWEE_ALGO
#include "cwm_customio.h"
#include "cwm_common.h"
#include "cwm_port.h"
#include "cwm_test.h"
#include "cwm_config.h"
#include "cwm_lib.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#endif

#include "ux_main.h"
#include "system.h"
#include "ux_box.h"
#include "bt.h"
#include "ux_bt.h"
#include "ux_wear.h"
#include "user_debug.h"
#include "gpio_config.h"
#include "tws_msg_sync.h"
#include "ux_sdk_adapt.h"
#include "system_chip.h"
#include "audio_anc.h"
#include "ux_spp.h"
#include "device_adapter.h"
#include "audio_anc.h"
#include "ux_tone.h"
#include "user_audio.h"
#include "app_at.h"
#include "adapter_audio.h"
#ifdef GFPS_ENABLED
#include "gfps.h"
#endif
#include "app_user.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#include "power_mass_data.h"
#endif
#include "bts_tws_if.h"

#define UX_DEBUG_OPEN
#ifdef UX_DEBUG_OPEN
#define UX_TRACE(n, s, ...)      USER_TRACE(n, "[UX]" s, ##__VA_ARGS__)
#else
#define UX_TRACE(...)
#endif

#ifdef CYWEE_ALGO
static void cywee_algo_timer_handle(void const *param);
osTimerDef(CYWEE_ALGO_TIMER_ID, cywee_algo_timer_handle);
static osTimerId cywee_algo_timer = NULL;
#define CYWEE_ALGO_TIMER_DELAY  20 //20ms
#endif

#define UX_BATTERY_LEVEL_BT_LIMIT(x, min, max)    ((x < min) ? min : (x > max ? max : x))

extern void cwm_algo_init(void);
extern void cwm_algo_runing(void);
extern void cwm_algo_open(uint32_t id);
extern void cwm_algo_close(uint32_t id);
extern void cwm_send_wear_state(uint32_t state);
extern void cwm_dml_disable(uint32_t id);

EAR_STATUS_T ear_status;

uint8_t ux_get_power_off_reason_local(void)
{
    return ear_status.local.power_off_reason;
}

uint8_t ux_get_power_off_reason_peer(void)
{
    return ear_status.peer.power_off_reason;
}

void ux_set_power_off_reason_peer(uint8_t reason)
{
    ear_status.peer.power_off_reason = reason;
}

uint8_t ux_get_reset_reason(void)
{
    return ear_status.reset_reason;
}

void ux_set_ear_inbox_local_state(uint8_t state)
{
    ear_status.local.in_box = state;
}

uint8_t ux_get_ear_inbox_local_state(void)
{
    return ear_status.local.in_box;
}

void ux_set_ear_inbox_peer_state(uint8_t state)
{
    ear_status.peer.in_box = state;
}

uint8_t ux_get_ear_inbox_peer_state(void)
{
    return ear_status.peer.in_box;
}

uint8_t ux_get_ear_side(void)
{
    return ear_status.side;
}

void ux_set_ear_side(uint8_t side)
{
    ear_status.side = side;
}

void ux_set_ear_wear_local_state(uint8_t state)
{
    ear_status.local.wear_on = state;
}

uint8_t ux_get_ear_wear_local_state(void)
{
    return ear_status.local.wear_on;
}

void ux_set_ear_wear_peer_state(uint8_t state)
{
    ear_status.peer.wear_on = state;
}

uint8_t ux_get_ear_wear_peer_state(void)
{
    return ear_status.peer.wear_on;
}

uint8_t nt_bat_level_display_rule(uint8_t level)
{
    uint8_t charge_flag = 0;
    if (level == 0xFF) {
        return level;
    }
    if (level & 0x80) {
        charge_flag = 1;
        level &= (~0x80);
    }
    if (level <= 1) {
		level = 1;
	} else {
		level -= 1;
		level = level / 5 * 5;
		level += 5;
	}

	if (level > 100) {
		level = 100;
	}

    if (charge_flag) {
        level |= 0x80;
    }
	return level;
}

uint8_t ux_get_battery_level_bt(void)
{
    uint8_t bt_level = 0;
    bt_level = ear_status.both_level / 10;
    // bt_level = (bt_level > 9) ? 9 : bt_level;
    bt_level =  UX_BATTERY_LEVEL_BT_LIMIT(bt_level, 1, 10);
    UX_TRACE(0, "ux_get_battery_level_bt %d", bt_level);
    return bt_level;
}

void ux_set_battery_level_local(uint8_t level)
{
    uint8_t nt_display_level = 0;
    nt_display_level = nt_bat_level_display_rule(level);
    if (ear_status.local.battery_level != nt_display_level) {
        UX_TRACE(0, "ux_set_battery_level_local %d", nt_display_level);
        ear_status.local.battery_level = nt_display_level;
#ifndef USER_STEREO_CFG
        ux_battery_tws_send_handle();
#endif
        system_event_send(UX_POWER_BAT_LEVEL_UPDATE);
    }
}

uint8_t ux_get_battery_level_local(void)
{
    return ear_status.local.battery_level;
}

#ifndef USER_STEREO_CFG
void ux_set_battery_level_peer(uint8_t level)
{
    if (ear_status.peer.battery_level != level) {
        UX_TRACE(0, "ux_set_battery_level_peer %d", level);
        ear_status.peer.battery_level = level;
        system_event_send(UX_POWER_BAT_LEVEL_UPDATE);
    }
}

uint8_t ux_get_battery_level_peer(void)
{
    return ear_status.peer.battery_level;
}

uint8_t ux_get_battery_level_box(void)
{
    return ear_status.box_level;
}

void ux_set_battery_level_box_local(uint8_t level)
{
    uint8_t nt_display_level = 0;
    nt_display_level = nt_bat_level_display_rule(level);
    if (ear_status.local.box_level != nt_display_level) {
        UX_TRACE(0, "ux_set_battery_level_box_local %d", nt_display_level);
        ear_status.local.box_level = nt_display_level;
        ux_battery_tws_send_handle();
        system_event_send(UX_POWER_BAT_LEVEL_UPDATE);
    }
}

uint8_t ux_get_battery_level_box_local(void)
{
    return ear_status.local.box_level;
}

void ux_set_battery_level_box_peer(uint8_t level)
{
    if (ear_status.peer.box_level != level) {
        UX_TRACE(0, "ux_set_battery_level_box_peer %d", level);
        ear_status.peer.box_level = level;
        system_event_send(UX_POWER_BAT_LEVEL_UPDATE);
    }
}

#ifdef BOX_V3_BASEUS
uint8_t ux_get_charge_status_box(void)
{
    return ear_status.box_charge_status;
}

void ux_set_charge_status_box_local(uint8_t status)
{
    UX_TRACE(0, "ux_set_charge_status_box_local %d", status>>7);
    ear_status.local.box_charge_status= status;
    ux_battery_tws_send_handle();
    system_event_send(UX_POWER_BOX_CHARGE_STATUS_UPDATE);
}

uint8_t ux_get_charge_status_box_local(void)
{
    return ear_status.local.box_charge_status;
}

void ux_set_charge_status_box_peer(uint8_t status)
{
    if (ear_status.peer.box_charge_status!= status) {
        UX_TRACE(0, "ux_set_charge_status_box_peer %d", status>>7);
        ear_status.peer.box_charge_status = status;
        system_event_send(UX_POWER_BOX_CHARGE_STATUS_UPDATE);
    }
}

void ux_charge_status_box_update(void)
{
#define BOX_CHARGE_STATUS_CHANGED (1)
    static uint8_t local_box_charge_status = 0xFF;
    static uint8_t peer_box_charge_status  = 0xFF;
    uint8_t charge_status_changed = 0;
    
#ifndef USER_STEREO_CFG
    if (local_box_charge_status != ear_status.local.box_charge_status || peer_box_charge_status != ear_status.peer.box_charge_status) {
        charge_status_changed |= BOX_CHARGE_STATUS_CHANGED;
    }
#endif
    if (charge_status_changed == 0) {
        return;
    }

    if (ear_status.local.box_charge_status != 0xFF && ear_status.peer.box_level == 0xFF) {
        ear_status.box_charge_status = ear_status.local.box_charge_status;
    } else if (ear_status.local.box_charge_status == 0xFF && ear_status.peer.box_charge_status != 0xFF) {
        ear_status.box_charge_status = ear_status.peer.box_charge_status;
    } else if (ear_status.local.box_charge_status == 0xFF && ear_status.peer.box_charge_status == 0xFF) {
        ear_status.box_charge_status = 0xFF;
    } else {
        if (local_box_charge_status != ear_status.local.box_charge_status) {
            ear_status.box_charge_status = ear_status.local.box_charge_status;
        } else if (peer_box_charge_status != ear_status.peer.box_charge_status) {
            ear_status.box_charge_status = ear_status.peer.box_charge_status;
        }
    }

    if (ear_status.box_charge_status != 0xFF) {
        app_user_nv_set_box_charge_status(ear_status.box_charge_status);
    }

    local_box_charge_status = ear_status.local.box_charge_status;
    peer_box_charge_status  = ear_status.peer.box_charge_status;

    UX_TRACE(0, "ux_box_charge_status_update %d",(ear_status.box_charge_status)>>7);
}

#endif
#endif

void ux_set_battery_level_both(uint8_t local, uint8_t peer)
{
    uint8_t level;

    if (local > peer || peer == 0xFF) {
        level = local;
    } else {
        level = peer;
    }

    if (level > 100) {
        level = 100;
    }
    ear_status.both_level = level;
}

uint8_t ux_get_battery_level_both(void)
{
    if (ear_status.both_level > 100) {
        ear_status.both_level = 100;
    }
    return ear_status.both_level;
}

uint8_t ux_get_battery_low_local(void)
{
    return ear_status.local_battery_low;
}

void ux_ear_status_init(void)
{
    ear_status.local.battery_level = 0xFF;
    ear_status.local.box_level = 0xFF;
    #ifdef BOX_V3_BASEUS
    ear_status.local.box_charge_status = 0XFF;
    ear_status.peer.box_charge_status = 0XFF;
    ear_status.box_charge_status = 0xFF;
    #endif
    ear_status.local.in_box = 0;
    ear_status.local.wear_on = 0;
    ear_status.local.power_off_reason = 0;
    ear_status.peer.battery_level = 0xFF;
    ear_status.peer.box_level = 0xFF;
    ear_status.peer.in_box = 0;
    ear_status.peer.wear_on = 0;
    ear_status.peer.power_off_reason = 0;
    ear_status.both_level = 0xFF;
    ear_status.box_level = 0xFF;
    ear_status.local_battery_low = 0;
    ear_status.reset_reason = 0;
}

void ux_side_config(void)
{
    if (get_side_with_gpio()) {
        UX_TRACE(0, "ux_side_config right");
        ux_set_ear_side(UX_EAR_SIDE_RIGHT);
        //需要测试是否加入修改
        bts_tws_if_set_local_side(2);
    } else {
        UX_TRACE(0, "ux_side_config left");
        ux_set_ear_side(UX_EAR_SIDE_LEFT);
        //需要测试是否加入修改
        bts_tws_if_set_local_side(1);
    }
}

void ux_battery_level_update(void)
{
#define EAR_BAT_LEVEL_CHANGED (1 << 0)
#define BOX_BAT_LEVEL_CHANGED (1 << 1)
#define LOWW_BATTERY_REMIND_LEVEL 10
    static uint8_t local_level = 0xFF;
    static uint8_t peer_level = 0xFF;
    static uint8_t local_box_level = 0xFF;
    static uint8_t peer_box_level = 0xFF;
    uint8_t bat_level_changed = 0;
    
    if (bt_is_in_factory_mode()) {
        UX_TRACE(0, "ux_battery_level_update bt_is_in_factory_mode return");
        return;
    }


    if (local_level != ux_get_battery_level_local()) {
        bat_level_changed |= EAR_BAT_LEVEL_CHANGED;
    }
#ifndef USER_STEREO_CFG
    if (peer_level != ux_get_battery_level_peer()) {
        bat_level_changed |= EAR_BAT_LEVEL_CHANGED;
    }
#endif

#ifndef USER_STEREO_CFG
    if (local_box_level != ear_status.local.box_level || peer_box_level != ear_status.peer.box_level) {
        bat_level_changed |= BOX_BAT_LEVEL_CHANGED;
    }
#endif
    if (bat_level_changed == 0) {
        return;
    }

    if (ear_status.local.box_level != 0xFF && ear_status.peer.box_level == 0xFF) {
        ear_status.box_level = ear_status.local.box_level;
    } else if (ear_status.local.box_level == 0xFF && ear_status.peer.box_level != 0xFF) {
        ear_status.box_level = ear_status.peer.box_level;
    } else if (ear_status.local.box_level == 0xFF && ear_status.peer.box_level == 0xFF) {
        ear_status.box_level = 0xFF;
    } else {
        if (local_box_level != ear_status.local.box_level) {
            ear_status.box_level = ear_status.local.box_level;
        } else if (peer_box_level != ear_status.peer.box_level) {
            ear_status.box_level = ear_status.peer.box_level;
        }
    }

    if (ear_status.box_level != 0xFF) {
        app_user_nv_set_box_level(ear_status.box_level);
    }

    local_box_level = ear_status.local.box_level;
    peer_box_level = ear_status.peer.box_level;
    local_level = ux_get_battery_level_local();
#ifndef USER_STEREO_CFG
    peer_level = ux_get_battery_level_peer();
#endif
    UX_TRACE(0, "ux_battery_level_update %d, %d, %d", local_level, peer_level, ear_status.box_level);
    if (peer_level >= (local_level + 5) && (local_level != 0xFF && peer_level != 0xFF) ) {
        ux_tws_role_switch_check_handle();
    }
    ux_set_battery_level_both(local_level, peer_level);

    if ((bat_level_changed | EAR_BAT_LEVEL_CHANGED) || (bat_level_changed | BOX_BAT_LEVEL_CHANGED)) {
#ifdef GFPS_ENABLED
        gfps_notify_battery_levels();
#endif
    }
    if (bat_level_changed | EAR_BAT_LEVEL_CHANGED) {
        bt_update_battery_level(ux_get_battery_level_bt());
        if (ux_get_battery_level_local() <= LOWW_BATTERY_REMIND_LEVEL && ear_status.local_battery_low == 0) {
            ear_status.local_battery_low = 1;
            user_timer_ctrl_start(1000, (uint32_t)ux_tone_lowbat_play, 0, 0, 0);
        } else if (ux_get_battery_level_local() > LOWW_BATTERY_REMIND_LEVEL && ear_status.local_battery_low == 1) {
            ear_status.local_battery_low = 0;
        }
    }
}

#ifndef UX_DELAY_CHIP_POWER_OFF_MS
#define UX_DELAY_CHIP_POWER_OFF_MS   (3000)
#endif

static void ux_delay_chip_power_off(void)
{
    user_timer_ctrl_stop((uint32_t)chip_power_off);
    user_timer_ctrl_start(UX_DELAY_CHIP_POWER_OFF_MS, (uint32_t)chip_power_off, 0, 0, 0);
}

void ux_power_process(uint32_t event)
{
    switch (event) {
        case UX_POWER_BAT_LEVEL_UPDATE:
            ux_battery_level_update();
            break;
        case UX_POWER_BAT_LEVEL_LOW:
#ifdef PRODUCT_PM136
            ux_tone_lowbat_play();
#else
            ux_tone_lowbat_process();
#endif
            break;
#ifdef BOX_V3_BASEUS
        case UX_POWER_BOX_CHARGE_STATUS_UPDATE:
            ux_charge_status_box_update();
            break;
#endif
        case UX_VBUS_PLUG_IN:

            break;
        case UX_VBUS_PLUG_OUT:

            break;
        case UX_POWER_OFF:
            ux_bt_disable_opt();
            if ((0 != (ux_get_power_off_reason_local() & (1 << LOW_BATTERY_POWER_OFF))) \
             || ((0 != (ux_get_power_off_reason_local() & (1 << BOX_CMD_POWER_OFF))) && bt_get_tws_role() != TWS_SLAVE_ROLE && ux_get_ear_inbox_local_state() == true && ux_get_ear_inbox_peer_state() == false && bt_get_ibrt_tws_link_connected() == true)) {
                ux_delay_chip_power_off();
            } else {
                chip_power_off();
            }
            break;
        case UX_POWER_RESET:
            ux_bt_disable_opt();
            chip_reset(0);
            break;
        case UX_POWER_TWS_RESET:
            ux_bt_disable_opt();
            chip_reset(1);
            break;
        case UX_POWER_SHIP_MODE:
            ux_bt_disable_opt();
            device_msg_send(CHG_ENTER_SHIP_MODE, NULL, 0);
            break;
        case UX_POWER_DUT:
            app_dut_mode_enter();
            break;
        default:
            break;
    }
}

void ux_fac_process(uint32_t event)
{
    switch (event) {
        case UX_DUT_EVENT:
            app_dut_mode_enter();
            break;
        case UX_DLD_EVENT:
            app_single_dld_mode_enter();
            break;
        default:
            break;
    }
}

#ifdef CYWEE_ALGO
static void cywee_algo_timer_handle(void const *param)
{
    cwm_algo_runing();
}
#endif

#ifdef CYWEE_ALGO
void ux_cywee_process(uint32_t event)
{
    switch (event) {
        case UX_CYWEE_EVENT_INIT:
            cwm_algo_init();
            if (cywee_algo_timer == NULL) {
                cywee_algo_timer = osTimerCreate(osTimer(CYWEE_ALGO_TIMER_ID), osTimerPeriodic, NULL);
            }
            break;
        case UX_CYWEE_EVENT_DETECTED:
            cwm_send_wear_state(1);
            cwm_algo_open(E_ALGO_IDX_EARSIDE_SYNC);
            cwm_dml_disable(IDX_ACCEL);
            osTimerStop(cywee_algo_timer);
            osTimerStart(cywee_algo_timer, CYWEE_ALGO_TIMER_DELAY);
            break;
        case UX_CYWEE_EVENT_DETECTED_STOP:
            cwm_algo_close(E_ALGO_IDX_EARSIDE_SYNC);
            osTimerStop(cywee_algo_timer);
            break;
        default:
            break;
    }
}
#endif

void ux_cywee_init(void)
{
    TRACE(0, "ux_cywee_init");
    system_event_send(UX_CYWEE_EVENT_INIT);
}

void ux_cywee_algo_detect_start(void)
{
    TRACE(0, "ux_cywee_algo_detect_start");
    system_event_send(UX_CYWEE_EVENT_DETECTED);
}

void ux_cywee_algo_detect_stop(void)
{
    TRACE(0, "ux_cywee_algo_detect_stop");
    system_event_send(UX_CYWEE_EVENT_DETECTED_STOP);
}

void ux_msg_handle(uint32_t event)
{
    UX_TRACE(0, "ux_msg_handle event = %d", event);
    if (event >= UX_BT_BASIC_EVENT_START && event <= UX_BT_BASIC_EVENT_END) {
        ux_bt_process(event);
    } else if (event >= UX_SYSTEM_EVENT_START && event <= UX_SYSTEM_EVENT_END) {
        device_timer_msg_handle(event);
    } else if (event >= UX_SENSOR_EVENT_START && event <= UX_SENSOR_EVENT_END) {
        ux_wear_process(event);
    } else if (event >= UX_POWER_EVENT_START && event <= UX_POWER_EVENT_END) {
        ux_power_process(event);
    } else if (event >= UX_BT_EVENT_START && event <= UX_BT_EVENT_END) {
        ux_bt_role_switch_process(event);
    } else if (event >= UX_FAC_EVENT_START && event <= UX_FAC_EVENT_END) {
        ux_fac_process(event);
    } else if (event >= UX_CYWEE_EVENT_START && event <= UX_CYWEE_EVENT_END) {
#ifdef CYWEE_ALGO
        ux_cywee_process(event);
#endif
    }
}

void ux_inout_handle(bool type, uint8_t inout_state)
{
    if (type) {  //peer
        if (inout_state != ux_get_ear_inbox_peer_state()) {
            ux_set_ear_inbox_peer_state(inout_state);
            UX_TRACE(0, "ux_inout_handle peer %d", inout_state);
        } else {
            return;
        }
    } else {
        if (inout_state != ux_get_ear_inbox_local_state()) {
            ux_set_ear_inbox_local_state(inout_state);
#ifdef MASS_DATA_DOT_ENABLED
            power_mass_data_dot_inbox_bat(inout_state);
#endif
            UX_TRACE(0, "ux_inout_handle local %d", inout_state);
#ifdef ANC_ENABLE
            audio_anc_wear_box(false);
#endif
			if (inout_state == 0) {   
#ifdef MASS_DATA_DOT_ENABLED
                UX_EVENT_TYPE_T ear_state = ux_external_get_g_ear_event();
                if(ear_state == UX_CLOSE_BOX_EVENT)
                {
                    mass_data_dot_add_event_info(EVENT_ID_POWER_BOX,EVENT_INFO1_BOX,EVENT_INFO2_EAR_CLOSE_OUT,0);
                }
#endif
                device_msg_send(CAP_SET_BOX_STATE, &inout_state, 1);
			}
#ifndef USER_STEREO_CFG
            if (inout_state == 0) {
                ux_set_battery_level_box_local(0xFF);
            } else {
                if (ux_get_battery_level_box_local() == 0xFF && ux_get_power_off_reason_local() == 0 && ux_get_reset_reason () == 0) {
                    ux_set_battery_level_box_local(app_user_nv_get_box_level());
                }
#ifdef BOX_V3_BASEUS
                if (ux_get_charge_status_box_local() == 0xFF && ux_get_power_off_reason_local() == 0 && ux_get_reset_reason () == 0) {
                    ux_set_charge_status_box_local(app_user_nv_get_box_charge_status());
                }
#endif
            }
#endif
        } else {
            return;
        }
    }
#ifdef PRODUCT_PM136
    ux_tws_role_switch_check_handle();
#endif
    if (true == ux_get_ear_inbox_local_state() && true == ux_get_ear_inbox_peer_state()) {
        audio_control_a2dp_status(type);
    }
#ifdef PRODUCT_PM136
    if (ux_get_ear_inbox_local_state() == true && ux_get_ear_inbox_peer_state() == false \
        && bt_get_ibrt_tws_link_connected() == true && TWS_SLAVE_ROLE == bt_get_tws_role()) {
            audio_control_a2dp_status(type);
    }
#endif
}

void ux_tws_role_switch_check_handle(void)
{
    UX_TRACE(0, "ux_tws_role_switch_check_handle");
    system_event_send(UX_TWS_ROLE_SWITCH_CHECK_EVENT);
}

void ux_ear_state_change_handle(uint8_t type, UX_EAR_STATUS_TYPE_T ear_state)
{
    static UX_EAR_STATUS_TYPE_T pre_ear_state = EAR_INIT_STATE;
    UX_TRACE(0, "ux_ear_state_change_handle %d, %d", type, ear_state);
    if ((UX_EAR_STATUS_TYPE_T)ear_state != pre_ear_state) {
        if (ear_state == EAR_INIT_STATE) {
            ux_wear_handle(type , 0);
            ux_inout_handle(type , 0);
            return;
        }
        if (ear_state >= EAR_WEAR) {
            ux_wear_handle(type , 1);
        } else if (ear_state <= EAR_OUT_BOX) {
            ux_wear_handle(type , 0);
        }
        if (ear_state == EAR_IN_BOX) {
            ux_inout_handle(type , 1);
        } else if (ear_state >= EAR_OUT_BOX) {
            ux_inout_handle(type , 0);
        }
    }
}

//void ux_ear_state_tws_update_handle(UX_EVENT_TYPE_T ear_state)
void ux_ear_state_tws_update_handle(UX_EVENT_TYPE_T ux_ear_state)
{
    UX_EAR_STATUS_TYPE_T ear_state;
    static UX_EAR_STATUS_TYPE_T pre_ear_state = 0;
#ifndef USER_STEREO_CFG
    UX_TRACE(0, "ux_ear_state_tws_send_handle event = %d, %d, %d", ux_ear_state, pre_ear_state, bt_tws_is_connected());
#endif
    if (ux_ear_state > UX_WEAR_ON_EVENT || ux_ear_state < UX_CLOSE_BOX_EVENT) {
        return;
    } else if (ux_ear_state == UX_WEAR_ON_EVENT) {
        ear_state = EAR_WEAR;
    } else if (ux_ear_state == UX_WEAR_OFF_EVENT || ux_ear_state == UX_PUT_OUT_EVENT) {
        ear_state = EAR_OUT_BOX;
    } else if (ux_ear_state <= UX_PUT_IN_EVENT) {
        ear_state = EAR_IN_BOX;
    }

    ux_ear_state_change_handle(0, ear_state);
    if (ear_state != pre_ear_state) {
        pre_ear_state = ear_state;
#ifndef USER_STEREO_CFG
        ux_ear_state_tws_send_handle();
#endif
    }
}

void ux_power_off(POWER_OFF_REASON_T reason)
{
    ear_status.local.power_off_reason |= (1 << reason);
    system_event_send(UX_CLOSE_BOX_EVENT);
    system_event_send(UX_POWER_OFF);
#ifndef USER_STEREO_CFG
    ux_power_off_reason_send();
#endif
    UX_TRACE(0, "ux_power_off reason = %x", ear_status.local.power_off_reason);
}

void ux_sync_power_off(void)
{
    if (power_get_data(POWER_CHARGE_STATUS) == 2) {
        return;
    }
#ifndef USER_STEREO_CFG
    if (bt_get_ibrt_tws_link_connected()) {
        ux_bt_state_tws_send_handle(NULL, SYNC_POWER_OFF);
        osDelay(50);
    }
#endif
    UX_TRACE(0, "local ux_sync_power_off");
    ux_power_off(DISCONNECT_TIMEOUT_POWER_OFF);
}

void ux_power_reset(SYSTEM_RESET_REASON_T reason)
{
    ear_status.reset_reason |= (1 << reason);
    system_event_send(UX_CLOSE_BOX_EVENT);
    if (reason == TWS_PAIRING_RESET) {
        system_event_send(UX_POWER_TWS_RESET);
    } else {
        system_event_send(UX_POWER_RESET);
    }
    UX_TRACE(0, "ux_power_reset reason = %x", ear_status.reset_reason);
}

void ux_sync_power_reset(SYSTEM_RESET_REASON_T reason)
{
    ear_status.reset_reason |= (1 << reason);
#ifndef USER_STEREO_CFG
    if (bt_get_ibrt_tws_link_connected()) {
        ux_bt_state_tws_send_handle(NULL, SYNC_POWER_RESET);
        osDelay(50);
    }
#endif
    system_event_send(UX_POWER_RESET);
    UX_TRACE(0, "ux_power_reset reason = %x", ear_status.reset_reason);
}

static void ux_low_volume_process(uint8_t device_id)
{
    adapter_audio_set_a2dp_current_abs_volume(device_id,35);
}

void ux_set_low_volume(uint8_t init_abs_volume, uint8_t init_local_volume, uint8_t device_id)
{
    if(init_abs_volume <= 35)
    {
        TRACE(0,"------------abs vol to 35-----------");
        user_timer_ctrl_stop((uint32_t)ux_low_volume_process);
        user_timer_ctrl_start(2000, (uint32_t)ux_low_volume_process, device_id, 0, 0);
    }
    if(init_local_volume <=2)
    {
        TRACE(0,"------------local vol to 2-----------");
        user_timer_ctrl_stop((uint32_t)ux_low_volume_process);
        user_timer_ctrl_start(2000, (uint32_t)ux_low_volume_process, device_id, 0, 0);
    }
}

void ux_power_dut(void)
{
    system_event_send(UX_POWER_DUT);    
}

void ux_main_init()
{
    ux_ear_status_init();
    ux_side_config();
    system_init(ux_msg_handle);
#ifndef USER_STEREO_CFG
    user_tws_msg_sync_init();
#endif
    ux_box_init();
    ux_spp_init();
#ifdef ANC_ENABLE
    audio_anc_cfg_init();
#endif
#ifdef MASS_DATA_DOT_ENABLED
    mass_data_dot_init();
#endif
#ifdef PRODUCT_PM136
	ux_bt_proactively_reconnect_init();
#endif
}
