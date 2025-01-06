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
#ifndef PRODUCT_PM136
#ifdef ANC_ENABLE
#include <string.h>
#include "audio_anc.h"
#include "adapter_audio.h"
#include "bt.h"
#include "user_debug.h"
#include "tws_msg_sync.h"
#include "system.h"
#include "ux_tone.h"
#include "ux_main.h"
#include "user_audio.h"
#include "ux_app.h"
#include "app_user.h"
#include "audio_freq.h"
#include "ux_key.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif
#define AUDIO_ANC_DEBUG_OPEN

#ifdef AUDIO_ANC_DEBUG_OPEN
#define ANC_TRACE(n, s, ...)      USER_TRACE(n, "[AUDIO_ANC]" s, ##__VA_ARGS__)
#else
#define ANC_TRACE(...)
#endif

#ifdef APS_ENABLE
static bool aps_anc_is_start = false;
static bool anc_is_switching = false;
#endif

typedef struct {
    uint8_t cur_mem_single_mode;        //单耳记忆模式
    uint8_t cur_mem_double_mode;        //双耳记忆模式
    uint8_t cur_set_mode;               //当前设置的模式
    uint8_t anc_on_level;               //降噪模式中选择的降噪等级
    uint8_t anc_local_status;           //出入耳状态或者出入盒状态
    uint8_t anc_peer_status;            //对耳出入耳状态或者出入盒状态
    uint8_t anc_key_switch_type;        //按键切换类型
    uint8_t old_adapt_mode;             //旧的环境自适应模式
    uint8_t fir_delay_status;           //fir延时等待状态
    bool adapt_onoff;                   //环境自适应开关
    bool fir_test_set_anc;              //fir测试设置模式标志
    bool fir_fail_send;                 //fir失败发送
    bool is_anc_tone;                   //是否需要播放提示音
    bool is_factory_test;               //产测标志
    uint8_t cur_men_factory_mode;       //产测记忆模式
} AUDIO_ANC_T;

typedef enum {
    USER_ANC_KEY_NORMAL = 0,        //关闭-降噪-透传
    USER_ANC_KEY_OFF_ON,            //关闭-降噪
	USER_ANC_KEY_OFF_THROUGH,	    //关闭-通透
	USER_ANC_KEY_ON_THROUGH,        //降噪-通透
} USER_ANC_KEY;

typedef enum {
    USER_ANC_SYNC_WEAR = 0x01,
    USER_ANC_SYNC_KEY,
    USER_ANC_SYNC_MODE,
    USER_ANC_SYNC_FIR,
    USER_ANC_SYNC_ROLE_SWITCH,
} USER_ANC_SYNC;

typedef enum {
	USER_ADAPT_ANC_INVALID = 0,
    USER_ADAPT_ANC_QUIET,
	USER_ADAPT_ANC_LOWER,
    USER_ADAPT_ANC_MIDDLE,
	USER_ADAPT_ANC_STRONG,
} USER_ADAPT_ANC;

typedef enum {
	USER_FIR_ANC_INVALID = 0,
    USER_FIR_ANC_START,
	USER_FIR_ANC_TONE_STOP,
    USER_FIR_ANC_TONE_RESUME,
} USER_FIR_ANC;

static const char * const audio_anc_mode_str[] =
{
    "[ANC_ENVIRONMENT_OFF]",
    "[ANC_ENVIRONMENT_STRONG]",
    "[ANC_ENVIRONMENT_THROUGH]",
    "[ANC_ENVIRONMENT_NORMAL]",
    "[ANC_ENVIRONMENT_WEAK]",
    "[ANC_ENVIRONMENT_QUITE]",
};

AUDIO_ANC_T audio_anc_data = {0};
static void audio_anc_fir_open_process(void);

static const char *audio_anc_modestr_play(uint8_t mode)
{
    const char *str = NULL;
    mode = mode & 0x0f;

    if (mode < USER_ARRAY_SIZE(audio_anc_mode_str)) {
        str = audio_anc_mode_str[mode];
    } else {
        str = "[UNKNOWN]";
    }

    return str;
}

static void audio_anc_mode_switch_tone_play(uint8_t mode)
{
    if (TWS_SLAVE_ROLE == bt_get_tws_role()) {
        ANC_TRACE(0, "[%s] slave", __func__);
        return;
    }

    switch (mode) {
        case USER_ANC_MODE_OFF:
        case USER_ANC_MODE_THROUGH:
            ux_tone_anc_process(false);
            break;

        case USER_ANC_MODE_STRONG:
        case USER_ANC_MODE_NORMAL:
        case USER_ANC_MODE_WEAK:
        case USER_ANC_MODE_QUITE:
            ux_tone_anc_process(true);
            break;

        default:
            break;
    }
}

static void audio_anc_get_status(void)
{
#ifdef AUDIO_ANC_BOX
    if (audio_get_app_wear_check()) {
        audio_anc_data.anc_local_status = ux_get_ear_wear_local_state();
        audio_anc_data.anc_peer_status = ux_get_ear_wear_peer_state();
    } else {
        audio_anc_data.anc_local_status = !ux_get_ear_inbox_local_state();
        audio_anc_data.anc_peer_status = !ux_get_ear_inbox_peer_state();
    }
#else
    audio_anc_data.anc_local_status = ux_get_ear_wear_local_state();
    audio_anc_data.anc_peer_status = ux_get_ear_wear_peer_state();
#endif
}

static void audio_anc_set_memory_mode(bool local, bool peer, uint8_t anc_mode)
{
    if (local != peer) {
        app_user_nv_set_audio_cfg(APP_AUDIO_ANC_MODE_SINGLE, &anc_mode, 1);
        audio_anc_data.cur_mem_single_mode = anc_mode;
    } else {
        app_user_nv_set_audio_cfg(APP_AUDIO_ANC_MODE_DOUBLE, &anc_mode, 1);
        audio_anc_data.cur_mem_double_mode = anc_mode;
    }
}

static void audio_anc_save_mode_by_key_to_slave(bool local, bool peer, uint8_t anc_mode)
{
    audio_anc_data.fir_delay_status = USER_FIR_ANC_INVALID;
    audio_anc_data.fir_test_set_anc = false;
    user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
    audio_anc_set_memory_mode(local, peer, anc_mode);
}

static void audio_anc_tws_sync_send(uint8_t *p_buff, uint16_t length)
{
#ifndef USER_STEREO_CFG
    user_tws_msg_send(TWS_MSG_ANC, length, p_buff);
#endif
}

static bool audio_anc_fir_both_is_wear_on(void)
{
    if (ux_get_ear_wear_local_state() && ux_get_ear_wear_peer_state()) {
        return true;
    }
    return false;
}

static uint8_t audio_anc_get_mode(uint8_t status)
{
    uint8_t mode = USER_ANC_MODE_OFF;

    if (audio_anc_data.anc_local_status == false && audio_anc_data.anc_peer_status == false && status) {
        mode = USER_ANC_MODE_OFF;
    } else if (audio_anc_data.anc_local_status != audio_anc_data.anc_peer_status) {
        mode = audio_anc_data.cur_mem_single_mode;
    } else {
        mode = audio_anc_data.cur_mem_double_mode;
    }

    return mode;
}

static void audio_anc_to_app(uint8_t mode)
{
    //添加上传APP的接口
    iot_app_update_anc_mode_to_app(mode);
}

static void audio_anc_update_mode_to_app_process(void)
{
    audio_anc_get_status();
    audio_anc_to_app(audio_anc_get_mode(true));   
}

static void audio_anc_switch_by_wear(void)
{
    uint8_t send_buff[4] = {0};
    uint8_t mode = 0;

    if (TWS_SLAVE_ROLE == bt_get_tws_role() && bt_get_ibrt_tws_link_connected()) {
        send_buff[0] = USER_ANC_SYNC_WEAR;
        audio_anc_tws_sync_send(send_buff, 1);
        user_timer_ctrl_stop((uint32_t)audio_anc_update_mode_to_app_process);
        user_timer_ctrl_start(1200, (uint32_t)audio_anc_update_mode_to_app_process, 0, 0, 0);
        return;
    }

    user_timer_ctrl_stop((uint32_t)audio_anc_update_mode_to_app_process);
    user_timer_ctrl_start(300, (uint32_t)audio_anc_update_mode_to_app_process, 0, 0, 0);
    user_timer_ctrl_stop((uint32_t)audio_anc_switch);
    audio_anc_get_status();
    mode = audio_anc_get_mode(true);
    audio_anc_data.fir_test_set_anc = false;
#ifdef VOICE_ASSIST_FF_FIR_LMS
    if (audio_anc_fir_both_is_wear_on() && mode == USER_ANC_MODE_STRONG) {
        mode = USER_ANC_MODE_FIR;
    }
#endif
    audio_anc_switch_handler(mode, true);
}

static void audio_anc_switch_by_key_set_mode(void)
{
    switch (audio_anc_get_mode(true)) {
        case USER_ANC_MODE_OFF:
            if (audio_anc_data.anc_key_switch_type == USER_ANC_KEY_OFF_THROUGH) {
                audio_anc_data.cur_set_mode = USER_ANC_MODE_THROUGH;
            } else {
                audio_anc_data.cur_set_mode = audio_anc_data.anc_on_level;
            }
            break;
        case USER_ANC_MODE_THROUGH:
            if (audio_anc_data.anc_key_switch_type == USER_ANC_KEY_ON_THROUGH) {
                audio_anc_data.cur_set_mode = audio_anc_data.anc_on_level;
            } else {
                audio_anc_data.cur_set_mode = USER_ANC_MODE_OFF;
            }
            break;
        case USER_ANC_MODE_STRONG:
        case USER_ANC_MODE_NORMAL:
        case USER_ANC_MODE_WEAK:
        case USER_ANC_MODE_QUITE:
            if (audio_anc_data.anc_key_switch_type == USER_ANC_KEY_OFF_ON) {
                audio_anc_data.cur_set_mode = USER_ANC_MODE_OFF;
            } else {
                audio_anc_data.cur_set_mode = USER_ANC_MODE_THROUGH;
            }
            break;
    }
}

static void audio_anc_switch_by_key(void)
{
    uint8_t send_buff[4] = {0};
    if (TWS_SLAVE_ROLE == bt_get_tws_role() && bt_get_ibrt_tws_link_connected()) {
        send_buff[0] = USER_ANC_SYNC_KEY;
        audio_anc_tws_sync_send(send_buff, 1);
        return;
    }

    audio_anc_data.fir_delay_status = USER_FIR_ANC_INVALID;
    user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
    audio_anc_get_status();
    audio_anc_switch_by_key_set_mode();
    audio_anc_data.is_anc_tone = true;
    audio_anc_tone_set_end();
    if (bt_get_ibrt_tws_link_connected()) {
        send_buff[0] = USER_ANC_SYNC_MODE;
        send_buff[1] = audio_anc_data.anc_local_status;
        send_buff[2] = audio_anc_data.anc_peer_status;
        send_buff[3] = audio_anc_data.cur_set_mode;
        audio_anc_tws_sync_send(send_buff, 4);
    }
    audio_anc_set_memory_mode(audio_anc_data.anc_local_status, audio_anc_data.anc_peer_status, audio_anc_data.cur_set_mode);
    audio_anc_data.fir_test_set_anc = false;
}

static void audio_anc_switch_by_app(void)
{
    uint8_t send_buff[4] = {0};

    if (TWS_SLAVE_ROLE == bt_get_tws_role() && bt_get_ibrt_tws_link_connected()) {
        ANC_TRACE(0, "[%s] slave", __func__);
        return;
    }
    
    audio_anc_data.fir_delay_status = USER_FIR_ANC_INVALID;
    user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
    audio_anc_get_status();
    audio_anc_set_memory_mode(audio_anc_data.anc_local_status, audio_anc_data.anc_peer_status, audio_anc_data.cur_set_mode);
    if (bt_get_ibrt_tws_link_connected()) {
        send_buff[0] = USER_ANC_SYNC_MODE;
        send_buff[1] = audio_anc_data.anc_local_status;
        send_buff[2] = audio_anc_data.anc_peer_status;
        send_buff[3] = audio_anc_data.cur_set_mode;
        audio_anc_tws_sync_send(send_buff, 4);
    }

    if (audio_anc_data.anc_local_status == false && audio_anc_data.anc_peer_status == false) {
        audio_anc_to_app(audio_anc_data.cur_set_mode);
    } else {
        audio_anc_data.is_anc_tone = true;
        audio_anc_tone_set_end();
        audio_anc_data.fir_test_set_anc = false;
    }
}

static void audio_anc_fir_open_process(void)
{
    adapter_audio_fir_anc_open();
}

static bool audio_anc_fir_cfg_is_exit(void)
{
    //添加fir参数是否存在接口
#ifdef VOICE_ASSIST_FF_FIR_LMS
    return app_user_nv_get_audio_cfg(APP_AUDIO_FIR, NULL, 0);
#else
    return 0;
#endif
}

static void audio_anc_fir_test_fail_sync_send_handle(bool status)
{
    if (audio_anc_data.fir_fail_send == false) {
        audio_anc_data.fir_test_set_anc = status;
        adapter_audio_fir_anc_close();
        audio_anc_switch_handler(USER_ANC_MODE_STRONG, false);
#ifdef MASS_DATA_DOT_ENABLED
        mass_data_fir_delect_dot(false);
#endif
    } else {
        audio_anc_data.fir_fail_send = false;
    }
}

static USER_ANC_MODE_T audio_anc_mode_converted_from_app(uint8_t app_noise)
{
    switch (app_noise)
    {
        case IOT_APP_NOISE_STRONG:      return USER_ANC_MODE_STRONG;
        case IOT_APP_NOISE_NORMAL:      return USER_ANC_MODE_NORMAL;
        case IOT_APP_NOISE_WEAK:        return USER_ANC_MODE_WEAK;
        case IOT_APP_NOISE_ADAPT:       return USER_ANC_MODE_QUITE;
        case IOT_APP_NOISE_OFF:         return USER_ANC_MODE_OFF;
        case IOT_APP_NOISE_THROUGH:     return USER_ANC_MODE_THROUGH;
        default:
            break;
    }

    return USER_ANC_MODE_OFF;
}

static uint8_t audio_anc_key_converted_from_app(uint8_t key_status)
{
    switch (key_status) {
        case WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION:       return USER_ANC_KEY_NORMAL;
        case WEARSDK_OFF_NOISE_REDUCTION:                   return USER_ANC_KEY_OFF_ON;
        case WEARSDK_PASSTHROUGH_OFF:                       return USER_ANC_KEY_OFF_THROUGH;
        case WEARSDK_PASSTHROUGH_NOISE_REDUCTION:           return USER_ANC_KEY_ON_THROUGH;
        default:
            break;
    }

    return USER_ANC_KEY_ON_THROUGH;
}

static void audio_anc_tone_switch(uint16_t app_time)
{
    user_timer_ctrl_stop((uint32_t)audio_anc_switch_handler);
    user_timer_ctrl_start(500, (uint32_t)audio_anc_switch_handler, audio_anc_data.cur_set_mode, true, 0);
    user_timer_ctrl_stop((uint32_t)audio_anc_update_mode_to_app_process);
    user_timer_ctrl_start(app_time, (uint32_t)audio_anc_update_mode_to_app_process, 0, 0, 0);
}

uint8_t audio_anc_mode_converted_to_app(uint8_t anc_mode)
{
    switch (anc_mode)
    {
        case USER_ANC_MODE_STRONG:      return IOT_APP_NOISE_STRONG;
        case USER_ANC_MODE_NORMAL:      return IOT_APP_NOISE_NORMAL;
        case USER_ANC_MODE_WEAK:        return IOT_APP_NOISE_WEAK;
        case USER_ANC_MODE_QUITE:       return IOT_APP_NOISE_ADAPT;
        case USER_ANC_MODE_OFF:         return IOT_APP_NOISE_OFF;
        case USER_ANC_MODE_THROUGH:     return IOT_APP_NOISE_THROUGH;
        default:
            break;
    }

    return IOT_APP_NOISE_OFF;
}

void audio_anc_mode_print_log(void)
{
    ANC_TRACE(2,"memory anc mode single:%s double:%s\n",
               audio_anc_modestr_play(audio_anc_data.cur_mem_single_mode),
               audio_anc_modestr_play(audio_anc_data.cur_mem_double_mode));
    if (audio_anc_data.cur_set_mode == USER_ANC_MODE_QUITE) {
        ANC_TRACE(1,"Adatpcurancmode:[ANC_ENVIRONMENT_QUITE]%s\n", audio_anc_modestr_play(adapter_audio_get_anc_use_mode()));
    } else {
        ANC_TRACE(1,"curancmode:%s\n", audio_anc_modestr_play(adapter_audio_get_anc_use_mode()));
    }
}

void audio_anc_set_anc_key_type(uint8_t type)
{
    if (type == WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION || type == WEARSDK_OFF_NOISE_REDUCTION
     || type == WEARSDK_PASSTHROUGH_OFF || type == WEARSDK_PASSTHROUGH_NOISE_REDUCTION) {
        app_user_nv_set_audio_cfg(APP_AUDIO_ANC_LIST, &type, 1);
        audio_anc_data.anc_key_switch_type = audio_anc_key_converted_from_app(type);
     }
}

void audio_anc_switch_handler(uint8_t mode, bool is_sync)
{
    ANC_TRACE(2, "[%s] tws:%d", __func__, bt_get_ibrt_tws_link_connected());
    if (bt_get_ibrt_tws_link_connected() && TWS_SLAVE_ROLE != bt_get_tws_role() && is_sync) {
        adapter_audio_anc_sync_mode(mode);
    }
    adapter_audio_anc_switch_locally(mode);
}

void audio_anc_tone_play_start(void)
{
    uint8_t send_buff[2] = {0};

    if (audio_anc_data.is_anc_tone) {
        audio_anc_data.is_anc_tone = false;
        if (bt_get_ibrt_tws_link_connected() && (TWS_MASTER_ROLE == bt_get_tws_role()) && bt_get_ibrt_is_role_switch_on()) {  
            send_buff[0] = USER_ANC_SYNC_ROLE_SWITCH;
            send_buff[1] = audio_anc_data.cur_set_mode;
            audio_anc_tws_sync_send(send_buff, 2);
        } else {
            audio_anc_tone_switch(200);
        }
    }
}

void audio_anc_tone_set_end(void)
{
    audio_anc_mode_switch_tone_play(audio_anc_data.cur_set_mode);
}

void audio_anc_tws_sync_process(uint8_t* p_buff, uint16_t length)
{
    uint8_t receive_data[4] = {0};

    memcpy(receive_data, p_buff, length);
    ANC_TRACE(2, "[%s] sync type:%d", __func__, receive_data[0]);
    switch (receive_data[0]) {
        case USER_ANC_SYNC_WEAR:
            audio_anc_switch_by_wear();
            break;
        case USER_ANC_SYNC_KEY:
            audio_anc_switch_by_key();
            break;
        case USER_ANC_SYNC_MODE:
            audio_anc_save_mode_by_key_to_slave(receive_data[1], receive_data[2], receive_data[3]);
            break;
        case USER_ANC_SYNC_FIR:
            audio_anc_fir_test_fail_sync_send_handle(receive_data[1]);
            break;
        case USER_ANC_SYNC_ROLE_SWITCH:
            audio_anc_data.cur_set_mode = receive_data[1];
            audio_anc_tone_switch(500);
            break;
        default:
            break;
    }
}

void audio_anc_switch(uint8_t type)
{
    ANC_TRACE(2, "[%s] type:%d", __func__, type);
    switch (type) {
        case USER_ANC_SWITCH_WEAR:
            audio_anc_switch_by_wear();
            break;
        case USER_ANC_SWITCH_KEY:
            audio_anc_switch_by_key();
            break;
        case USER_ANC_SWITCH_APP:
            audio_anc_switch_by_app();
            break;
        default:
            break;
    }
}

void audio_anc_wear_box(bool is_wear)
{
#ifdef AUDIO_ANC_BOX
    if (audio_get_app_wear_check() != is_wear) {
        ANC_TRACE(1, "[%s] not the same", __func__);
        return;
    }
#endif

    ANC_TRACE(1, "[%s] switch", __func__);
    user_timer_ctrl_stop((uint32_t)audio_anc_switch);
    user_timer_ctrl_start(200, (uint32_t)audio_anc_switch, USER_ANC_SWITCH_WEAR, 0, 0);
}

void audio_anc_tws_connect_sync_mode(void)
{
    if (bt_get_ibrt_tws_link_connected() && TWS_SLAVE_ROLE != bt_get_tws_role()) {
        user_timer_ctrl_stop((uint32_t)audio_anc_switch_by_wear);
        user_timer_ctrl_start(200, (uint32_t)audio_anc_switch_by_wear, 0, 0, 0);
    }
}

// 环境自适应
void audio_anc_adapt_set_mode_handler(uint8_t mode)
{
    switch (mode) {
        case USER_ADAPT_ANC_STRONG:
            mode = USER_ANC_MODE_STRONG;
            break;
        case USER_ADAPT_ANC_MIDDLE:
            mode = USER_ANC_MODE_NORMAL;
            break;
        case USER_ADAPT_ANC_LOWER:
        case USER_ADAPT_ANC_QUIET:
            mode = USER_ANC_MODE_WEAK;
            break;
        default:
            break;
    }

    if (audio_anc_data.old_adapt_mode != mode) {
        if (TWS_SLAVE_ROLE != bt_get_tws_role()) {
            audio_anc_data.old_adapt_mode = mode;
            audio_anc_switch_handler(mode, true);
        } else {
            audio_anc_data.old_adapt_mode = 0xff;    //从耳不记录，以主耳风噪为准
        }
    }
}

void audio_anc_adapt_mode_default(bool onoff)
{
    audio_anc_data.old_adapt_mode = USER_ANC_MODE_NORMAL;
    if (onoff) {
        audio_anc_switch_handler(audio_anc_data.old_adapt_mode, true);
    }
}

bool audio_anc_adapt_onoff_process(uint8_t mode)
{
    if (mode == USER_ANC_MODE_OFF) {
        adapter_audio_noise_anc_close();
        return false;
    }

    if (audio_anc_data.cur_set_mode == USER_ANC_MODE_QUITE) {
        if (adapter_audio_noise_anc_open()) {
            return true;
        }
    } else {
        adapter_audio_noise_anc_close();
    }

    return false;
}

void audio_anc_set_adapt_onoff(bool onoff)
{
    audio_anc_data.adapt_onoff = onoff;
}

bool audio_anc_get_adapt_onoff(void)
{
    return audio_anc_data.adapt_onoff;
}

//FIR自适应
void audio_anc_fir_set_test_anc(bool status)
{
    audio_anc_data.fir_test_set_anc = status;
}

void audio_anc_fir_stop_delay(uint8_t aud_id)
{
    if (ux_tone_is_ear_or_connect(aud_id) && audio_anc_data.fir_delay_status == USER_FIR_ANC_START) {
        audio_anc_data.fir_delay_status = USER_FIR_ANC_TONE_STOP;
        user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
    }
}

void audio_anc_fir_tone_resume_delay(void)
{
    if (audio_anc_data.fir_delay_status == USER_FIR_ANC_TONE_STOP) {
        audio_anc_data.fir_delay_status = USER_FIR_ANC_TONE_RESUME;
        user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
        user_timer_ctrl_start(300, (uint32_t)audio_anc_fir_open_process, 0, 0, 0);
        audio_anc_data.fir_fail_send = false;
    }
}

bool audio_anc_fir_process(uint8_t anc_mode)
{
    bool is_sucess = false;

    if (audio_anc_fir_both_is_wear_on() && anc_mode == USER_ANC_MODE_FIR) {
        if (adapter_audio_get_anc_use_mode() != USER_ANC_MODE_OFF) {
            audio_anc_switch_handler(USER_ANC_MODE_OFF, false);
        }
        user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
        user_timer_ctrl_start(1200, (uint32_t)audio_anc_fir_open_process, 0, 0, 0);
        audio_anc_data.fir_fail_send = false;
        audio_anc_data.fir_delay_status = USER_FIR_ANC_START;
        is_sucess = true;
    } else {
        if(adapter_audio_fir_is_runing() && ((audio_anc_data.fir_test_set_anc == false) || !audio_anc_fir_both_is_wear_on())){
            adapter_audio_fir_anc_close();
        } else if (audio_anc_data.fir_delay_status == USER_FIR_ANC_START && !audio_anc_fir_both_is_wear_on()) {
            audio_anc_data.fir_delay_status = USER_FIR_ANC_INVALID;
            user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);   
        }
    }

    return is_sucess;
}

void audio_anc_strong_fir_set_cfg(uint8_t anc_mode)
{
    if (audio_anc_fir_both_is_wear_on() && anc_mode == USER_ANC_MODE_STRONG &&
        audio_anc_fir_cfg_is_exit() && !adapter_audio_fir_is_runing()) {
        adapter_audio_fir_set_cfg();
    }
}

void audio_anc_fir_test_fail_sync_send(void)
{
    uint8_t send_buff[2] = {0};

    audio_anc_data.fir_test_set_anc = false;
    audio_anc_data.fir_fail_send = true;
    send_buff[0] = USER_ANC_SYNC_FIR;
    send_buff[1] = audio_anc_data.fir_test_set_anc;
    audio_anc_tws_sync_send(send_buff, 2);
    ANC_TRACE(0, "nt_audio_data_fir_data_fail");
#ifdef MASS_DATA_DOT_ENABLED
    mass_data_fir_delect_dot(false);
#endif
}

bool audio_anc_switch_mode_impl_handle(uint8_t *mode)
{
    audio_anc_get_status(); 
    audio_anc_data.cur_set_mode = audio_anc_get_mode(true);
    if (audio_anc_data.anc_local_status == false && audio_anc_data.is_factory_test == false) {
        ANC_TRACE(1, "[%s] ear off", __func__);
        *mode = USER_ANC_MODE_OFF;
    } else if (audio_anc_data.is_factory_test) {
        // audio_anc_data.is_factory_test = false;
        ANC_TRACE(1, "[%s] cur_men_factory_mode %d", __func__, audio_anc_data.cur_men_factory_mode);
        *mode = audio_anc_data.cur_men_factory_mode;
        return false;
    }
#ifdef APS_ENABLE
    if (aps_anc_is_start && (*mode != USER_ANC_MODE_OFF)) {
        ANC_TRACE(1, "[%s] aps is testing", __func__);
        return true;
    }
#endif

    if (audio_anc_adapt_onoff_process(*mode)) {
        return true;
    }
    if (audio_anc_fir_process(*mode)) {
        return true;
    }

    return false;
}

void audio_anc_check_ear_process(uint8_t status)
{
#ifdef AUDIO_ANC_BOX
    if (audio_get_app_wear_check() != status) {
        audio_anc_switch(USER_ANC_SWITCH_WEAR);
    }
#endif
}

uint8_t audio_anc_get_mode_to_app(void)
{
    return audio_anc_mode_converted_to_app(audio_anc_data.cur_set_mode);
}

void audio_anc_app_set_process(uint8_t app_noise)
{
    uint8_t anc_mode = audio_anc_mode_converted_from_app(app_noise);

#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    if (app_noise != audio_anc_mode_converted_to_app(audio_anc_get_mode(false))) {
        if (app_noise >= IOT_APP_NOISE_STRONG && app_noise <= IOT_APP_NOISE_ADAPT) {
            app_user_nv_set_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, &app_noise, 1);
            audio_anc_data.anc_on_level = anc_mode;
        }
        audio_anc_data.cur_set_mode = anc_mode;
        audio_anc_switch(USER_ANC_SWITCH_APP);
    } else {
        audio_anc_data.cur_set_mode = anc_mode;
        audio_anc_to_app(anc_mode);
    }
}

void audio_anc_cfg_init(void)
{
    audio_anc_data.cur_mem_single_mode = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_MODE_SINGLE, NULL ,0);
    audio_anc_data.cur_mem_double_mode = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_MODE_DOUBLE, NULL ,0); 
    audio_anc_data.cur_set_mode = USER_ANC_MODE_OFF;
#ifndef PRODUCT_LAVA
    audio_anc_data.anc_on_level = audio_anc_mode_converted_from_app(app_user_nv_get_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, NULL ,0));
    audio_anc_data.anc_key_switch_type = audio_anc_key_converted_from_app(app_user_nv_get_audio_cfg(APP_AUDIO_ANC_LIST, NULL ,0));
#else
    audio_anc_data.anc_on_level = USER_ANC_MODE_STRONG;
    audio_anc_data.anc_key_switch_type = USER_ANC_KEY_OFF_ON;
#endif    
}

void audio_anc_factory_test(USER_ANC_MODE_T mode)
{
    audio_anc_data.is_factory_test = true;
    audio_anc_data.cur_men_factory_mode = mode;
    audio_anc_switch_handler(mode, false);
}

USER_ANC_MODE_T audio_anc_get_factory_test(void)
{
    return (USER_ANC_MODE_T)adapter_audio_get_anc_use_mode();
}

void audio_anc_close_anc_for_app(uint8_t is_sync)
{
    audio_anc_switch_handler(USER_ANC_MODE_OFF, is_sync);
}

void audio_anc_resume_anc_for_app(uint8_t is_sync)
{
    audio_anc_switch_handler(audio_anc_data.cur_set_mode, is_sync);
}

#ifdef APS_ENABLE
void audio_anc_set_aps_is_start(bool is_start)
{
    aps_anc_is_start = is_start;
}

void audio_anc_set_is_switching(bool is_switch)
{
    anc_is_switching = is_switch;
}

bool audio_anc_get_is_switching(void)
{
    return anc_is_switching;
}

void audio_anc_aps_stop_fir(void)
{
    audio_anc_data.fir_delay_status = USER_FIR_ANC_INVALID;
    user_timer_ctrl_stop((uint32_t)audio_anc_fir_open_process);
    if (adapter_audio_fir_is_runing()) {
        adapter_audio_fir_anc_close();
    }
}
#endif
#endif
#endif