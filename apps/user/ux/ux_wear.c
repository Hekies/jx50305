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

#include "stdio.h"
#include "ux_main.h"
#include "tws_msg_sync.h"
#include <string.h>
#include "system.h"
#include "ux_tone.h"
#include "audio_anc.h"
#include "user_audio.h"
#include "device_adapter.h"
#include "a2dp_decoder.h"
#ifdef PRODUCT_BO1165
#include "cwm_port.h"
#endif
#if defined(PRODUCT_PM136)
#include "ux_app_protocol_manager.h"
#include "adapter_audio.h"
#include "ux_bt.h"
#endif

#define UX_WEAR_DEBUG_OPEN

#ifdef UX_WEAR_DEBUG_OPEN
#define UX_WEAR_TRACE(n, s, ...)      TRACE(n, "[UX_WEAR]" s, ##__VA_ARGS__)
#else
#define UX_WEAR_TRACE(...)
#endif

static uint8_t debunce_cnt = 0;
#define WEAR_ON_DEBUNCE_TIME  50
#define WEAR_ON_DEBUNCE_COUNT  2




static void wear_event_send(UX_EVENT_TYPE_T event)
{
    static uint8_t wear_event = UX_WEAR_OFF_EVENT;
    UX_WEAR_TRACE(0, "wear_event_send %d, %d", wear_event, event);
    if (wear_event != event) {
        wear_event = event;
        system_event_send(event);
    }
}

static void wear_on_debunce_timer_handle(void)
{
    UX_WEAR_TRACE(0, "wear_on_debunce_timer_handle, %d, %d", ux_get_ear_inbox_local_state(), debunce_cnt);
    if (ux_get_ear_inbox_local_state()) {
        debunce_cnt = 0;
        wear_event_send(UX_WEAR_OFF_EVENT);
        device_timer_stop(DEVICE_TIMER_WEAR);
        return;
    }
    if (debunce_cnt < WEAR_ON_DEBUNCE_COUNT) {
        debunce_cnt++;
    } else {
        debunce_cnt = 0;
        wear_event_send(UX_WEAR_ON_EVENT);
        device_timer_stop(DEVICE_TIMER_WEAR);
        return;
    }
}

void ux_wear_process(uint32_t event)
{
    UX_WEAR_TRACE(0, "ux_wear_process event %d", event);
    switch(event) {
        case UX_SENSOR_WEAR_ON_EVENT:
            debunce_cnt  = 0;

            device_timer_start(DEVICE_TIMER_WEAR, 30, wear_on_debunce_timer_handle);
            
            break;
        case UX_SENSOR_WEAR_OFF_EVENT:
            debunce_cnt = 0;
            device_timer_stop(DEVICE_TIMER_WEAR);
            wear_event_send(UX_WEAR_OFF_EVENT);
            break;
        case UX_GSENSOR_SIDE_DECTED_DONE_EVENT:

            break;
        default:
            break;
    }
}

void ux_channel_set(uint8_t cfg)
{
    if (cfg == 0) {
        if (ux_get_ear_side() == UX_EAR_SIDE_RIGHT) {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);
        } else {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);
        }
    } else if (cfg == 1) {
        if (ux_get_ear_side() == UX_EAR_SIDE_RIGHT) {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);
        } else {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);
        }
    } else if (cfg == 2) {
        a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_STEREO);
    }
#ifdef PRODUCT_BO1165
    audio_dyn_mute_set2(200);
#endif
}

extern EAR_STATUS_T ear_status;

#ifdef CYWEE_ALGO
void ux_audio_channel_select(void)
{
#if defined(PRODUCT_PM136)
    if (audio_a2dp_get_is_ldac_mode())
    {
        audio_set_flag_for_sw(true);
        audio_dyn_mute_set(800);
    }
#endif
    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
        ux_channel_set(2);
        return;
    }
    if (ux_get_ear_wear_local_state() && ux_get_ear_wear_peer_state()) { //根据检测状态设置声道
        TRACE(0, "[ux_audio_channel_select]local:%d", ear_status.local.gs_side);
        TRACE(0, "[ux_audio_channel_select]peer:%d", ear_status.peer.gs_side);
        if (ear_status.local.gs_side == ear_status.peer.gs_side) { //local 和 peer 都相同，声道设置根据物理左右分配声道
            ux_channel_set(0);
        } else if (ear_status.local.gs_side == CYWEE_SIDE_LEFT) {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);
#ifdef PRODUCT_BO1165
            audio_dyn_mute_set2(200);
#endif
        } else if ((ear_status.local.gs_side == CYWEE_SIDE_RIGHT)) {
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);
#ifdef PRODUCT_BO1165
            audio_dyn_mute_set2(200);
#endif
        }
    } else if (!ux_get_ear_wear_local_state() && !ux_get_ear_wear_peer_state()) {//保持默认声道
        ux_channel_set(0);
    } else { //左右声道混音
        ux_channel_set(2);
    }
#if defined(PRODUCT_PM136)
    ux_app_protocol_manager_notify_battery_level();
#endif
}
#endif

void ux_wear_handle(bool type, uint8_t wear_state)
{
    if (type) {  //peer
        if (wear_state != ux_get_ear_wear_peer_state()) {
            UX_WEAR_TRACE(0, "ux_wear_handle peer_wear %d", wear_state);
            ux_set_ear_wear_peer_state(wear_state);
#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
            ux_tone_wear_play(type);
#endif
            if (ux_get_power_off_reason_peer() == 0) {
                audio_control_a2dp_status(type);
            }
        } else {
            return;
        }
    } else {
        if (wear_state != ux_get_ear_wear_local_state()) {
            UX_WEAR_TRACE(0, "ux_wear_handle local_wear %d", wear_state);
            ux_set_ear_wear_local_state(wear_state);
#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
            ux_tone_wear_play(type);
#endif
            if (ux_get_power_off_reason_local() == 0) {
                audio_control_a2dp_status(type);
            }
#if (!defined(PRODUCT_BO1165))
            ux_tone_lowbat_wear_delay_10s_play(wear_state);
#endif
#ifdef ANC_ENABLE
            audio_anc_wear_box(true);
#endif
        } else {
            return;
        }
    }
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    ux_tws_role_switch_check_handle();
#endif
#ifdef CYWEE_ALGO
#ifdef PRODUCT_PM136
    if ((wear_state == ux_get_ear_wear_peer_state() && type) || (wear_state == ux_get_ear_wear_local_state() && !type)) {
        if (ux_get_ear_wear_local_state() && ux_get_ear_wear_peer_state()) {  //both wear
#ifdef PRODUCT_PM136
            if (ux_get_running_cywee() == true) {
                if (adapter_audio_get_codec_type() != USER_MUSIC_FORMAT_LDAC || !ux_bt_get_bt_connect_status()) {
                    ux_cywee_algo_detect_start(); 
                }
            }
#endif
        } else {
#ifdef PRODUCT_PM136
            ux_cywee_algo_detect_stop();
#endif
        }
    }
#else
    if(!type){
        if(ux_get_ear_wear_local_state()){
            cwm_send_wear_state(1);
            cwm_algo_open(E_ALGO_IDX_TAP);
        }
        else{
            cwm_send_wear_state(0);
            cwm_algo_close(E_ALGO_IDX_TAP);
        }
    }
    if(ux_get_ear_wear_local_state() && ux_get_ear_wear_peer_state()){
        cwm_algo_open(E_ALGO_IDX_EARSIDE_SYNC);
    }
    else{
        cwm_algo_close(E_ALGO_IDX_EARSIDE_SYNC);
    }    
#endif
#endif
}

void ux_wear_init(void)
{
    // TODO: add your code here
#if defined(CYWEE_ALGO)
    ux_audio_channel_select();
#endif
}

