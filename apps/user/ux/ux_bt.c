/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include <stdio.h>
#include <string.h>
#include "ux_bt.h"
#include "ux_main.h"
#include "bt.h"
#include "system.h"
#include "audio_policy.h"
#include "btapp.h"
#include "device_adapter.h"
#include "system_chip.h"
#include "app_bt.h"
#include "app_user.h"
#ifdef GFPS_ENABLED
#include "gfps.h"
#include "app_ble.h"
#endif
#include "system.h"
#include "ux_main.h"
#include "ux_sdk_adapt.h"
#include "user_audio.h"
#include "factory_section.h"
#include "bt_drv.h"
#include "bt_drv_internal.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "app_at_flash.h"
#include "ux_tone.h"
#include "tgt_hardware.h"
#include "apps.h"
#include "gpio_config.h"
#include "ux_app_protocol_manager.h"

#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#include "power_mass_data.h"
#endif
#ifdef PRODUCT_LAVA
#include "nvrecord_bt.h"
#endif
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
#include "system.h"
#include "nvrecord_bt.h"
#include "app_tws_ibrt_core_type.h"
#include "app_thread.h"
#endif
#include "bts_core_if.h"
#include "bts_bt_conn.h"
#include "bts_ibrt_if.h"
#include "bts_tws_if.h"
#include "bts_bt_if.h"
#include "app_ui_api.h"
#include "earbud_ux_api.h"
#include "tws_msg_sync.h"

static uint32_t g_ear_event = UX_INVALID_EVENT;
static tws_role_change_state role_change_state = TWS_ROLE_IDLE;

#ifdef PRODUCT_LAVA
uint32_t out_box_time = 0;
bool service_disconnect_flag = false;
uint32_t service_disconnect_time_count = 0;
#endif

#ifdef PRODUCT_PM136
static bool in_box = false;
#endif

void ux_bt_handle_tws_role_switch_state(const bt_bdaddr_t *addr, tws_role_change_state state, ibrt_role_e role)
{
    ux_bt_set_tws_role_switch_state(state);
}

void ux_bt_set_tws_role_switch_state(tws_role_change_state state)
{
    role_change_state = state;
}

tws_role_change_state ux_bt_get_tws_role_switch_state(void)
{
    return role_change_state;
}

void ux_bt_enter_bt_pair_event(void)
{
	UX_BT_TRACE(0,"ux_bt_enter_bt_pair_event--->allowed:[%d]",bt_enter_bt_pair_is_allowed());
    if (ux_external_get_g_ear_event() == UX_CLOSE_BOX_EVENT) {
        return;
    }
    g_ear_event = UX_OPEN_BOX_EVENT;
#if !defined(PRODUCT_PM136)
	if(!bt_enter_bt_pair_is_allowed()) {
		return;
	}
#endif
#ifdef PRODUCT_PM136

    if(ux_app_protocol_manager_ota_is_in_progress() || ux_app_protocol_manager_is_in_call())
    {
        UX_BT_TRACE(1,"%s now ota or call in progress, can't enter pairing mode",__func__);
        return;
    }

    if (nv_userdata_get_connect_type()) {
        bt_disconnect_inactive_device();
    } else 
#endif
    {
        app_bt_disconnect_all_acl_link();
    }

	bt_enter_bt_pair_event();
}

void ux_bt_close_delay_1s(void)
{
    bt_enter_close_box_event();
}

void ux_bt_close_delay_15s(void)
{
    app_user_flash_refresh();
#ifdef MASS_DATA_DOT_ENABLED
    mass_data_dot_flush_data();
#endif
}

static uint8 open_tone_once = 1;
#define OPEN_BOX_DELAY_TIME 200
void ux_bt_open_box_event(void)
{
	UX_BT_TRACE(0,"ux_bt_open_box_event--->g_ear_event:[%d]",g_ear_event);
    user_timer_ctrl_stop((uint32_t)ux_bt_close_delay_1s);
    user_timer_ctrl_stop((uint32_t)ux_bt_close_delay_15s);
	bt_enter_open_box_event();
#if defined(PRODUCT_PM136)   
    audio_set_latency_play_tone(true);
#endif
    if(open_tone_once == 1){
        user_timer_ctrl_start(OPEN_BOX_DELAY_TIME, (uint32_t)ux_tone_power_on_process, 0, 0, 0);
        open_tone_once = 0;
    }
    ux_update_enter_pairing_on_reconnect_mobile_failed_config(true);
    g_ear_event = UX_OPEN_BOX_EVENT;
}

//外部获取耳机事件
UX_EVENT_TYPE_T ux_external_get_g_ear_event(void)
{
    return g_ear_event;
}

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
static uint32_t total_run_time = 0;      
#define MAX_RUN_TIME 10 

static osTimerId proactively_recon_on_timer = NULL;
static void ux_bt_proactively_reconnect_timeout_handler(void const *param);
osTimerDef (USER_PROACTIVELY_HANDLER, ux_bt_proactively_reconnect_timeout_handler);

void ux_bt_proactively_reconnect_devices(void)
{
	UX_BT_TRACE(1,"%s",__func__);

	btif_device_record_t remote_addr = {0,};
		
	if (nv_record_enum_dev_records(0, &remote_addr) == BT_STS_SUCCESS) {  
        app_ibrt_conn_remote_dev_connect_request(&remote_addr.bdAddr, OUTGOING_CONNECTION_REQ, true, 0);  
    }
}

void ux_bt_proactively_reconnect_timer_start(void)
{
	UX_BT_TRACE(1,"%s",__func__);
    if (proactively_recon_on_timer == NULL) {
        proactively_recon_on_timer = osTimerCreate (osTimer(USER_PROACTIVELY_HANDLER), osTimerPeriodic, NULL);
    }
    if(proactively_recon_on_timer != NULL){
        osTimerStop(proactively_recon_on_timer);
        osTimerStart(proactively_recon_on_timer, 5000);
    }
}

void ux_bt_proactively_reconnect_timer_stop(void)
{
	UX_BT_TRACE(1,"%s",__func__);
    if(proactively_recon_on_timer != NULL) {
        osTimerStop(proactively_recon_on_timer);
        osTimerDelete(proactively_recon_on_timer);
        proactively_recon_on_timer = NULL;
    }
    total_run_time = 0;
}

static void ux_bt_proactively_reconnect_timeout_handler(void const *param)
{
    UX_BT_TRACE(1,"%s",__func__);
	                 
    if (total_run_time >= MAX_RUN_TIME) {
        ux_bt_proactively_reconnect_timer_stop(); 
        total_run_time = 0;               
        return;                            
    }
	total_run_time += 5; 
   	ux_bt_proactively_reconnect_devices();
}

void ux_bt_proactively_reconnect_send_state(uint32_t msg_id)
{
	UX_BT_TRACE(1,"%s",__func__);
	APP_MESSAGE_BLOCK msg;

    msg.mod_id = APP_MODUAL_USER_RECONNECT;
    msg.msg_body.message_id = (uint32_t)msg_id;
    msg.msg_body.message_ptr = (uint32_t)NULL;
    app_mailbox_put(&msg);
}

void ux_update_enter_pairing_on_reconnect_mobile_failed_config(bool enter_pairing)
{
    app_ui_config_t* p_app_ui_config = app_ui_get_config();
    if (enter_pairing == true) {
        p_app_ui_config->enter_pairing_on_reconnect_mobile_failed = true;
    } else {
        p_app_ui_config->enter_pairing_on_reconnect_mobile_failed = false;
    }
    app_ibrt_if_config(p_app_ui_config);
}

#endif
void ux_bt_close_box_event(void)
{
#define CLOSE_BOX_DELAY_1s 1000
#define CLOSE_BOX_DELAY_15s 15000
    if (bt_is_in_factory_mode()) {
        return;
    }
    UX_BT_TRACE(0,"ux_bt_close_box_event--->g_ear_event:[%d]",g_ear_event);
    open_tone_once = 1;
    ux_app_protocol_manager_ota_reset_all_env();
#if !defined(PRODUCT_PM136)
    audio_control_a2dp_resume_init();
#endif
    ux_bt_proactively_reconnect_timer_stop();
#if defined(PRODUCT_PM136)
    ux_set_avrcp_playback_status(UX_AVRCP_PLAYBACK_UNKNOW);
    ux_set_resume_music_flag(false);
    ux_sync_close_latency();
#endif
    g_ear_event = UX_CLOSE_BOX_EVENT;
    user_timer_ctrl_start(CLOSE_BOX_DELAY_1s, (uint32_t)ux_bt_close_delay_1s, 0, 0, 0);
    user_timer_ctrl_start(CLOSE_BOX_DELAY_15s, (uint32_t)ux_bt_close_delay_15s, 0, 0, 0);
    #ifdef GFPS_ENABLED
    /*双耳入盒时，隐藏耳机图标*/
    if(ux_get_ear_inbox_peer_state())
    {
        gfps_set_battery_datatype(HIDE_UI_INDICATION);
    }
    gfps_stop_find_ringtone();
    #endif
}

void ux_bt_put_out_event(void)
{
	UX_BT_TRACE(0,"ux_bt_put_out_event--->g_ear_event:[%d]",g_ear_event);

    device_msg_send(CAP_GET_STATUS, NULL, 0);

	bt_enter_put_out_event();
    g_ear_event = UX_PUT_OUT_EVENT;
}

void ux_bt_put_in_event(void)
{
	UX_BT_TRACE(0,"ux_bt_put_in_event--->g_ear_event:[%d]",g_ear_event);

    device_msg_send(CAP_GET_STATUS, NULL, 0);

	bt_enter_put_in_event();
    g_ear_event = UX_PUT_IN_EVENT;
}

void ux_bt_wear_on_event(void)
{
	UX_BT_TRACE(0,"ux_bt_wear_on_event");

	bt_enter_wear_on_event();
    g_ear_event = UX_WEAR_ON_EVENT;
}

void ux_bt_wear_off_event(void)
{
	UX_BT_TRACE(0,"ux_bt_wear_off_event");

	bt_enter_wear_off_event();
    g_ear_event = UX_WEAR_OFF_EVENT;
}

void ux_bt_clear_reset_event(void)
{
    bt_clear_all_device_record(TWS_AND_BT_CLEAR_RECORD);
    app_user_clear_all_data();
    ux_power_reset(TWS_PAIRING_RESET);
}

void ux_bt_clear_mobile_reset_event(void)
{
    bt_clear_all_device_record(ONLY_BT_CLEAR_RECORD);
    app_user_clear_all_data();
    ux_power_reset(TWS_PAIRING_RESET);
}

#ifdef PRODUCT_PM136
void ux_set_in_box(bool is_in_box)
{
    if (is_in_box) {
        in_box = true;
    } else {
        in_box = false;
    }
}

bool ux_get_in_box(void)
{
    return in_box;
}
#endif

#ifndef USER_STEREO_CFG
#ifndef UX_BT_TWS_ROLE_SWITCH_CHECK_BASE_MS
#define UX_BT_TWS_ROLE_SWITCH_CHECK_BASE_MS   (500)
#endif
#ifndef UX_BT_TWS_ROLE_SWITCH_CHECK_MS
#define UX_BT_TWS_ROLE_SWITCH_CHECK_MS        (3000)
#endif
#ifndef UX_BT_TWS_ROLE_SWITCH_CHECK_CNT
#define UX_BT_TWS_ROLE_SWITCH_CHECK_CNT       (UX_BT_TWS_ROLE_SWITCH_CHECK_MS/UX_BT_TWS_ROLE_SWITCH_CHECK_BASE_MS)
#endif

static uint32_t role_switch_check_cnt = 0;

uint8_t ux_get_tws_role_switch_condition(void)
{
    uint8_t cur_in_box_local, cur_in_box_peer;
    uint8_t cur_battery_local, cur_battery_peer;
    uint8_t cur_on_ear_local, cur_on_ear_peer;
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    cur_in_box_local = ux_get_ear_inbox_local_state();
    cur_in_box_peer = ux_get_ear_inbox_peer_state();
    cur_battery_local = ux_get_battery_level_local();
    cur_battery_peer = ux_get_battery_level_peer();
    cur_on_ear_local = ux_get_ear_wear_local_state();
    cur_on_ear_peer = ux_get_ear_wear_peer_state();

    TRACE(0, "cur_battery_local %d, cur_battery_peer %d\n", cur_battery_local, cur_battery_peer);
    TRACE(0, "cur_in_box_local %d, cur_in_box_peer %d\n", cur_in_box_local, cur_in_box_peer);
    TRACE(0, "cur_on_ear_local %d, cur_on_ear_peer %d\n", cur_on_ear_local, cur_on_ear_peer);

    if (!ux_app_tws_ibrt_tws_link_connected()) {
        return DONOT_NEED_SWITCH;
    }

    if (ux_app_get_bes_ota_state()) {
        return DONOT_NEED_SWITCH;
    }

    if (IBRT_MASTER != ux_app_ui_get_current_role()) {
        return DONOT_NEED_SWITCH;
    }
    
    if (ux_app_ui_role_switch_ongoing()) {
        return DONOT_NEED_SWITCH;
    }

    if (cur_in_box_local == true && cur_in_box_peer == false) {
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
        if(((hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE) || ux_btapp_hfp_is_call_active()))
        {
            return IN_OUT_BOX;
        }
#else
        return DONOT_NEED_SWITCH; // Not handled by the user, handled by the bes
#endif
    } else if (cur_in_box_local == true && cur_in_box_peer == true) {
        return DONOT_NEED_SWITCH;
    } else if (cur_in_box_local == false && cur_in_box_peer == false) {
        if(((hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE) || ux_btapp_hfp_is_call_active()))
        {
            if (cur_on_ear_local == false && cur_on_ear_peer == true) {
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
                return EAR_ON_SWITCH;
#else
    			return DONOT_NEED_SWITCH; // Not handled by the user, handled by the bes
#endif
            }
            if (cur_on_ear_local != cur_on_ear_peer) {
                return DONOT_NEED_SWITCH;
            }
        }
        if (cur_battery_local < cur_battery_peer) {
            if (cur_battery_peer >= (cur_battery_local + 10)) {
                return BAT_LEVEL_DIFF;
            }
        }
    }

    return DONOT_NEED_SWITCH;
}

static void ux_app_ui_role_switch_delay_handler(uint8_t type)
{
    ux_app_ui_role_switch(type);
    TRACE(0, "ux_app_ui_role_switch_delay_handler...\n");
}

//主从切换接口
void ux_app_tws_role_switch(void)
{
    uint8_t role_switch_state = 0;
    role_switch_state = ux_get_tws_role_switch_condition();
    if (role_switch_state == DONOT_NEED_SWITCH) {
        return;
    }
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    if (role_switch_state == BAT_LEVEL_DIFF)
#else
    if ((role_switch_state == BAT_LEVEL_DIFF) && bt_get_sync_audio_mismatch_onprocess_flag())
#endif
    {
        user_timer_ctrl_stop((uint32_t)ux_app_ui_role_switch_delay_handler);
        user_timer_ctrl_start(1000, (uint32_t)ux_app_ui_role_switch_delay_handler, role_switch_state, 0, 0);
    } else {
        ux_app_ui_role_switch(role_switch_state); 
    }
}

static void ux_bt_tws_role_switch_check_event_process(void)
{
    UX_BT_TRACE(0,"ux_bt_tws_role_switch_check_event_process check_cnt %d", role_switch_check_cnt);

    if (role_switch_check_cnt) {
        role_switch_check_cnt--;
        ux_app_tws_role_switch();
        user_timer_ctrl_start(UX_BT_TWS_ROLE_SWITCH_CHECK_BASE_MS, (uint32_t)ux_bt_tws_role_switch_check_event_process, 0, 0, 0);	
    } else {
        user_timer_ctrl_stop((uint32_t)ux_bt_tws_role_switch_check_event_process);
    }
}

void ux_bt_tws_role_switch_check_event(void)
{   
    user_timer_ctrl_stop((uint32_t)ux_bt_tws_role_switch_check_event_process);
    role_switch_check_cnt = UX_BT_TWS_ROLE_SWITCH_CHECK_CNT;
    user_timer_ctrl_start(UX_BT_TWS_ROLE_SWITCH_CHECK_BASE_MS, (uint32_t)ux_bt_tws_role_switch_check_event_process, 0, 0, 0);
}
#endif

#ifdef PRODUCT_LAVA
void ux_check_service_disconnect_timeout_handle(void)
{
    TRACE(0,"ux_check_service_disconnect_timeout_handle");
    if(service_disconnect_flag == true)
    {
        if(bts_bt_if_is_dev_link_connected(NULL))
        {
            service_disconnect_flag = false;
            service_disconnect_time_count = 0;
            TRACE(0,"mobile_link_connected return");
        }
        else
        {
            service_disconnect_time_count++;
            if(service_disconnect_time_count >= 60)
            {
                service_disconnect_time_count = 0;
                if (bt_ibrt_nvrecord_get_mobile_record() != 0 && !bts_bt_if_is_dev_link_connected(NULL))//如果有配对记录但是没有和手机连接 
                {
                    ux_bt_enter_bt_pair_event();
                    service_disconnect_flag = false;
                }

            } 
        }
    }
}
#endif

#ifndef UX_BT_AUTO_POWEROFF_CHECK_BASE_S
#define UX_BT_AUTO_POWEROFF_CHECK_BASE_S      (10)
#endif
#ifndef UX_BT_AUTO_POWEROFF_CHECK_S
#ifdef PRODUCT_LAVA
#define UX_BT_AUTO_POWEROFF_CHECK_S           (30*6*10)
#else
#ifdef TEST_VERSION
#define UX_BT_AUTO_POWEROFF_CHECK_S           (60*10)
#else
#define UX_BT_AUTO_POWEROFF_CHECK_S           (60*6*10)
#endif
#endif
#endif
#ifndef UX_BT_AUTO_POWEROFF_CHECK_CNT
#define UX_BT_AUTO_POWEROFF_CHECK_CNT         (UX_BT_AUTO_POWEROFF_CHECK_S/UX_BT_AUTO_POWEROFF_CHECK_BASE_S)
#endif
void ux_bt_auto_poweroff_check_event(void)
{
    static uint32_t auto_poweroff_check_cnt = 0;
#ifdef PRODUCT_LAVA
    ux_check_service_disconnect_timeout_handle();
#endif
    //未连接未佩戴未充电
    if ((!bts_bt_if_is_dev_link_connected(NULL) && !bts_ibrt_if_is_ibrt_link_connected(NULL)) && \
         (get_vbus_status() == false)) {
        auto_poweroff_check_cnt++;
        if (auto_poweroff_check_cnt >= UX_BT_AUTO_POWEROFF_CHECK_CNT) {
            UX_BT_TRACE(0, "ux_bt_auto_poweroff_check_event done!!!");
#ifdef PRODUCT_LAVA
            app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
#else
            ux_sync_power_off();
#ifdef MASS_DATA_DOT_ENABLED
            power_mass_data_dot_idle_timeout();
#endif
#endif

            auto_poweroff_check_cnt = 0;
        }
    } else {
        auto_poweroff_check_cnt = 0;
    }
}

void factory_app_bt_set_access_mode(uint8_t mode)
{
    app_bt_set_access_mode(mode);
}

typedef void (*bt_event_callback)(void);
#define BT_EVENT_NUM 6
static bt_event_callback bt_event_callback_tab[BT_EVENT_NUM];

void ux_ear_bt_event_handle(void)
{
    static uint8_t first_opt = 0;
    UX_BT_TRACE(0,"ux_ear_bt_event_handle %d, %d, %d", bt_init_state_get(), g_ear_event, __LINE__);
    if (bt_init_state_get() == false) {
        return;
    }

    if (first_opt == 0) {
        first_opt = 1;
        if (g_ear_event == UX_PUT_IN_EVENT || g_ear_event == UX_WEAR_OFF_EVENT) {
            memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
            bt_event_callback_tab[0] = ux_bt_open_box_event;
            bt_event_callback_tab[1] = ux_bt_put_in_event; 
        }
    }
    for (uint8_t i = 0; i < BT_EVENT_NUM; i++) {
        if (bt_event_callback_tab[i] == NULL) {
            break;
        }
        (bt_event_callback_tab[i])();
    }

    device_timer_stop(DEVICE_TIMER_BT);
}

static uint8_t bt_enable_opt = 1;
void ux_bt_disable_opt(void)
{
    bt_enable_opt = 0;
}

static uint8_t ux_bt_is_enable_opt(void)
{
    return bt_enable_opt;
}

void ux_ear_bt_status_process(uint32_t event)
{
    UX_BT_TRACE(0,"ux_ear_bt_status_process %d, %d, %d", event, __LINE__, g_ear_event);
    if (!ux_bt_is_enable_opt() && event != UX_CLOSE_BOX_EVENT) {
        return;
    }

    switch(event) {
        case UX_TWS_PAIRING_EVENT:
            memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
            ux_bt_clear_reset_event();
            return;
        case UX_OPEN_BOX_EVENT:
            if (g_ear_event == UX_CLOSE_BOX_EVENT || g_ear_event == UX_INVALID_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_open_box_event;
                g_ear_event = UX_OPEN_BOX_EVENT;
            } else if (g_ear_event == UX_OPEN_BOX_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_open_box_event;
                bt_event_callback_tab[1] = ux_bt_put_in_event;
                g_ear_event = UX_PUT_IN_EVENT;
            } else {
                return;
            }
            break;
        case UX_CLOSE_BOX_EVENT:
            if (g_ear_event == UX_OPEN_BOX_EVENT || g_ear_event == UX_INVALID_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_close_box_event;
                g_ear_event = UX_CLOSE_BOX_EVENT;
            } else if (g_ear_event == UX_PUT_IN_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_close_box_event;
                g_ear_event = UX_CLOSE_BOX_EVENT;
            } else if (g_ear_event == UX_PUT_OUT_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_in_event;
                bt_event_callback_tab[1] = ux_bt_close_box_event;
                g_ear_event = UX_CLOSE_BOX_EVENT;
            } else if (g_ear_event == UX_WEAR_OFF_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_in_event;
                bt_event_callback_tab[1] = ux_bt_close_box_event;
                g_ear_event = UX_CLOSE_BOX_EVENT;
            } else if (g_ear_event == UX_WEAR_ON_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_wear_off_event;
                bt_event_callback_tab[1] = ux_bt_put_in_event;
                bt_event_callback_tab[2] = ux_bt_close_box_event;
                g_ear_event = UX_CLOSE_BOX_EVENT;
            } else {
                return;
            }
            
            break;
        case UX_PUT_IN_EVENT:
            if (g_ear_event == UX_PUT_OUT_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_in_event;
                g_ear_event = UX_PUT_IN_EVENT;
#ifdef PRODUCT_PM136
                ux_sync_reconn_mobile();
#endif
            } else if (g_ear_event == UX_WEAR_OFF_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_in_event;
                g_ear_event = UX_PUT_IN_EVENT;
            } else if (g_ear_event == UX_WEAR_ON_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_wear_off_event;
                bt_event_callback_tab[1] = ux_bt_put_in_event;
                g_ear_event = UX_PUT_IN_EVENT;
            } else if (g_ear_event == UX_OPEN_BOX_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_in_event;
                g_ear_event = UX_PUT_IN_EVENT;
            } else {
                ux_ear_state_tws_update_handle(UX_PUT_IN_EVENT);
                return;
            }
            
            break;
        case UX_PUT_OUT_EVENT:
#ifdef PRODUCT_LAVA
            out_box_time = hal_sys_timer_get();
#endif 
            if (g_ear_event == UX_OPEN_BOX_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_out_event;
                g_ear_event = UX_PUT_OUT_EVENT;
            } else if (g_ear_event == UX_CLOSE_BOX_EVENT || g_ear_event == UX_INVALID_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_open_box_event;
                bt_event_callback_tab[1] = ux_bt_put_out_event;
                g_ear_event = UX_PUT_OUT_EVENT;
            } else if (g_ear_event == UX_PUT_IN_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_out_event;
                g_ear_event = UX_PUT_OUT_EVENT;
            } else {
                return;
            }
            
            break;
        case UX_WEAR_OFF_EVENT:
            if (g_ear_event == UX_WEAR_ON_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_wear_off_event;
                g_ear_event = UX_WEAR_OFF_EVENT;
            } else {
                return;
            }
            break;
        case UX_WEAR_ON_EVENT:
            if (g_ear_event == UX_WEAR_OFF_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_wear_on_event;
                g_ear_event = UX_WEAR_ON_EVENT;
            } else if (g_ear_event == UX_PUT_OUT_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_wear_on_event;
                g_ear_event = UX_WEAR_ON_EVENT;
            } else if (g_ear_event == UX_PUT_IN_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_out_event;
                bt_event_callback_tab[1] = ux_bt_wear_on_event;
                g_ear_event = UX_WEAR_ON_EVENT;
            } else if (g_ear_event == UX_OPEN_BOX_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_put_out_event;
                bt_event_callback_tab[1] = ux_bt_wear_on_event;
                g_ear_event = UX_WEAR_ON_EVENT;
            } else if (g_ear_event == UX_CLOSE_BOX_EVENT || g_ear_event == UX_INVALID_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_open_box_event;
                bt_event_callback_tab[1] = ux_bt_put_out_event;
                bt_event_callback_tab[2] = ux_bt_wear_on_event;
                g_ear_event = UX_WEAR_ON_EVENT;
            } else {
                return;
            }
            break;
        case UX_BT_PAIRING_EVENT:
            if (g_ear_event == UX_CLOSE_BOX_EVENT || g_ear_event == UX_INVALID_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_open_box_event;
                bt_event_callback_tab[1] = ux_bt_enter_bt_pair_event;
                g_ear_event = UX_OPEN_BOX_EVENT;
            } else if (g_ear_event == UX_OPEN_BOX_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_enter_bt_pair_event;
                g_ear_event = UX_OPEN_BOX_EVENT;
            } else if (g_ear_event == UX_PUT_IN_EVENT) {
                memset(bt_event_callback_tab, 0, BT_EVENT_NUM * sizeof(bt_event_callback));
                bt_event_callback_tab[0] = ux_bt_enter_bt_pair_event;
                g_ear_event = UX_OPEN_BOX_EVENT;
            } else {
                return;
            }
            break;
        default:
            break;
    }
    ux_ear_state_tws_update_handle(g_ear_event);
    if (bt_init_state_get() == true) {
        ux_ear_bt_event_handle();
    } else {
        device_timer_start(DEVICE_TIMER_BT, 30, ux_ear_bt_event_handle);
    }
}


void ux_bt_process(uint32_t event)
{
    ux_ear_bt_status_process(event);
}

void ux_bt_role_switch_process(uint32_t event)
{
    switch (event) {
#ifndef USER_STEREO_CFG
        case UX_TWS_ROLE_SWITCH_CHECK_EVENT:
             ux_bt_tws_role_switch_check_event();
            break;
#endif
        default:
            break;
    }
}

uint8_t ux_bt_audio_get_device_for_user_action(void)
{
    uint8_t device_id = app_bt_audio_get_device_for_user_action();
    return device_id;
}

struct BT_DEVICE_T * ux_bt_get_device(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    return curr_device;
}

#ifndef USER_STEREO_CFG
void ux_bt_enter_freeman_mode(void)
{
    bt_clear_all_device_record(FREE_MAN_MODE_CLEAR_RECORD);
    user_timer_ctrl_start(1000, (uint32_t)app_freeman_mode_enter, 0, 0, 0);
}
#endif

void ux_bt_clear_mobile_device_record(void)
{
    bt_clear_all_device_record(ONLY_BT_CLEAR_RECORD);
}

void ux_bt_enter_ship_mode(void)
{
    device_msg_send(CHG_ENTER_SHIP_MODE, NULL, 0);
}

void ux_bt_disconnect_device(void)
{
    system_event_send(UX_CLOSE_BOX_EVENT);
}

void ux_bt_reconnect_device(void)
{
    system_event_send(UX_OPEN_BOX_EVENT);
}

#ifndef UX_BT_RECONNECT_DEVICE_DELAY_MS
#define UX_BT_RECONNECT_DEVICE_DELAY_MS   (4000)
#endif

static void ux_bt_reconnect_device_trig_process(void)
{
    UX_BT_TRACE(0,"ux_bt_reconnect_device_trig_process");

    system_event_send(UX_OPEN_BOX_EVENT);
}

static void ux_bt_reconnect_device_trig(void)
{
    user_timer_ctrl_stop((uint32_t)ux_bt_reconnect_device_trig_process);
    user_timer_ctrl_start(UX_BT_RECONNECT_DEVICE_DELAY_MS, (uint32_t)ux_bt_reconnect_device_trig_process, 0, 0, 0);
}

void ux_bt_reconnect_device_handle(void)
{
    system_event_send(UX_CLOSE_BOX_EVENT);
    ux_bt_reconnect_device_trig();
}

static uint8_t tx_power_calib_flag = TX_PWR_12DBM;

uint8_t ux_bt_tx_power_init_value(void)
{
    return TX_PWR_12DBM;
}

void ux_bt_set_tx_power_calib_flag(uint8_t grade)
{
    tx_power_calib_flag = grade;
}

uint8_t ux_bt_get_tx_power_calib_flag(void)
{
    UX_BT_TRACE(1, "get tx_power_calib_flag: %d", tx_power_calib_flag);
    if (tx_power_calib_flag < TX_PWR_10DBM  || tx_power_calib_flag > TX_PWR_12DBM) {//读出flash超出10~12就取默认值12DB
       tx_power_calib_flag = TX_PWR_12DBM;
    }

    return tx_power_calib_flag;
}

void ux_bt_set_tx_power_handle(uint8_t grade)
{
    ux_bt_set_tx_power_calib_flag(grade);
    UX_BT_TRACE(1, "set tx_power_calib_flag: %d", ux_bt_get_tx_power_calib_flag());
    //customer option
    bt_drv_rf_set_customer_config(NULL);
    //TX power init
    bt_drv_tx_pwr_init();
}

uint8_t ux_bt_get_tx_power_flag_handle(void)
{
    tx_power_calib_flag = at_tx_power_read_to_flash();
    UX_BT_TRACE(1, "get tx_power_flag: %d", tx_power_calib_flag);
    if (tx_power_calib_flag < TX_PWR_10DBM  || tx_power_calib_flag > TX_PWR_12DBM) {//读出flash超出10~12就取默认值12DB
       tx_power_calib_flag = TX_PWR_12DBM;
    }

    return tx_power_calib_flag;
}

void ux_bt_get_bt_mac_addr(uint8_t *btAddr)
{
	TRACE(1,"%s ",__func__);
    uint8_t localbtAddr[6];
    factory_section_original_btaddr_get(localbtAddr);
    btAddr[0] = *(localbtAddr + 5);
    btAddr[1] = *(localbtAddr + 4);
    btAddr[2] = *(localbtAddr + 3);
    btAddr[3] = *(localbtAddr + 2);
    btAddr[4] = *(localbtAddr + 1);
    btAddr[5] = *(localbtAddr);
    return;
}

void ux_bt_set_bt_mac_addr(uint8_t* btAddr)
{
    TRACE(1,"%s ",__func__);
    uint8_t localbtAddr[6];
    for (uint8_t i = 0; i < 6; i++) 
    {
        localbtAddr[i] = btAddr[5 - i];
    }
    factory_section_set_bt_address(localbtAddr);
}

void ux_bt_get_ble_mac_addr(uint8_t *bleAddr)
{
   	TRACE(1,"%s ",__func__);
    uint8_t localbleAddr[6];
    factory_section_original_bleaddr_get(localbleAddr);
    bleAddr[0] = *(localbleAddr + 5);
    bleAddr[1] = *(localbleAddr + 4);
    bleAddr[2] = *(localbleAddr + 3);
    bleAddr[3] = *(localbleAddr + 2);
    bleAddr[4] = *(localbleAddr + 1);
    bleAddr[5] = *(localbleAddr);
    return;
}

void ux_bt_set_ble_mac_addr(uint8_t* bleAddr)
{
    TRACE(1,"%s ",__func__);
    uint8_t localbleAddr[6];
    for (uint8_t i = 0; i < 6; i++) 
    {
        localbleAddr[i] = bleAddr[5 - i];
    }
    factory_section_set_ble_address(localbleAddr);
}

uint8_t* ux_bt_get_bt_name(void)
{
    if(ux_bt_get_at_set_bt_name_flag() == false)
    {
        return (uint8_t *)BT_USER_NAME;
    }
    return factory_section_get_bt_name();
}

uint8_t* ux_bt_get_ble_name(void)
{
    if(ux_bt_get_at_set_bt_name_flag() == false)
    {
        return (uint8_t *)BLE_USER_NAME;
    }
    return factory_section_get_ble_name();
}

// #ifdef SANUO
// u8 ux_bt_set_bt_name (const char *name, int len)
// #else
void ux_bt_set_bt_name(const char *name, int len)
// #endif
{
// #ifdef SANUO
//     return factory_section_set_bt_name(name, len, 't');
// #else
    factory_section_set_bt_name(name, len);
// #endif
}

// #ifdef SANUO
// u8 ux_bt_set_ble_name (const char *name, int len)
// {
//     return factory_section_set_bt_name(name, len, 'e');
// }
// #endif

bool ux_bt_get_at_set_bt_name_flag(void)
{
    if(at_bt_name_read_to_flash() == 0x5A)
    {
        return true;
    }
    return false;
}

user_app_ux_status_e bt_work_status(void)
{
    if (bts_tws_if_is_tws_link_connected()) {
        if (TWS_MASTER_ROLE == bt_get_tws_role()) {
            if (ux_btapp_has_mobile_link_connected()) {
                if (ux_btapp_hfp_incoming_calls()) {
                    return APP_UX_STATUS_INCOMMING;
                } else if(ux_btapp_hfp_is_sco_active()) {
                    return APP_UX_STATUS_CALLING;
                } else if(ux_btapp_a2dp_is_music_ongoing()) {                        
                    return APP_UX_STATUS_PLAYING;
                } else {
                    return APP_UX_STATUS_IDLE;
                }
            } else {   
                return APP_UX_STATUS_NOT_READY;
            }
        } else {
            if (ux_btapp_has_snoop_link_connected()) {
                if (ux_btapp_hfp_incoming_calls()) {
                    return APP_UX_STATUS_INCOMMING;
                } else if(ux_btapp_hfp_is_sco_active()) {
                    return APP_UX_STATUS_CALLING;
                } else if(ux_btapp_a2dp_is_music_ongoing()) {                        
                    return APP_UX_STATUS_PLAYING;
                } else {
                    return APP_UX_STATUS_IDLE;
                }
            } else {   
                return APP_UX_STATUS_NOT_READY;
            }
        }
    } else {
        if (ux_btapp_has_mobile_link_connected()) {
            if (ux_btapp_hfp_incoming_calls()) {
                return APP_UX_STATUS_INCOMMING;
            } else if(ux_btapp_hfp_is_sco_active()) {
                return APP_UX_STATUS_CALLING;
            } else if(ux_btapp_a2dp_is_music_ongoing()) {                        
                return APP_UX_STATUS_PLAYING;
            } else {
                return APP_UX_STATUS_IDLE;
            }
        } else {   
            return APP_UX_STATUS_NOT_READY;
        }
    }
}

void ux_bt_get_peer_mac_address(uint8_t *address)
{
    uint8_t peerAddr[6];
    TRACE(1,"%s ",__func__);

    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    memcpy(peerAddr, p_ibrt_ctrl->peer_addr.address, 6);
    address[0] = *(peerAddr + 5);
    address[1] = *(peerAddr + 4);
    address[2] = *(peerAddr + 3);
    address[3] = *(peerAddr + 2);
    address[4] = *(peerAddr + 1);
    address[5] = *(peerAddr);
    return;
}

bool ux_bt_get_ibrt_tws_link_connected(void)
{
    return bt_get_ibrt_tws_link_connected();
}

bool ux_bt_is_a2dp_connected_already(void)
{
    return bt_is_a2dp_connected_already();
}

bool ux_bt_is_hfp_connected_already(void)
{
    return bt_is_hfp_connected_already();
}

uint8_t ux_bt_a2dp_volume_get(void)
{
    return bt_a2dp_volume_get();
}

uint8_t ux_bt_hfp_volume_get(void)
{
    return bt_hfp_volume_get();
}

int ux_bt_get_tws_role(void)
{
    if (bt_get_tws_role() == TWS_MASTER_ROLE) 
    {
        return 0;
    }
    else if (bt_get_tws_role() == TWS_SLAVE_ROLE) 
    {
        return 1;
    }
    return 2;
}

bool ux_bt_get_bt_connect_status(void)
{
    return bt_get_bt_connect_status();
}

int ux_bt_get_bt_status(void)
{
    return ux_bt_at_get_bt_status();
}

int ux_bt_get_mobile_record()
{
    return ux_bt_at_get_mobile_record();
}

void ux_bt_get_mobile_address(uint8_t num, at_mobile_info_t *at_mobile_info)
{
    if (num > UX_BT_MAX_MOBILE_CONNECT_NUM) {
        TRACE(1,"%s ",__func__);
        return;
    }
    for (int i = (num - 1); i >= 0; --i)
    {
        ux_bt_at_get_mobile_address(i, &at_mobile_info->mobbuff[i].btaddr);
    }
}

bool ux_bt_refresh_adv_is_allowed(void)
{
    if (power_get_data(POWER_CHARGE_STATUS) == 2 || g_ear_event == UX_CLOSE_BOX_EVENT) {
        return false;
    }

    return true;
}

#ifdef PRODUCT_PM136
void ux_sync_reconn_mobile(void)
{
    TRACE(0, "[ux_reconn_mobile][app_ibrt_if_is_any_mobile_connected:%d]", app_ibrt_if_is_any_mobile_connected());
    if (app_ibrt_if_is_any_mobile_connected()) {
        TRACE(0, "[mobile_connected][return]");
        return;
    }
    uint8_t send_buf[1] = {0};
    send_buf[0] = 0x01;
    if (bt_get_ibrt_tws_link_connected()) {
        if (app_ibrt_if_get_ui_role() != TWS_UI_MASTER) {
            TRACE(0, "[%d][ux_reconn][sync_msg_to_master]ROLE:%d", __LINE__, app_ibrt_if_get_ui_role());
            //给同步消息到主耳处理回连
            user_tws_msg_send(TWS_MSG_SYNC_UX_RECONN_MOBILE, (uint8_t)sizeof(send_buf), send_buf);
        } else {
            ux_reconn_mobile();
        }
    }
}

void ux_reconn_mobile(void)
{
    bt_status_t            retStatus;
    btif_device_record_t   record;
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    int                    paired_dev_count = nv_record_get_paired_dev_count();
    uint8_t current_max_links = app_ui_support_max_links();

    TRACE(0,"Master addr:");
    EARBUDS_DUMP8("%02x ",p_ibrt_ctrl->local_addr.address, 6);
    TRACE(0,"Slave addr:");
    EARBUDS_DUMP8("%02x ",p_ibrt_ctrl->peer_addr.address, 6);

    bool sdk_is_multipoint = (current_max_links > 1);
    if (sdk_is_multipoint) {
        paired_dev_count = 2;
    } else {
        paired_dev_count = 1;
    }

    TRACE(0, "[ux_reconn_mobile][sdk_is_multipoint:%d] paired_dev_count:%d", sdk_is_multipoint, paired_dev_count);

    for (int32_t index = paired_dev_count - 1; index >= 0; index--) {
        retStatus = nv_record_enum_dev_records(index, &record);
        if (BT_STS_SUCCESS == retStatus) {
            TRACE(1,"The index %d of nv records:", index);
            EARBUDS_DUMP8("%02x ", record.bdAddr.address, 6);
            if (memcmp(record.bdAddr.address, p_ibrt_ctrl->local_addr.address, BTIF_BD_ADDR_SIZE) != 0 ||
                memcmp(record.bdAddr.address, p_ibrt_ctrl->peer_addr.address, BTIF_BD_ADDR_SIZE) != 0) {
                TRACE(0, "reconn the nv record entry %d", index);
                EARBUDS_DUMP8("%02x ", record.bdAddr.address, 6);
                app_ibrt_if_connect_mobile_device(&record.bdAddr, 6);
            }
        }
    }
}
#endif

void ux_enter_pairing_on_mobile_disconnect(uint8_t reason)
{
    if (!bts_bt_if_is_dev_link_connected(NULL)) {
        switch (reason) {
            case BTIF_BEC_USER_TERMINATED://安卓手机断开连接，主动关闭蓝牙；iphone主动关闭蓝牙
            case BTIF_BEC_POWER_OFF://电脑主动关闭蓝牙
            case BTIF_BEC_LOCAL_TERMINATED://iphone断开连接
                if (ux_external_get_g_ear_event() != UX_CLOSE_BOX_EVENT) {
                    TRACE(0, "[ux_enter_pairing_on_mobile_disconnect]");
                    TRACE(0, "[ux_enter_pairing_on_mobile_disconnect][nv_userdata_get_connect_type:%d]", nv_userdata_get_connect_type());
                    if (nv_userdata_get_connect_type()) {
                        bt_disconnect_inactive_device();
                    } else {
                        app_bt_disconnect_all_acl_link();
                    }
#ifdef TEST_VERSION
                    TRACE(0, "TEST_VERSION disallow bt_enter_bt_pair_event");
#else
                    bt_enter_bt_pair_event();
#endif
                }
                break;
            
            default:
                break;
        }
    }
}