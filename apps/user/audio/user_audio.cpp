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
#include "user_audio.h"
#include "user_debug.h"
#include "adapter_audio.h"
#include "audio_freq.h"
#include "tws_msg_sync.h"
#include "bt.h"
#include "ux_main.h"
#include "system.h"
#include "app_user.h"
#include "ux_tone.h"
#include "app_ble.h"
#include "ux_bt.h"
#include "adapter_audio.h"
#include "ux_app_protocol_manager.h"

#ifdef SDK_WITH_USER_PROGRAM
#include "example.h"
#include "a2dp_decoder.h"
#endif

#if defined(SPEECH_TX_THIRDPARTY_SNDP)
#include "Soundplus_adapter.h"
#include "audio_anc.h"
#endif

#ifdef A2DP_LDAC_ON
#include "tws_msg_sync.h"
#endif

#include "ux_sdk_adapt.h"
#include "ux_key.h"
#include "ux_wear.h"
#include "app_bt.h"
#include "hal_bootmode.h"
#include "app_ui_api.h"
#include "app_ui_evt.h"
#include "ux_app_protocol_manager.h"

#define USER_AUDIO_BUFF_SBC_44P1K_SIZE_NORMAL       (128*5*2*2*2)
#define USER_AUDIO_BUFF_SBC_48K_SIZE_NORMAL         (128*6*2*2*2)
#define USER_AUDIO_BUFF_SBC_SIZE_GAME               (128*2*2*2*2)

#define USER_AUDIO_BUFF_AAC_SIZE                    (1024*2*2*2)
#define USER_AUDIO_BUFF_SIZE_192K_LDAC              (512*4*2*2*2)
#define USER_AUDIO_BUFF_SIZE_96K_LDAC               (256*4*2*2*2)
#define USER_AUDIO_BUFF_SIZE_48K_LDAC               (128*4*2*2*2)

#define JITTER_BUFF_TIME_MS_LATENCY_GAME_MODE       32
#define JITTER_BUFF_TIME_MS_LATENCY_SBC             38
#define JITTER_BUFF_TIME_MS_LATENCY_AAC             70
#define JITTER_BUFF_TIME_MS_LATENCY_LDAC            180

#define JITTER_BUFF_TIME_MS_NORMAL_SBC              200
#ifdef PRODUCT_PM136
#define JITTER_BUFF_TIME_MS_NORMAL_AAC              200
#else
#define JITTER_BUFF_TIME_MS_NORMAL_AAC              160
#endif
#define JITTER_BUFF_TIME_MS_NORMAL_LDAC             260

#ifdef PRODUCT_PM136
#define AUTO_PLAY_TIMEOUT                           180000
#else
#define AUTO_PLAY_TIMEOUT                           1800000
#endif
#define AUTO_PLAY_WAIT_TINE                         100
#define AUTO_PLAY_DELAY_CNT                         100
#define AUTO_PLAY_DELAY_TIME                        220
#define AUTO_PLAY_DELAY_TIME_TWS                    520

#define ABS_VOLUME_DEFAULT                          64
#define LOCAL_VOLUME_DEFAULT                        8

static factory_mic_code_e factory_mic = MIC_TEST_NORMAl;
#if defined(SPEECH_TX_THIRDPARTY_SNDP)
static SNDP_ANC_MODE_E sndp_anc_mode = SNDP_ANC_MODE_STRONG;
#endif
static bool slave_txproc_pass = false;
static bool g_is_role_switch_prepare_status = false;
static bool eq_mode_change_is_allow = false;
static bool eq_mode_change_is_allow_for_vol = false;
static AUTO_PLAY_STATUE_E next_wear_auto_play = AUTO_PLAY_INIT;
static uint8_t auto_play_delay_cnt = AUTO_PLAY_DELAY_CNT;
static uint8_t nt_game_mode_device_id = 0xff;
static bool nt_game_mode = false; // 0: normal  1:nt game latency:
static bool app_lag_mode = false;
static uint8_t open_siri_flag = 0;
static bool wear_tone_delay_play = false;   //自动播放在入耳提示音之后
static uint8_t aps_enable = 0;

static uint8_t sco_to_a2dp_mute_flag = 0;
static uint8_t mute_cnt = 0;
static uint8_t data_cnt = 0;
static bool latency_tone = true;
#if defined(SDK_WITH_USER_PROGRAM) && (defined(PRODUCT_PM136) || defined(PRODUCT_BO1165))
static bool dynamic_audio_run = false;
AUDIO_DOLBY_MODE_T current_dolby_mode = AUDIO_DOLBY_MODE_CLOSE;
static bool delay_open_dolby_flag = false;
bool ldac_switch_onging = LDAC_SWITCH_NOT_ONGOING;
static bool ear_reboot_flag = false; //APP重启耳机标志，用于限制重启断连提示音的播放
void audio_set_ldac_is_switching(bool ldac_switch);
#endif

#define AUDIO_SCO_TO_A2DP_MUTE_TIME_MS 1500

void iot_ctrl_app_set_ear_reboot_flag(bool reboot_flag)
{
    ear_reboot_flag = reboot_flag;
}

bool iot_ctrl_app_get_ear_reboot_flag(void)
{
    return ear_reboot_flag;
}

void audio_set_sco_to_a2dp_mute_flag(uint8_t flag)
{
    sco_to_a2dp_mute_flag = flag;
}

uint8_t audio_get_sco_to_a2dp_mute_flag(void)
{
    return sco_to_a2dp_mute_flag;
}

void audio_set_sco_to_a2dp_mute_cnt(uint8_t cnt)
{ 
    mute_cnt = cnt;
    TRACE(0, "audio_set_sco_to_a2dp_mute_cnt mute_cnt %d", mute_cnt);
}

static void audio_sco_to_a2dp_mute_handler(void const *param)
{
    user_timer_ctrl_stop((uint32_t)audio_sco_to_a2dp_mute_handler);
    audio_set_sco_to_a2dp_mute_flag(false);
    TRACE(0, "audio_sco_to_a2dp_mute_timer_stop...\n");
}

void audio_sco_to_a2dp_mute_timer_start(void)
{
    user_timer_ctrl_stop((uint32_t)audio_sco_to_a2dp_mute_handler);
    user_timer_ctrl_start(AUDIO_SCO_TO_A2DP_MUTE_TIME_MS, (uint32_t)audio_sco_to_a2dp_mute_handler, 0, 0, 0);
    audio_set_sco_to_a2dp_mute_flag(true);
    TRACE(0, "audio_sco_to_a2dp_mute_timer_start... %d\n",audio_get_sco_to_a2dp_mute_flag());
}

static bool audio_sco_is_role_switch_prepare_status(void)
{
    return g_is_role_switch_prepare_status;
}

static void audio_control_a2dp_play_pause(uint8_t play_status)
{
    if (play_status) {
        if (ux_tone_wear_is_playing()) {
            wear_tone_delay_play = true;
        } else {
            adapter_audio_a2dp_play();
        }
    } else {
        adapter_audio_a2dp_pause();
    }
}

static void audio_auto_play_master_process(uint8_t play_status)
{
    if (!bt_get_ibrt_conn_is_slave_for_a2dp()) {
        audio_control_a2dp_play_pause(play_status);
    } else {
#ifndef USER_STEREO_CFG
        uint8_t status[2];

        status[0] = PLAY_SYNC_TYPE_MASTER;
        status[1] = play_status;
        user_tws_msg_send(TWS_MSG_AUTO_PLAY, 2, status);
#endif
    }
}

static void audio_control_a2dp_process(uint8_t type)
{
    uint8_t status = 0;
    bool is_play = false;

    if (type) {
        status = ux_get_ear_wear_peer_state();
    } else {
        status = ux_get_ear_wear_local_state();
    }
    is_play = adapter_audio_get_media_is_play(status);

    if (is_play && (status == true) && (auto_play_delay_cnt-- != 0)) {
        user_timer_ctrl_stop((uint32_t)audio_control_a2dp_process);
        user_timer_ctrl_start(AUTO_PLAY_WAIT_TINE, (uint32_t)audio_control_a2dp_process, type, 0, 0);
        return;
    } else if (status == false) {
        wear_tone_delay_play = false;
    }
    auto_play_delay_cnt = AUTO_PLAY_DELAY_CNT;
    USER_TRACE(3,"%s,status:%d a2dp_mode:%d next:%d", __func__, status, is_play, next_wear_auto_play);
    if (status == false && is_play) {
        if (adapter_audio_get_pc_is_pause(next_wear_auto_play)) {
            USER_TRACE(1,"%s:pc is pause, not send pause", __func__);
            return;
        }
        audio_auto_play_master_process(status);
        next_wear_auto_play = AUTO_PLAY_START;
        audio_auto_play_sync_status_send();
        user_timer_ctrl_stop((uint32_t)audio_control_a2dp_resume_init);
        user_timer_ctrl_start(AUTO_PLAY_TIMEOUT, (uint32_t)audio_control_a2dp_resume_init, 0, 0, 0);
    } else if (status && !is_play) {
        if (next_wear_auto_play == AUTO_PLAY_START) {
            audio_auto_play_master_process(status);
            next_wear_auto_play = AUTO_PLAY_STOP;
            audio_auto_play_sync_status_send();
            user_timer_ctrl_stop((uint32_t)audio_control_a2dp_resume_init);
        }
    }
}

#ifdef SDK_WITH_USER_PROGRAM
extern "C" int32_t bt_sco_chain_bypass_tx_algo(uint32_t sel_ch);
void SetMicResponse(uint8_t mic)
{
    TRACE(0, "SetMicResponse mic:%d", mic);
    switch(mic)
    {
        case MIC_TEST_NORMAl://单测TALK MIC
            {
                bt_sco_chain_bypass_tx_algo(0xFF);
            }
            break;
        case MIC_TEST_TALK://单测TALK MIC
            {
                bt_sco_chain_bypass_tx_algo(0x0);
            }
            break;
        case MIC_TEST_FF://单测FF MIC
            {
                bt_sco_chain_bypass_tx_algo(0x1);
            }
            break;
        default:
            break;
    } 
}
#endif

factory_mic_code_e audio_sco_get_factory_select_mic(void)
{
    return factory_mic;
}

void audio_sco_set_factory_select_mic(factory_mic_code_e mic)
{
    factory_mic = mic;
}

void audio_sco_slave_txproc_pass(void)
{
    bool mic_bypass = true;

    slave_txproc_pass = false;
    if (audio_sco_is_role_switch_prepare_status()) {
        if (TWS_SLAVE_ROLE == bt_conn_get_ui_role()) {
            mic_bypass = false;
        } else {
            audio_sco_set_role_switch_prepare_status(false);
        }
    }

    if ((TWS_SLAVE_ROLE == bt_conn_get_ui_role()) && mic_bypass) {
        slave_txproc_pass = true;
    }
}

bool audio_sco_get_slave_pass(void)
{
    return slave_txproc_pass;
}

void audio_sco_set_role_switch_prepare_status(bool pre_role_switch)
{
   g_is_role_switch_prepare_status = pre_role_switch;
}

uint32_t audio_sco_role_switch_handler_ind(void)
{
    USER_TRACE(1, "prepare_role_switch :%d",adapter_audio_is_sco_mode());
    if(adapter_audio_is_sco_mode()){
#ifdef PROVISIONAL_SYSFREQ_BOOST
        audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
#ifndef USER_STEREO_CFG
        uint8_t prepare_role_switch = 1;
        user_tws_msg_send(TWS_MSG_ROLE_SW, 1, &prepare_role_switch);
#endif
        return 1000;
    }
    return 0;
}

void audio_sco_role_switch_sync_process(uint8_t* p_buff, uint16_t length)
{
    USER_TRACE(2,"pre_rolesw sco:%d, p_buff:%d", adapter_audio_is_sco_mode(), p_buff[0]);
    if (adapter_audio_is_sco_mode()) {
        if (NULL != p_buff && length != 0) {
            g_is_role_switch_prepare_status = true;
#ifdef PROVISIONAL_SYSFREQ_BOOST
            audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
        }
    }
}

#if defined(SPEECH_TX_THIRDPARTY_SNDP)
void audio_sco_set_sndp_anc_mode(uint8_t anc_mode)
{
    switch (anc_mode) {
        case USER_ANC_MODE_STRONG:
            sndp_anc_mode = SNDP_ANC_MODE_STRONG;
            break;
        case USER_ANC_MODE_THROUGH:
        case USER_ANC_MODE_WEAK:
            sndp_anc_mode = SNDP_ANC_MODE_TRANSPARENCYORWEAK;
            break;
#ifdef PRODUCT_NT24241
        case USER_ANC_MODE_OFF:
            sndp_anc_mode = SNDP_ANC_MODE_OFF;
            break;
        case USER_ANC_MODE_NORMAL:
            sndp_anc_mode = SNDP_ANC_MODE_MID;
            break;
#else
        case USER_ANC_MODE_OFF:
        case USER_ANC_MODE_NORMAL:
            sndp_anc_mode = SNDP_ANC_MODE_OFFORMIDDLE;
            break;
#endif
        default:
            break;
    }
}

SNDP_ANC_MODE_E audio_sco_get_sndp_anc_mode(void)
{
    return sndp_anc_mode;
}
#endif

#ifdef DIRAC_AUDIO_ENABLE
static bool dirac_enable_sta = false;
extern "C" void dirac_set_enable(bool dirac_enable);
#endif

void audio_dirac_set_enable(bool enable)
{
#ifdef DIRAC_AUDIO_ENABLE
    dirac_enable_sta = enable;
    dirac_set_enable(enable);
#endif
}

bool audio_dirac_get_enable(void)
{
#ifdef DIRAC_AUDIO_ENABLE
    return dirac_enable_sta;
#else
    return false;
#endif
}

uint32_t audio_a2dp_get_dma_size(void)
{
    uint32_t dma_size = 0;
    uint32_t code_type = adapter_audio_get_codec_type();
    uint32_t sample_rate = adapter_audio_get_sample_rate();

    switch (code_type) {
        case USER_MUSIC_FORMAT_SBC:
            if (nt_game_mode) {
                dma_size = USER_AUDIO_BUFF_SBC_SIZE_GAME;
            } else if (sample_rate == USER_SAMPRATE_44100) {
                dma_size = USER_AUDIO_BUFF_SBC_44P1K_SIZE_NORMAL;
            } else {
                dma_size = USER_AUDIO_BUFF_SBC_48K_SIZE_NORMAL;
            }
            
            break;
        case USER_MUSIC_FORMAT_AAC:
            dma_size = USER_AUDIO_BUFF_AAC_SIZE;
            break;
        case USER_MUSIC_FORMAT_LDAC:
            if (sample_rate > USER_SAMPRATE_96000) {
                dma_size = USER_AUDIO_BUFF_SIZE_192K_LDAC;
            } else if (sample_rate > USER_SAMPRATE_48000) {
                dma_size = USER_AUDIO_BUFF_SIZE_96K_LDAC;
            } else {
                dma_size = USER_AUDIO_BUFF_SIZE_48K_LDAC;
            }
            break;
        default:
            break;
    }

    return dma_size;
}

uint32_t audio_a2dp_get_latency_time(uint32_t codec_tyepe)
{
    uint32_t latency_time = 0;

    if (nt_game_mode) {
        latency_time = JITTER_BUFF_TIME_MS_LATENCY_GAME_MODE;
    } else if (app_lag_mode) {
        if (codec_tyepe == USER_MUSIC_FORMAT_SBC) {
            latency_time = JITTER_BUFF_TIME_MS_LATENCY_SBC;
        } else if (codec_tyepe == USER_MUSIC_FORMAT_AAC) {
            latency_time = JITTER_BUFF_TIME_MS_LATENCY_AAC;
        } else {
            latency_time = JITTER_BUFF_TIME_MS_LATENCY_LDAC;
        }
    } else {
        if (codec_tyepe == USER_MUSIC_FORMAT_SBC) {
            latency_time = JITTER_BUFF_TIME_MS_NORMAL_SBC;
        } else if (codec_tyepe == USER_MUSIC_FORMAT_AAC) {
            latency_time = JITTER_BUFF_TIME_MS_NORMAL_AAC;
        } else {
            latency_time = JITTER_BUFF_TIME_MS_NORMAL_LDAC;
        }
    }

    return latency_time;
}

void audio_a2dp_latency_mode_process(void)
{
    uint32_t latency_time = 0;
    uint32_t codecType = adapter_audio_get_codec_type();

    latency_time = audio_a2dp_get_latency_time(codecType);

    adapter_audio_set_jitter_buf_length(latency_time);
}

void audio_set_nt_game_mode(bool enable, uint8_t device_id)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    nt_game_mode = enable;
    if (!app_lag_mode) {
        if (nt_game_mode) {
            audio_freq_for_music_adjust_allow(0x01);
        } else {
            audio_freq_for_music_adjust_allow(0x00);
        }
    }

    USER_TRACE(0,"nt_game_mode:%d nt_game_mode_device_id:%d", nt_game_mode, device_id);

    if (nt_game_mode) {
        nt_game_mode_device_id = device_id;
        bt_set_support_steal_connection_flag(false);
        app_ble_disconnect_all();
        app_ble_data_fill_enable(USER_BLE_AUDIO, false);

        adapter_audio_dynamic_boost_switch(0);
        adapter_audio_dynamic_boost_set_level(0);      
    } else {
        nt_game_mode_device_id = 0xff;
        bt_set_support_steal_connection_flag(true);
        if (ux_bt_refresh_adv_is_allowed()) {
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
            app_ble_refresh_adv_state(BLE_ADVERTISING_INTERVAL);
#endif
        }

        if (0x01 == app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_ONOFF, NULL, 0)) {
            adapter_audio_dynamic_boost_switch(1);
            adapter_audio_dynamic_boost_set_level(audio_get_nv_dynamic_level());
        }
    }

    audio_a2dp_latency_mode_process();
}

uint8_t audio_get_nt_game_mode_device_id(void)
{
    return nt_game_mode_device_id;
}

void ux_sync_close_latency(void)
{
    if (bt_get_ibrt_tws_link_connected()) {
        ux_bt_state_tws_send_handle(NULL, SYNC_CLOSE_LATENCY);
        osDelay(50);
    }
    audio_set_latency_play_tone(false);
    audio_set_app_latency_mode(false);
    TRACE(0, "ux_sync_close_latency");
}

bool audio_get_latency_play_tone(void)
{
    return latency_tone;
}

void audio_set_latency_play_tone(bool status)
{
    latency_tone = status;
}

void audio_set_app_latency_mode(bool status)
{
    app_lag_mode = status;
    if (!nt_game_mode) {
        if (app_lag_mode) {
            user_timer_ctrl_stop((uint32_t)ux_tone_low_latency_on_play);
            user_timer_ctrl_start(200, (uint32_t)ux_tone_low_latency_on_play, 0, 0, 0);
            audio_freq_for_music_adjust_allow(0x01);
        } else {
            user_timer_ctrl_stop((uint32_t)ux_tone_low_latency_off_play);
            user_timer_ctrl_start(200, (uint32_t)ux_tone_low_latency_off_play, 0, 0, 0);
            audio_freq_for_music_adjust_allow(0x00);
        }
    }
    audio_a2dp_latency_mode_process();
}

bool audio_get_latency_mode(void)
{
    return ((true == nt_game_mode) || (true == app_lag_mode));
}

bool audio_a2dp_get_is_ldac_mode(void)
{
    return (HIRSE_CODE_LDAC == app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0));
}

#if defined(SDK_WITH_USER_PROGRAM) && (defined(PRODUCT_PM136) || defined(PRODUCT_BO1165))
uint8_t audio_a2dp_get_dynamic_audio_mode(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC, NULL, 0);
}

//动态音效参数只设置一次
void dynamic_audio_set_running(bool set_one_time)
{
    dynamic_audio_run = set_one_time;
}

bool dynamic_audio_get_running(void)
{
    return dynamic_audio_run;
}
#endif

void audio_set_eq_mode_for_vol_change(bool is_allow)
{
    eq_mode_change_is_allow_for_vol = is_allow;
}

bool audio_get_eq_mode_for_vol_change(void)
{
    return eq_mode_change_is_allow_for_vol;
}

void audio_set_eq_mode_change(bool is_allow)
{
    eq_mode_change_is_allow = is_allow;
}

bool audio_get_eq_mode_change(void)
{
    return eq_mode_change_is_allow;
}

uint8_t audio_get_nv_dynamic_level(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_LEVEL, NULL, 0);
}

uint8_t audio_get_nv_eq_mode(void)
{
    //添加EQ模式
    return app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);
}
#ifdef PRODUCT_PM136
uint8_t audio_get_nv_low_power_mode(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_LOW_POWER, NULL, 0);
}
#endif
uint8_t* audio_get_eq_iir_cfg(void)
{
    return NULL;
}

bool audio_get_app_wear_check(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_CHECK_EAR, NULL, 0);
}

#if defined(PRODUCT_PM136)
uint8_t audio_get_app_cywee_algo_check(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_CYWEE_ALGO, NULL, 0);
}

uint8_t audio_get_app_call_increase_check(void)
{
    return app_user_nv_get_audio_cfg(APP_CALL_INCREASE, NULL, 0);
}

#endif

void audio_auto_play_sync_status_send(void)
{
#ifndef USER_STEREO_CFG
    uint8_t status[2];

    status[0] = PLAY_SYNC_TYPE_STATUS;
    status[1] = next_wear_auto_play;
    user_tws_msg_send(TWS_MSG_AUTO_PLAY, 2, status);
#endif
}

void audio_auto_play_sync_process(uint8_t* p_buff, uint16_t length)
{
    if (PLAY_SYNC_TYPE_STATUS == p_buff[0]) {
        next_wear_auto_play = (AUTO_PLAY_STATUE_E)p_buff[1];
        if (AUTO_PLAY_START == next_wear_auto_play) {
            user_timer_ctrl_stop((uint32_t)audio_control_a2dp_resume_init);
            user_timer_ctrl_start(AUTO_PLAY_TIMEOUT, (uint32_t)audio_control_a2dp_resume_init, 0, 0, 0);
        } else {
            user_timer_ctrl_stop((uint32_t)audio_control_a2dp_resume_init);
        }
    } else if (PLAY_SYNC_TYPE_MASTER == p_buff[0]) {
        audio_control_a2dp_play_pause(p_buff[1]);
    }
}

void audio_control_a2dp_resume_init(void)
{
    next_wear_auto_play = AUTO_PLAY_INIT;
    audio_auto_play_sync_status_send();
}

void audio_control_a2dp_status(uint8_t type)
{
    #if defined(PRODUCT_PM136)
        return;//0119倍思要求关闭佩戴检测自动播放和暂停音乐
    #endif 
    if (false == bt_get_bt_connect_status()) {
        USER_TRACE(1, "[%s] is not connected", __func__);
        return; 
    }
    if (false == audio_get_app_wear_check()) {
        USER_TRACE(1, "[%s] is not turned on", __func__);
        return;
    }
    if (type) { //peer
        if (TWS_MASTER_ROLE == bt_get_tws_role() && bt_get_ibrt_tws_link_connected()) {
            user_timer_ctrl_stop((uint32_t)audio_control_a2dp_process);
            if (ux_tone_wear_status_is_played()) {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME, (uint32_t)audio_control_a2dp_process, type, 0, 0);
            } else {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME_TWS, (uint32_t)audio_control_a2dp_process, type, 0, 0);
            }
        }
    } else {
        if (TWS_SLAVE_ROLE != bt_get_tws_role()) {
            user_timer_ctrl_stop((uint32_t)audio_control_a2dp_process);
            if (bt_get_ibrt_tws_link_connected() && !ux_tone_wear_status_is_played()) {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME_TWS, (uint32_t)audio_control_a2dp_process, type, 0, 0);   
            } else {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME, (uint32_t)audio_control_a2dp_process, type, 0, 0);
            }
        }
    }  
}

void audio_control_wear_tone_resume_play(void)
{
    if (true == wear_tone_delay_play) {
        wear_tone_delay_play = false;
        audio_auto_play_master_process(true);
    }
}

void audio_control_pc_sync_play_status(bool is_play)
{
    if (TWS_SLAVE_ROLE != bt_get_tws_role() && adapter_audio_get_is_device()) {
        if (is_play && AUTO_PLAY_START == next_wear_auto_play) {
            next_wear_auto_play = AUTO_PLAY_STOP;
            audio_auto_play_sync_status_send();
        } else if (!is_play && AUTO_PLAY_STOP == next_wear_auto_play) {
            next_wear_auto_play = AUTO_PLAY_INIT;
            audio_auto_play_sync_status_send();
        }
    }
}

void audio_dynamic_level_set_process(uint8_t onoff, uint8_t level)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    USER_TRACE(3,"[%s] switch:0x%x level:0x%x", __func__, onoff, level);
    app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_ONOFF, &onoff, 1);
    app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_LEVEL, &level, 1);

    if (0x01 == onoff) {
        adapter_audio_dynamic_boost_switch(1);
        adapter_audio_dynamic_boost_set_level(level);
        audio_freq_for_music_adjust_allow(0x01);
    } else {
        adapter_audio_dynamic_boost_switch(0);
        adapter_audio_dynamic_boost_set_level(0);
        audio_freq_for_music_adjust_allow(0x00);
    }
}

static uint8_t cur_spatial_device_id = 0;
void audio_set_cur_spatial_device_id(uint8_t id)
{
    cur_spatial_device_id = id;
}

uint8_t audio_get_cur_spatial_device_id(void)
{
    return cur_spatial_device_id;
}

uint8_t audio_get_spatial_audio_is_match(uint8_t id)
{
    uint8_t dev_id = audio_get_spatial_audio_device();  // 10 01 11
    uint8_t match_id = (dev_id & 0x0F) >> 1;

    USER_TRACE(0, "[%s] id = %d, dev_id = %d, match_id = %d\n", __func__, id, dev_id, match_id);

    if (id == match_id)
    {
        USER_TRACE(0, "spatial_3d phone device id match! id = %d\n", id);
        return 1;
    }
    else
    {
        USER_TRACE(0, "spatial_3d no device id match!\n");
        return 0;
    }
}

void audio_virtual_surround_set_process(uint8_t onoff)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    if (audio_get_spatial_audio_is_support() && audio_get_spatial_audio_is_match(audio_get_cur_spatial_device_id())) {
        USER_TRACE(0,"[%s] spatial_3d use phone 3d", __func__);
        if (onoff) {
            bt_hfp_send_at_cmd("AT+XNTSF=5,1\r");
        } else {
            bt_hfp_send_at_cmd("AT+XNTSF=5,0\r");
        }
    } else {
        USER_TRACE(0,"[%s] spatial_3d use ear 3d", __func__);
        audio_freq_for_music_adjust_allow(onoff);
        adapter_audio_set_virtual_status(onoff);
        adapter_audio_set_surround_onoff(onoff);
    }
    app_user_nv_set_audio_cfg(APP_AUDIO_VIRTUAL, &onoff, 1);
}

/*
初始化，动态音效参数的运行设置为false
*/
void audio_sound_algorithms_init(void)
{
    uint8_t virtual_onoff = app_user_nv_get_audio_cfg(APP_AUDIO_VIRTUAL, NULL, 0);
    uint8_t dynamic_onoff = app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_ONOFF, NULL, 0);

#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    // soundpeats开机恢复为之前的dolby模式
    AUDIO_DOLBY_MODE_T nv_dobly_mode = (AUDIO_DOLBY_MODE_T)app_user_nv_get_audio_cfg(APP_AUDIO_DOLBY, NULL, 0);
    APP_LOG_DBG(0, "audio_sound_algorithms_init: restore dolby mode %d", nv_dobly_mode);

#if !defined(PRODUCT_PM136)
    if (nv_dobly_mode >= AUDIO_DOLBY_MODE_CLOSE && nv_dobly_mode <= AUDIO_DOLBY_MODE_MOVIE)
    {
        audio_set_dolby_mode(nv_dobly_mode);
    }
    else
    {
        APP_LOG_DBG(0, "audio_sound_algorithms_init: invalid dolby mode, set to CLOSE");
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
#endif
#endif
#if defined(PRODUCT_PM136)
    if (audio_a2dp_get_is_ldac_mode()) {
        if (audio_a2dp_get_dynamic_audio_mode() == AUDIO_DYNAMIC_MODE_BALANCE) {
            audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BASS);
        }
    }
#endif
    dynamic_audio_set_running(false);

#ifdef PRODUCT_NT24232
    if (0 == audio_get_nv_eq_mode() || 6 == audio_get_nv_eq_mode()) {
        audio_dirac_set_enable(1);
    } else {
        audio_dirac_set_enable(0);
    }
#endif
    if (audio_get_spatial_audio_is_support() && audio_get_spatial_audio_is_match(audio_get_cur_spatial_device_id())) {
        USER_TRACE(0,"[%s] spatial_3d phone 3d", __func__);
    } else {
        USER_TRACE(0,"[%s] spatial_3d ear 3d", __func__);
        adapter_audio_set_virtual_status(virtual_onoff);
        adapter_audio_set_surround_onoff(virtual_onoff);
    }

    adapter_audio_update_eq_cfg();
    adapter_audio_dynamic_boost_switch(dynamic_onoff);
    if (0x01 == dynamic_onoff) {
        adapter_audio_dynamic_boost_set_level(audio_get_nv_dynamic_level());
    } else {
        adapter_audio_dynamic_boost_set_level(0);
    }
}

#ifdef AGING_TEST
bool at_ctrl_audio = false;
static void set_at_ctrl_audio_status(bool enable);
static bool get_at_ctrl_audio_status(void);

static void set_at_ctrl_audio_status(bool enable)
{
    at_ctrl_audio = enable;
}

static bool get_at_ctrl_audio_status(void)
{
    return at_ctrl_audio;
}

void at_audio_status_ctrl(bool enable)
{
    set_at_ctrl_audio_status(enable);
}
#endif

void audio_mute_process(uint8_t *buf, uint32_t len, uint8_t type)
{
    bool is_mute = false;

    switch (type) {
        case MUTE_TYPE_MUSIC:
            if (ux_get_ear_inbox_local_state()
#ifdef PRODUCT_PM136
            && (ux_get_in_box() == true)
#endif
            ) {
                USER_TRACE(0,"music mute....................");
                is_mute = true;
            }
            if(audio_get_sco_to_a2dp_mute_flag()) {
                if(data_cnt < mute_cnt)
                {
                    data_cnt++;
                    is_mute = true;
                    TRACE(0, "sco_to_a2dp_mute data_cnt = %d, mute_cnt = %d\n", data_cnt, mute_cnt);
                }
                if(data_cnt == mute_cnt)
                {
                    mute_cnt = 0;
                    data_cnt = 0;
                }
            }

            if(ux_app_protocol_manager_ota_is_in_progress() )
            {
                USER_TRACE(0,"ota mute....................");
                ota_a2dp_pause();
                is_mute = true;
            }
#ifdef TEST_VERSION
            if(ux_get_ear_plugin_local_state())
            {
                USER_TRACE(0,"plugin music mute....................");
                is_mute = true;
            }
#endif
            break;
        case AUTO_PLAY_SCO:
            if (ux_get_ear_inbox_local_state()
#ifdef PRODUCT_PM136
            && (ux_get_in_box() == true)
#endif
            ) {
                USER_TRACE(0,"sco mute....................");
                is_mute = true;
            }
            break;
        case AUTO_PLAY_TONE:
            if((ux_get_ear_inbox_local_state()) &&
                !ux_tone_is_find_me() && !ux_tone_power_off_flag() && !(ux_tone_wear_is_playing() && !ux_get_ear_inbox_local_state()))
            {
                USER_TRACE(0,"prompt mute....................");
                is_mute = true;
            }
            break;
        default:
            break;
    }
#ifdef AGING_TEST
    if(get_at_ctrl_audio_status())
    {
        is_mute = false;   
    }
#endif
    if (audio_dyn_mute_get())
    {
        USER_TRACE(0,"drc switch mute....................");
        adapter_audio_ldac_mute();
    }
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    if (iot_ctrl_app_get_ear_reboot_flag()) {
        adapter_audio_ldac_mute();
    }
#endif
    if (is_mute) {
        memset(buf, 0, len);
    }
}

//FIR自适应接口
static uint8_t fir_status = 0; //0 close 1 open
uint8_t audio_factory_fir_anc_set(USER_FIR_SET_T type)
{
    if (type == USER_FIR_OPEN) {
    	fir_status = 1;
		return adapter_audio_fir_anc_open();
	} else if (type == USER_FIR_CLOSE) {
		fir_status = 0;
		return adapter_audio_fir_anc_close();
	} else {
		return 0;
	}
} 

uint8_t audio_factory_fir_anc_get(void)
{
	return fir_status;
} 

void audio_factory_dynamic_boost_switch_set(USER_DYNAMIC_SET_T type)
{
	if (type == USER_DYNAMIC_OPEN) {
		adapter_audio_dynamic_boost_switch(1);
		adapter_audio_dynamic_boost_set_level(6);
	} else if(type == USER_DYNAMIC_CLOSE) {
		adapter_audio_dynamic_boost_switch(0);
		adapter_audio_dynamic_boost_set_level(0);
	}
}

USER_DYNAMIC_SET_T audio_factory_dynamic_switch_get(void)
{
    return (USER_DYNAMIC_SET_T)adapter_audio_dynamic_boost_get_switch();
}

void audio_factory_dirac_switch_set(USER_DIRAC_SET_T type)
{
	if (type == USER_DIRAC_OPEN) {
		audio_dirac_set_enable(true);
	} else if(type == USER_DIRAC_CLOSE) {
		audio_dirac_set_enable(false);
	}
}

USER_DIRAC_SET_T audio_factory_dirac_switch_get(void)
{
    return (USER_DIRAC_SET_T)audio_dirac_get_enable();
}

//产测EQ
FACTORY_EQ_BYPASS_T factory_eq_bypass = FACTORY_EQ_BYPASS_CLOSE;
void audio_factory_eq_bypass_set(FACTORY_EQ_BYPASS_T onoff)
{
    factory_eq_bypass = onoff;
    adapter_audio_update_eq_cfg();
    audio_set_eq_mode_change(true);
}

FACTORY_EQ_BYPASS_T audio_factory_eq_bypass_get(void)
{
    return factory_eq_bypass;
}

//声加license授权
SNDP_LICENSE_T audio_factory_get_sndp_license(void)
{
#if defined(SPEECH_TX_THIRDPARTY_SNDP)
    if (1 == nv_license_calib()) {
        return SNDP_LICENSE_PASS;
    }
#endif

    return SNDP_LICENSE_FAIL;
}

void audio_restore_factory_tws_recv_handle(uint8_t* p_buff, uint16_t length)
{
    USER_TRACE(1, "reive TWS_MSG_RESTORE_FACTORY SEND %d", p_buff[0]);
    nv_userdata_set_restory_factory(0);
}

void audio_capsensor_freq_temp(void)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
#if defined(PRODUCT_PM136)
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 10);
#else
    if (1 == adapter_audio_get_virtual_status() || false == bt_get_call_is_idle()) {
        audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 5);
    } else {
        audio_freq_frequency_run_timer_start(HOLDFREQ_104M, 5);
    }
#endif
#endif
}

void audio_set_open_siri_flag(uint8_t status)
{
    USER_TRACE(1, "%s:%d", __func__, status);
    open_siri_flag = status;
}

uint8_t audio_get_open_siri_flag(void)
{
    return open_siri_flag;
}

static uint8_t support_spatial_audio = 0;
static uint8_t spatial_audio_device = 0;

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
void audio_set_spatial_audio_onoff(uint8_t status)
{
    USER_TRACE(1, "%s:%d", __func__, status);
    app_user_nv_set_audio_cfg(APP_AUDIO_VIRTUAL, &status, 1);
    ux_app_virtual_onoff_notify(status);
}
#endif

uint8_t audio_get_spatial_audio_onoff(void)
{
    uint8_t phone_spatial_audio = app_user_nv_get_audio_cfg(APP_AUDIO_VIRTUAL, NULL, 0);
    USER_TRACE(1, "%s:%d", __func__, phone_spatial_audio);
    return phone_spatial_audio;
}

void audio_set_spatial_audio_is_support(uint8_t status, uint8_t device_id)
{
    USER_TRACE(1, "%s:%d %d", __func__, status, device_id);
    support_spatial_audio = status;
    if(status == 0x00) {
        spatial_audio_device &= ~(1 << device_id);
        USER_TRACE(1, "0x00%s:%d %d %d", __func__, spatial_audio_device, device_id, status);
    } else {
        spatial_audio_device |= (1 << device_id);
        USER_TRACE(1, "0x01%s:%d %d %d", __func__, spatial_audio_device, device_id, status);
    }
}

uint8_t audio_get_spatial_audio_is_support(void)
{
    USER_TRACE(1, "%s:%d", __func__, support_spatial_audio);
    return support_spatial_audio;
}

uint8_t audio_get_spatial_audio_device(void)
{
    USER_TRACE(1, "%s:%d", __func__, spatial_audio_device);
    return spatial_audio_device;
}

void user_audio_mode_print_log(void)
{
    USER_TRACE(1, "nt_game_mode:%d \n", nt_game_mode);
    USER_TRACE(0, "[user_audio_mode_print_log][app_bt_get_curr_access_mode:%d]", app_bt_get_curr_access_mode());
}

void user_audio_set_aps_enable(uint8_t is_enable)
{
    aps_enable = is_enable;
}

uint8_t user_audio_get_aps_enable(void)
{
    return aps_enable;
}

uint8_t audio_set_a2dp_volume_default(uint8_t cur_volume, uint8_t device_id)
{
    TRACE(0,"[%s] vol %d-%d", __func__, cur_volume, nv_userdata_get_restory_factory());
    if (nv_userdata_get_restory_factory() == 0xff) {
        nv_userdata_set_restory_factory(0);
#ifndef USER_STEREO_CFG
        user_tws_msg_send(TWS_MSG_RESTORE_FACTORY, 0, NULL);
#endif
		cur_volume = ABS_VOLUME_DEFAULT;
        TRACE(0,"---abs vol to %d---", ABS_VOLUME_DEFAULT);
        user_timer_ctrl_stop((uint32_t)adapter_audio_set_a2dp_current_abs_volume);
        user_timer_ctrl_start(500, (uint32_t)adapter_audio_set_a2dp_current_abs_volume, device_id, ABS_VOLUME_DEFAULT, 0);   
    }
    return cur_volume;
}

#ifdef A2DP_LDAC_ON
static void audio_ldac_set_process(void);
#endif

#ifdef SDK_WITH_USER_PROGRAM
#ifdef A2DP_LDAC_ON
void audio_ldac_delay_reset(void)
{
    ux_sync_power_reset(APP_RESET);
}

static void audio_puase_music(void)
{
    uint8_t device_id = ux_bt_audio_get_device_for_user_action();
    struct BT_DEVICE_T* curr_device = ux_bt_get_device(device_id);
    if (curr_device->a2dp_play_pause_flag) {
        ux_a2dp_handleKey(AVRCP_KEY_PAUSE);
    }
}

static void audio_ldac_set_process(void)
{
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_UX_APP);
    iot_ctrl_app_set_ear_reboot_flag(true);
    audio_dyn_mute_set(3000);
    audio_puase_music();
    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }

    ux_user_sync_tws_data();
    //主耳发送重启同步指令
    if(bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_timer_ctrl_stop((uint32_t)audio_ldac_delay_reset);
        user_timer_ctrl_start(3000, (uint32_t)audio_ldac_delay_reset, 0, 0, 0);
    }
}

//LDAC编码切换
void audio_ldac_codec_switch(uint8_t ldac_codec_mode)
{   
    USER_TRACE(0, "[audio_ldac_codec_switch] ldac_codec_mode:%d", ldac_codec_mode);
    app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &ldac_codec_mode, 1);
#if defined(PRODUCT_PM136)
    AUDIO_DRC_MODE_T dynamic_mode = AUDIO_DYNAMIC_MODE_CLOSE;
    uint8 battery_saver_mode = 0;
    switch (ldac_codec_mode) {
        case HIRSE_CODE_AAC:
            if (audio_a2dp_get_dynamic_audio_mode() != AUDIO_DYNAMIC_MODE_BALANCE) {
                dynamic_mode = AUDIO_DYNAMIC_MODE_BALANCE;
                app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, (uint8_t *)&dynamic_mode, 1);
                //刷新eq参数 eq设置为 sound by bose
                ux_dynamic_eq_mode();
            }
            break;

        case HIRSE_CODE_LDAC:
            //LDAC 由关切为开，drc的参数更新为 AUDIO_DYNAMIC_MODE_BASS
            if (audio_a2dp_get_dynamic_audio_mode() != AUDIO_DYNAMIC_MODE_BASS) {
                dynamic_mode = AUDIO_DYNAMIC_MODE_BASS;
                app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, (uint8_t *)&dynamic_mode, 1);
                //刷新eq参数 eq设置为倍思经典
                ux_dynamic_eq_mode();
            }
            if (audio_get_app_battery_saver_mode()) {
                battery_saver_mode = 0;
                app_user_nv_set_audio_cfg(APP_AUDIO_LOW_POWER, &battery_saver_mode, 1);
            }
            ux_app_protocol_manager_notify_battery_saver_mode();
            break;

        default: break;
    }
    audio_set_ldac_is_switching(LDAC_SWITCH_ONGOING);
#endif
    audio_ldac_set_process();
}
#endif

#ifdef DOLBY_AUDIO_DAW_ENABLE
static void audio_set_dolby_mode_process(AUDIO_DOLBY_MODE_T mode)
{

    example_set_dolby_mode_cfg(mode);
}

//peer 收到同步消息 处理 dolby
void audio_dolby_mode_sync_process(uint8_t* p_buff, uint16_t length)
{
    AUDIO_DOLBY_MODE_T mode = (AUDIO_DOLBY_MODE_T)p_buff[0];
    AUDIO_DOLBY_MODE_T delay_set_mode = (AUDIO_DOLBY_MODE_T)p_buff[1];
    audio_set_dolby_mode_process(mode);
    audio_dolby_process_delay_set_mode(delay_set_mode);
}

void audio_dolby_mode_sync_send(void)
{
    uint8_t dolby_status[2];
    dolby_status[0] = (uint8_t)dolby_get_current_mode();
    dolby_status[1] = audio_dolby_process_delay_get_mode();
    if (bt_get_ibrt_tws_link_connected() && bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_tws_msg_send(TWS_MSG_AUDIO_DOLBY_MODE, 2, (uint8_t *)&dolby_status);
    }
}

void dolby_set_current_mode(AUDIO_DOLBY_MODE_T mode)
{
    current_dolby_mode = mode;
}

AUDIO_DOLBY_MODE_T dolby_get_current_mode(void)
{
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    AUDIO_DOLBY_MODE_T nv_dobly_mode = (AUDIO_DOLBY_MODE_T)app_user_nv_get_audio_cfg(APP_AUDIO_DOLBY, NULL, 0);
    // APP_LOG_DBG(0, "dolby_get_current_mode nv_dobly_mode:%d \n", nv_dobly_mode);
    return nv_dobly_mode;
#endif
}

void audio_set_delay_open_dolby_flag(bool need_delay)
{
    delay_open_dolby_flag = need_delay;
}

bool audio_get_delay_open_flag(void)
{
    return delay_open_dolby_flag;
}

static void app_dolby_process_handle(void)
{
    audio_set_delay_open_dolby_flag(true);
}

void audio_set_ldac_is_switching(bool ldac_switch)
{
    ldac_switch_onging = ldac_switch;
}

bool audio_get_ldac_is_switching(void)
{
    return ldac_switch_onging;
}

static uint8_t  dynamic_audio_flag = 0;// drc参数切换 flag
void dynamic_audio_set_flag(uint8_t is_running)
{
    dynamic_audio_flag = is_running;
}

uint8_t dynamic_audio_get_flag(void)
{
    return dynamic_audio_flag;
}

void audio_dynamic_audio_set_running_delay_handle(void)
{
    dynamic_audio_set_flag(true);
}
#ifdef PRODUCT_BO1165
enum{
AUDIO_DATA_MUTE_USR0,
AUDIO_DATA_MUTE_USR1,
AUDIO_DATA_MUTE_USREND,
};
static u8 audio_data_mute_usr = AUDIO_DATA_MUTE_USREND;
#endif
static bool audio_data_mute_flag = false; //dolby,drc切换mute音乐flag
static void audio_dyn_mute_flag_set(bool is_running)
{
    TRACE(0,"%s  %d",__func__, is_running);
    audio_data_mute_flag = is_running;
}

bool audio_dyn_mute_get(void)
{
    return audio_data_mute_flag;
}

static void audio_dyn_mute_set_handle(void)
{
    TRACE(0,"%s ",__func__);
    audio_dyn_mute_flag_set(false);
    adapter_audio_ldac_mute_resume();
}

void audio_dyn_mute_set(uint32_t ms)
{
#ifdef PRODUCT_BO1165
        audio_data_mute_usr = AUDIO_DATA_MUTE_USR0;
#endif
        audio_dyn_mute_flag_set(true);
        user_timer_ctrl_stop((uint32_t)audio_dyn_mute_set_handle);
        user_timer_ctrl_start(ms, (uint32_t)audio_dyn_mute_set_handle, 0, 0, 0);
}
#ifdef PRODUCT_BO1165
void audio_dyn_mute_set2(uint32_t ms)
{
        if(audio_dyn_mute_get() && audio_data_mute_usr == AUDIO_DATA_MUTE_USR0)
            return;
        audio_data_mute_usr = AUDIO_DATA_MUTE_USR1;
        audio_dyn_mute_flag_set(true);
        user_timer_ctrl_stop((uint32_t)audio_dyn_mute_set_handle);
        user_timer_ctrl_start(ms, (uint32_t)audio_dyn_mute_set_handle, 0, 0, 0);
}
#endif
//新增一个杜比模式标志，用于延时打开/开关杜比
static AUDIO_DOLBY_MODE_T dolby_process_delay_set_mode = AUDIO_DOLBY_MODE_CLOSE;

void audio_dolby_process_delay_set_mode(AUDIO_DOLBY_MODE_T mode)
{
    TRACE(0,"%s mode = %d",__func__, mode);
    dolby_process_delay_set_mode = mode;
}

uint8_t audio_dolby_process_delay_get_mode(void)
{
    return dolby_process_delay_set_mode;
}

static void audio_process_delay_set_mode_handle(AUDIO_DOLBY_MODE_T mode)
{
    audio_dolby_process_delay_set_mode(mode);
}

//设置dolby模式
void audio_set_dolby_mode(AUDIO_DOLBY_MODE_T mode)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 3);
#endif
    uint8_t dynamic_audio_mode = AUDIO_DYNAMIC_MODE_CLOSE;
#ifdef A2DP_LDAC_ON
    uint8_t ldac_codec_mode = HIRSE_CODE_AAC;
#endif

    audio_dyn_mute_set(1000);
    user_timer_ctrl_stop((uint32_t)audio_process_delay_set_mode_handle);
    user_timer_ctrl_start(500, (uint32_t)audio_process_delay_set_mode_handle, mode, 0, 0);

#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, (uint8_t *)&mode, sizeof(mode)); // soundpeats设置模式后均要记忆
    APP_LOG_DBG(0, "audio_set_dolby_mode dolby_mode:%d", mode);
#endif
#ifdef CYWEE_ALGO
    ux_audio_channel_select();
#endif
    if (mode != AUDIO_DOLBY_MODE_CLOSE) {
        if (audio_a2dp_get_dynamic_audio_mode() != AUDIO_DYNAMIC_MODE_CLOSE) {
            app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, &dynamic_audio_mode, 1);// dynamic audio 模式设置为关闭
            dynamic_audio_set_running(false);//设置为false，让audio_process_run 重新设置一次 DRC 参数
            user_timer_ctrl_stop((uint32_t)audio_dynamic_audio_set_running_delay_handle);
            user_timer_ctrl_start(300, (uint32_t)audio_dynamic_audio_set_running_delay_handle, 0, 0, 0);
#if !defined(PRODUCT_PM136)
            ux_app_protocol_manager_notify_dynamic_sound();
#endif
            user_timer_ctrl_stop((uint32_t)app_dolby_process_handle);
            user_timer_ctrl_start(300, (uint32_t)app_dolby_process_handle, 0, 0, 0);
        }
#ifdef PRODUCT_BO1165
        if (audio_get_dynamic_eq_switch()) { //检查动态eq是否开启
            audio_set_dynamic_eq_switch(false);
        }
#endif
#ifdef A2DP_LDAC_ON
        if (audio_a2dp_get_is_ldac_mode()) {// 检查 LDAC 是否开启
            app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &ldac_codec_mode, 1);// 编码格式切换为AAC
            audio_set_ldac_is_switching(LDAC_SWITCH_ONGOING);
            audio_ldac_set_process();
            return;
        } else {
            audio_set_ldac_is_switching(LDAC_SWITCH_NOT_ONGOING);
        }
#endif
    } else {
        //杜比音效模式关闭
        user_timer_ctrl_stop((uint32_t)app_dolby_process_handle);
        audio_set_delay_open_dolby_flag(false);
#if defined(PRODUCT_PM136)
        //重新打开bose的参数
        dynamic_audio_mode = AUDIO_DYNAMIC_MODE_BALANCE;
        app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, &dynamic_audio_mode, 1);
        dynamic_audio_set_running(false);
        user_timer_ctrl_stop((uint32_t)audio_dynamic_audio_set_running_delay_handle);
        user_timer_ctrl_start(500, (uint32_t)audio_dynamic_audio_set_running_delay_handle, 0, 0, 0);
#endif
    }
    audio_dolby_mode_sync_send();
    audio_set_dolby_mode_process(mode);
}
#endif

#if defined(PRODUCT_BO1165)
//动态eq同步处理
void audio_dynamic_eq_sync_process(uint8_t* p_buff, uint16_t length)
{
    bool is_switch = (bool)p_buff[0];
    app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_EQ, (uint8_t *)&is_switch, sizeof(is_switch));
}

//动态eq同步发送
static void dynamic_eq_switch_sync_send(bool is_switch)
{
    if (bt_get_ibrt_tws_link_connected() && bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_tws_msg_send(TWS_MSG_AUDIO_DYNAMIC_EQ, 1, (uint8_t *)&is_switch);
    }
}

//设置动态eq
void audio_set_dynamic_eq_switch(bool is_switch)
{
    if (is_switch) {
#ifdef A2DP_LDAC_ON
        if (audio_a2dp_get_is_ldac_mode()) {
            APP_LOG_DBG(0, "audio_set_dynamic_eq_switch open fail, LDAC is open");
            return;
        }
#endif
        if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
            APP_LOG_DBG(0, "audio_set_dynamic_eq_switch open fail, DOLBY is open");
            return;
        }
    }
    app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_EQ, (uint8_t *)&is_switch, sizeof(is_switch)); // soundpeats设置模式后均要记忆
    APP_LOG_DBG(0, "audio_set_dynamic_eq_switch is_switch:%d", is_switch);
    dynamic_eq_switch_sync_send(is_switch);
}

bool audio_get_dynamic_eq_switch(void)
{
    uint8_t is_switch = app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_EQ, NULL, 0);
    return (bool)is_switch;
}
#endif

//设置动态音效模式
void audio_set_dynamic_mode_process(AUDIO_DRC_MODE_T mode)
{
    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
    ux_app_protocol_manager_notify_spatial_sound();
    app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, (uint8_t *)&mode, 1);// change nv data
    dynamic_audio_set_running(false);//设置为false，让audio_process_run 重新设置一次 DRC 参数
}

//动态音效模式同步处理
void audio_drc_mode_sync_process(uint8_t* p_buff, uint16_t length)
{
    AUDIO_DRC_MODE_T mode = (AUDIO_DRC_MODE_T)p_buff[0];
    audio_set_dynamic_mode_process(mode);
}

//drc模式同步发送
void dynamic_audio_mode_sync_send(AUDIO_DRC_MODE_T mode)
{
    if (bt_get_ibrt_tws_link_connected() && bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_tws_msg_send(TWS_MSG_DYNAMIC_AUDIO_MODE, 1, (uint8_t *)&mode);
    }
}

//设置drc模式
void audio_set_dynamic_audio_mode(AUDIO_DRC_MODE_T mode)
{
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 3);
#endif
    if (mode == AUDIO_DYNAMIC_MODE_CLOSE) {
        ux_tone_bass_enhancer_play();
    }
    dynamic_audio_mode_sync_send(mode);

    audio_dyn_mute_set(800);

    user_timer_ctrl_stop((uint32_t)audio_dynamic_audio_set_running_delay_handle);
    user_timer_ctrl_start(400, (uint32_t)audio_dynamic_audio_set_running_delay_handle, 0, 0, 0);

    audio_set_dynamic_mode_process(mode);
}

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
static void ux_reset_multipoint(void)
{
    nv_userdata_set_connect_type(1);
    bool nv_is_multipoint = nv_userdata_get_connect_type();
    multipoint_mode_t target_mode = DOUBLE_POINT_MODE;
    app_ui_change_support_max_links_ext(target_mode, NULL, 0);
    uint8_t current_max_links = app_ui_support_max_links();
    bool sdk_is_multipoint = (current_max_links > 1);
    TRACE(0, "[user_app_clear_reset] app init nv_is_multipoint:%d sdk_is_multipoint:%d \n", nv_is_multipoint, sdk_is_multipoint);
    ux_app_protocol_manager_notify_multipoint_switch();
}
#endif

void user_app_clear_reset(void)
{
    TRACE(0,"%s ",__func__);

    // 双连接默认开启
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    ux_reset_multipoint();
#endif
    // 空间音效
    if(dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE){
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE); 
    }
#ifdef PRODUCT_BO1165
    if(audio_get_dynamic_eq_switch() != AUDIO_DYNAMIC_EQ_SWITCH_OFF){
        audio_set_dynamic_eq_switch(AUDIO_DYNAMIC_EQ_SWITCH_OFF);
    }
#endif

#if defined(PRODUCT_PM136)
    audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BALANCE);
#else
    // 动态音效
    uint8_t default_app_audio_dynamic = AUDIO_DYNAMIC_MODE_BASS;
    if (default_app_audio_dynamic != app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC, NULL, 0)) {
        app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC, &default_app_audio_dynamic, 1);
    }
#endif

    //EQ
    uint8_t default_eq_mode =  user_audio_get_default_cfg_eq();
    if (default_eq_mode != (EQ_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0)) {
        app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &default_eq_mode, 1);
    }
#if defined(PRODUCT_PM136)
    // 重新刷新eq
    ux_set_dynamic_audio_eq();
#endif

    //低延时
    if (audio_get_latency_mode()) {
        audio_set_latency_play_tone(false);
        audio_set_app_latency_mode(false);
    }

    //手势设置
    app_reset_factory_default_cfg_gesture();

    //ldac开关
    uint8_t ldac_switch = audio_a2dp_get_is_ldac_mode();
    uint8_t hires_codec_mode = HIRSE_CODE_AAC;
    if (ldac_switch == 1) {
        app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        audio_ldac_set_process();
    }
#if defined(PRODUCT_PM136)
    uint8_t is_open = SWITCH_OFF;
    app_user_nv_set_audio_cfg(APP_AUDIO_CHECK_EAR, &is_open, 1);

    audio_set_app_battery_saver_mode(false);
    ux_app_protocol_manager_notify_battery_saver_mode();

    uint8_t cywee_algo_flag = SWITCH_ON;
    if (audio_get_app_cywee_algo_check() == SWITCH_OFF) {
        app_user_nv_set_audio_cfg(APP_AUDIO_CYWEE_ALGO, &cywee_algo_flag, 1);
    }

    uint8_t call_increase_flag = SWITCH_ON;//默认开启
    if (audio_get_app_call_increase_check() != SWITCH_ON) {//如果nv没有写或者为0，则设置成开启
        app_user_nv_set_audio_cfg(APP_CALL_INCREASE, &call_increase_flag, 1);
    }

    /*add notify app*/
#endif
}
#endif

#if defined(PRODUCT_PM136)
static uint8_t ux_avrcp_playback_status = UX_AVRCP_PLAYBACK_UNKNOW;
static bool ux_need_resume_music_flag = false;
void ux_set_avrcp_playback_status(uint8_t status)
{
    ux_avrcp_playback_status = status;
}

uint8_t ux_get_avrcp_playback_status(void)
{
    return ux_avrcp_playback_status;
}

void ux_set_resume_music_flag(bool need_resume)
{
    ux_need_resume_music_flag = need_resume;
}

bool ux_get_resume_music_flag(void)
{
    return ux_need_resume_music_flag;
}
#endif

static void adapter_audio_update_eq_cfg_delay_handler(void)
{
    adapter_audio_update_eq_cfg();
    audio_set_eq_mode_change(true);
}

void ux_set_dynamic_audio_eq(void)
{
    user_timer_ctrl_stop((uint32_t)adapter_audio_update_eq_cfg_delay_handler);
    user_timer_ctrl_start(800, (uint32_t)adapter_audio_update_eq_cfg_delay_handler, 0, 0, 0);
}

#if defined(PRODUCT_PM136)
void ux_dolby_eq_mode(void)
{
    uint8_t dolby_eq_mode = EQ_MODE_BASEUS_CLASSICAL;
    switch (dolby_get_current_mode()) {
        case AUDIO_DOLBY_MODE_MUSIC:
            dolby_eq_mode = EQ_MODE_DOLBY_MUSIC;
            break;

        case AUDIO_DOLBY_MODE_MOVIE:
            dolby_eq_mode = EQ_MODE_DOLBY_MOVIE;
            break;
        
        default:
            if (audio_a2dp_get_is_ldac_mode()) {
                dolby_eq_mode = EQ_MODE_BASEUS_CLASSICAL;
            } else {
                dolby_eq_mode = EQ_MODE_SOUND_BY_BOSE;
            }
            break;
    }
    app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &dolby_eq_mode, 1);
}

void ux_dynamic_eq_mode(void)
{
    uint8_t dynamic_eq_mode = EQ_MODE_BASEUS_CLASSICAL;
    switch (audio_a2dp_get_dynamic_audio_mode()) {
        case AUDIO_DYNAMIC_MODE_BALANCE:
            dynamic_eq_mode = EQ_MODE_SOUND_BY_BOSE;
            break;

        default:
            dynamic_eq_mode = EQ_MODE_BASEUS_CLASSICAL;
            break;
    }

    app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &dynamic_eq_mode, 1);
}
#endif


static bool connected_tone_play_flag = false;
static bool openbox_tone_play_flag = false;
void ux_app_reboot_connected_tone_handle(bool need_play)
{
    connected_tone_play_flag = need_play;
}

bool ux_app_reboot_get_connected_tone_flag(void)
{
    return connected_tone_play_flag;
}

void ux_app_reboot_openbox_tone_handle(bool need_play)
{
    openbox_tone_play_flag = need_play;
}

bool ux_app_reboot_get_openbox_tone_flag(void)
{
    return openbox_tone_play_flag;
}

#ifdef PRODUCT_PM136
bool audio_get_app_battery_saver_mode(void)
{
    TRACE(0,"audio_get_app_battery_saver_mode:%d",audio_get_nv_low_power_mode());
    if(audio_get_nv_low_power_mode() == 1)
    {
        return true;
    }
    return false;
}

void audio_set_app_battery_saver_mode(bool mode)
{
    uint8 battery_saver_mode = 0;
    if(mode == true)
    {
        battery_saver_mode = 0x1;
        app_user_nv_set_audio_cfg(APP_AUDIO_LOW_POWER, &battery_saver_mode, 1);


        audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BASS);

        uint8_t eq_mode = EQ_MODE_BASEUS_CLASSICAL;
        // 非自定义EQ直接查询对应的EQ配置然后进行设置
        app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &eq_mode, 1);

        if (audio_a2dp_get_is_ldac_mode()) {
            //切LDAC 需要重启
            uint8_t hires_codec_mode = HIRSE_CODE_AAC;
            app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
            audio_ldac_set_process();
        }else
        {
            //关闭杜比
            if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
                audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
            }
            ux_app_protocol_manager_notify_spatial_sound();
        }
    }else{
        battery_saver_mode = 0;
        app_user_nv_set_audio_cfg(APP_AUDIO_LOW_POWER, &battery_saver_mode, 1);
        //关闭杜比
    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
    ux_app_protocol_manager_notify_spatial_sound();
    audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BALANCE);
    
    if (audio_a2dp_get_is_ldac_mode()) {
        //切LDAC 需要重启，还是APP限制。待确认
    }
    uint8_t eq_mode = EQ_MODE_SOUND_BY_BOSE;
    // 非自定义EQ直接查询对应的EQ配置然后进行设置
    app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &eq_mode, 1);
    }
    ux_app_protocol_manager_notify_eq_mode();
    ux_set_dynamic_audio_eq();
}
#endif
