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
#ifndef __UX_TONE_H__
#define __UX_TONE_H__

#include <stdio.h>
#include "stdbool.h"
#ifdef __cplusplus
extern "C" {
#endif
void ux_tone_play_leak_detect(void);
bool ux_tone_leak_detect_is_play(void);
void ux_tone_play_find_me(void);
bool ux_tone_is_find_me(void);
void ux_tone_play_dirac(void);
void ux_tone_dirac_process(void);
void ux_tone_set_dirac_onoff(void);
void ux_tone_lowbat_wear_delay_10s_play(uint8_t status);
void ux_tone_lowbat_process(void);
bool ux_tone_power_off_flag(void);
void ux_tone_power_off_process(void);
void ux_tone_power_on_process(void);
void ux_tone_anc_process(bool is_anc);
void ux_tone_set_off_aud_id(uint16_t aud_id);
void ux_tone_anc_play_last(void);
void ux_tone_wear_connect_sync_send(void);
void ux_tone_wear_connect_sync_process(uint8_t* p_buff, uint16_t length);
void ux_tone_wear_play(uint8_t status);
void ux_tone_play_connect_stop_wear_delay(uint16_t aud_id);
bool ux_tone_wear_is_playing(void);
bool ux_tone_wear_status_is_played(void);
void ux_tone_connect_process(void);
void ux_tone_set_bt_status_max_incoming_conn_flag(bool incoming_flag);
bool ux_tone_get_bt_status_max_incoming_conn_flag(void);
void ux_tone_disconnect_process(uint8_t id, uint8_t discReason);
uint8_t ux_tone_get_volume(uint8_t aud_id);
#ifdef PRODUCT_BO1165
#define TONE_USE_EN 0
#define TONE_USE_CN 1
#define TONE_USE_GM 2
#define TONE_USE_JP 3
uint8_t ux_tone_language_default_get(void);
void ux_tone_language_set(uint8_t lan);
uint8_t ux_tone_language_get(void);
uint8_t ux_tone_volume_default_get(void);
void ux_tone_volume_set(uint8_t vol);
uint8_t ux_tone_volume_get(void);
#endif
bool ux_tone_is_ear_or_connect(uint8_t aud_id);
void ux_tone_volume_play(int8_t volume);
void ux_tone_touch_delay_play(uint8_t key_event);
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
void ux_tone_connect_play(void);
void ux_tone_low_latency_on_play(void);
void ux_tone_low_latency_off_play(void);
void ux_tone_bass_enhancer_play(void);
void ux_tone_lowbat_play(void);
#if defined(PRODUCT_BO1165)
void ux_tone_update_find_ear_state(void);
#endif
void ux_tone_sound_where_play(bool isplay);
#endif
void ux_tone_incoming_call_delay_click_tone(void);
void ux_tone_set_sco_click_event(uint8_t event);
void ux_tone_set_mobile_disconn_event(uint8_t event_id, uint8_t event);
uint8_t ux_tone_get_mobile_disconn_event(uint8_t event_id);
void ux_tone_set_volume_from_mobile(bool status);
#ifdef AGING_TEST
void ux_tone_at_loop_tone(void);
#endif
#ifdef PRODUCT_LAVA
void ux_factory_reset_tone_play(void);
void ux_tone_enter_pairing_play(void);
#endif
bool ux_app_reboot_get_tone_flag(void);
void ux_app_reboot_tone_timer_start(void);
void ux_tone_timer_start(bool need_start);
bool ux_tone_get_timer(void);

#ifdef PRODUCT_BO1165
bool ux_tone_pumpWater_get(void);
void ux_tone_pumpWater_ctrl(bool isplay);
#endif
#ifdef __cplusplus
}
#endif
#endif

