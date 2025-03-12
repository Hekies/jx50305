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
        default:
            break;
    }
}

void ux_wear_handle(bool type, uint8_t wear_state)
{
    if (type) {  //peer
        if (wear_state != ux_get_ear_wear_peer_state()) {
            UX_WEAR_TRACE(0, "ux_wear_handle peer_wear %d", wear_state);
            ux_set_ear_wear_peer_state(wear_state);
            ux_tone_wear_play(type);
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
            ux_tone_wear_play(type);
#ifdef PRODUCT_PM136
            ux_tws_role_switch_check_handle();
#endif
            if (ux_get_power_off_reason_local() == 0) {
                audio_control_a2dp_status(type);
            }
            #ifndef PRODUCT_PM136
            ux_tone_lowbat_wear_delay_10s_play(wear_state);
            #endif
#ifdef ANC_ENABLE
            audio_anc_wear_box(true);
#endif
        } else {
            return;
        }
    }
    if (ux_get_ear_wear_local_state() && ux_get_ear_wear_peer_state()) {  //both wear

    } else {

    }
}

void ux_wear_init(void)
{
    // TODO: add your code here
}

