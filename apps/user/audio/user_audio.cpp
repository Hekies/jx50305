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

#define USER_AUDIO_BUFF_SBC_44P1K_SIZE_NORMAL       (128*5*2*2*2)
#define USER_AUDIO_BUFF_SBC_48K_SIZE_NORMAL         (128*6*2*2*2)
#define USER_AUDIO_BUFF_SBC_SIZE_GAME               (128*2*2*2*2)

#define USER_AUDIO_BUFF_AAC_SIZE                    (1024*2*2*2)
#define USER_AUDIO_BUFF_SIZE_192K_LDAC              (512*4*2*2*2)
#define USER_AUDIO_BUFF_SIZE_96K_LDAC               (256*4*2*2*2)
#define USER_AUDIO_BUFF_SIZE_48K_LDAC               (128*4*2*2*2)

#define JITTER_BUFF_TIME_MS_LATENCY_GAME_MODE       32
#define JITTER_BUFF_TIME_MS_LATENCY_SBC             90
#define JITTER_BUFF_TIME_MS_LATENCY_AAC             70
#define JITTER_BUFF_TIME_MS_LATENCY_LDAC            180

#define JITTER_BUFF_TIME_MS_NORMAL_SBC              200
#define JITTER_BUFF_TIME_MS_NORMAL_AAC              160
#define JITTER_BUFF_TIME_MS_NORMAL_LDAC             260

#define AUTO_PLAY_TIMEOUT                           180000
#define AUTO_PLAY_WAIT_TINE                         100
#define AUTO_PLAY_DELAY_CNT                         100
#define AUTO_PLAY_DELAY_TIME                        220
#define AUTO_PLAY_DELAY_TIME_TWS                    520

#define ABS_VOLUME_DEFAULT                          56
#define LOCAL_VOLUME_DEFAULT                        7

static factory_mic_code_e factory_mic = MIC_TEST_NORMAl;
#if defined(SPEECH_TX_THIRDPARTY_SNDP)
static SNDP_ANC_MODE_E sndp_anc_mode = SNDP_ANC_MODE_STRONG;
#endif
static bool slave_txproc_pass = false;
static bool g_is_role_switch_prepare_status = false;
static bool eq_mode_change_is_allow = false;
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

static uint8_t delay_open_dolby_flag = 0;
static AUDIO_CODE_MODE_T drc_run_flag = AUDIO_CODE_MODE_NONE; //drc run flag
static uint8_t drc_bypass_flag = 0;
static uint8_t is_switch_dobly_mute_flag = 0; //switch dolby mute music

#define AUDIO_SCO_TO_A2DP_MUTE_TIME_MS 2500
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
#ifndef PRODUCT_PM136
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

void audio_set_app_latency_mode(bool status)
{
    app_lag_mode = status;
    if (!nt_game_mode) {
        if (app_lag_mode) {
            audio_freq_for_music_adjust_allow(0x01);
        } else {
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
    return (0x02 == app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0));
}

#ifdef SDK_WITH_USER_PROGRAM
uint8_t audio_a2dp_get_drc_mode(void)
{ 
    return app_user_nv_get_audio_cfg(APP_AUDIO_DRC, NULL, 0);
}
#endif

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

uint8_t* audio_get_eq_iir_cfg(void)
{
    return NULL;
}

bool audio_get_app_wear_check(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_CHECK_EAR, NULL, 0);
}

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
#ifdef PRODUCT_PM136
        if (TWS_SLAVE_ROLE == bt_get_tws_role()) {
            if (bt_get_ibrt_tws_link_connected() && !ux_tone_wear_status_is_played()) {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME_TWS, (uint32_t)audio_control_a2dp_process, type, 0, 0);   
            } else {
                user_timer_ctrl_start(AUTO_PLAY_DELAY_TIME, (uint32_t)audio_control_a2dp_process, type, 0, 0);
            }
        }
#endif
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

void audio_drc_run_flag_set(AUDIO_CODE_MODE_T flag)
{
    drc_run_flag = flag;
}

AUDIO_CODE_MODE_T audio_drc_run_flag_get(void)
{
    return drc_run_flag;
}

void audio_sound_algorithms_init(void)
{
    uint8_t virtual_onoff = app_user_nv_get_audio_cfg(APP_AUDIO_VIRTUAL, NULL, 0);
    uint8_t dynamic_onoff = app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_ONOFF, NULL, 0);
#ifdef PRODUCT_PM136
    bool ldac_state = audio_a2dp_get_is_ldac_mode();
    uint8_t drc_state = audio_a2dp_get_drc_mode();
    uint8_t dolby_state = app_user_nv_get_audio_cfg(APP_AUDIO_DOLBY, NULL, 0);
    USER_TRACE(TR_LEVEL_DEBUG, "[%s] ldac %d, drc %d, dolby %d", __func__, ldac_state, drc_state, dolby_state);
    if (ldac_state && drc_state) {
        audio_process_set_drc_bypass(0);
        audio_drc_run_flag_set(AUDIO_CODE_MODE_LDAC_DRC);
        audio_set_delay_open_dolby_flag(0);
        USER_TRACE(TR_LEVEL_DEBUG, "[%s] ldac and drc is open ,drc no bypass!", __func__);
    } else {
        if (ldac_state) {
            audio_process_set_drc_bypass(1);
            audio_drc_run_flag_set(AUDIO_CODE_MODE_LDAC);
            audio_set_delay_open_dolby_flag(0);
            USER_TRACE(TR_LEVEL_DEBUG, "[%s] ldac is open ,drc bypass!", __func__);
        }
        if (drc_state) {
            audio_process_set_drc_bypass(0);
            audio_drc_run_flag_set(AUDIO_CODE_MODE_DRC);
            audio_set_delay_open_dolby_flag(0);
            USER_TRACE(TR_LEVEL_DEBUG, "[%s] drc is open ,drc no bypass!", __func__);
        }
    }

    //因为杜比不需要记忆，所以每次初始化都设置为0
    if (dolby_state) {
        if (audio_ldac_switch_get()) {
            dolby_state = 1;
            audio_drc_run_flag_set(AUDIO_CODE_MODE_DOLBY);
            USER_TRACE(TR_LEVEL_DEBUG, "[%s] dolby is open ,drc bypass!", __func__);
        } else {
            dolby_state = 0;
            app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, (uint8_t *)&dolby_state, 1);
            USER_TRACE(TR_LEVEL_DEBUG, "[%s] no open ,drc bypass!", __func__);
        }
    }
    if (audio_drc_run_flag_get() == AUDIO_CODE_MODE_NONE) {
        USER_TRACE(TR_LEVEL_DEBUG, "[%s] no open ,drc bypass!", __func__);
    }
    
#endif 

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
#ifdef PRODUCT_PM136
    adapter_audio_dolby_switch(dolby_state);
#endif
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
            if (ux_get_ear_inbox_local_state()) {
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
            break;
        case AUTO_PLAY_SCO:
            if (ux_get_ear_inbox_local_state()) {
                USER_TRACE(0,"sco mute....................");
                is_mute = true;
            }
            break;
        case AUTO_PLAY_TONE:
            if((ux_get_ear_inbox_local_state() || !ux_get_ear_wear_local_state()) &&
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
#ifndef PRODUCT_PM136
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
    if (1 == adapter_audio_get_virtual_status() || false == bt_get_call_is_idle()) {
        audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 5);
    } else {
        audio_freq_frequency_run_timer_start(HOLDFREQ_104M, 5);
    }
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

#ifndef PRODUCT_PM136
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

void audio_set_delay_open_dolby_flag(uint8_t flag)
{
    delay_open_dolby_flag = flag;
}

uint8_t audio_get_delay_open_dolby_flag(void)
{
    return delay_open_dolby_flag;
}

static void app_dolby_process_handle(void)
{
    audio_set_delay_open_dolby_flag(1);
}

void audio_process_set_drc_bypass(uint8_t bypass)
{
    drc_bypass_flag = bypass;
}        

uint8_t audio_process_get_drc_bypass(void)
{
    return drc_bypass_flag;
}

static void app_drc_process_handle(uint8_t onoff)
{
    if (onoff == 1) {
        audio_drc_run_flag_set(AUDIO_CODE_MODE_DOLBY);
    } else {
        audio_drc_run_flag_set(AUDIO_CODE_MODE_DRC);
    }
}

void audio_set_switch_dobly_mute_flag(uint8_t flag)
{
    is_switch_dobly_mute_flag = flag;
}

uint8_t audio_get_switch_dobly_mute_flag(void)
{
    return is_switch_dobly_mute_flag;
}

#ifdef A2DP_LDAC_ON
static void audio_ldac_set_process(void);
#endif

void audio_dolby_set_process(uint8_t onoff)
{
    TRACE(TR_LEVEL_INFO, "[%s] onoff:0x%x", __func__, onoff);
    if (onoff == 0x01) {
        // audio_set_switch_dobly_mute_flag(1); //开关杜比时静音音乐
        // ux_tone_enable_dolby_lwh_process();
        adapter_audio_dolby_switch(0x01);//杜比算法标志位
        adapter_audio_update_eq_cfg();
        //先屏蔽关闭drc之前的几包数据在去开drc 为了开杜比时有一声杂音
        user_timer_ctrl_stop((uint32_t)app_drc_process_handle);
        user_timer_ctrl_start(300, (uint32_t)app_drc_process_handle, onoff, 0, 0);
        //延时跑杜比算法的标志，在drc关闭之后开 为了app设置杜比手势杜比状态设置不及时新加一个标志位
        user_timer_ctrl_stop((uint32_t)app_dolby_process_handle);
        user_timer_ctrl_start(1300, (uint32_t)app_dolby_process_handle, 0, 0, 0);
        audio_drc_run_flag_set(AUDIO_CODE_MODE_DOLBY);
    } else {
        // audio_set_switch_dobly_mute_flag(1); //开关杜比时静音音乐
        // ux_tone_disable_dolby_lwh_process();
        adapter_audio_dolby_switch(0x00);
        adapter_audio_update_eq_cfg();
        audio_set_delay_open_dolby_flag(0);
        audio_drc_run_flag_set(AUDIO_CODE_MODE_NONE);
    }
}

#ifdef SDK_WITH_USER_PROGRAM
#ifdef A2DP_LDAC_ON
static void app_ldac_sysfreq_set(enum APP_SYSFREQ_FREQ_T freq)
{
    app_sysfreq_req(APP_SYSFREQ_USER_LDAC_DRC, freq);
}

void audio_ldac_alog_process(uint8_t* buf, uint32_t len)
{
    //不提频会卡
    if (adapter_audio_get_codec_type() == A2DP_AUDIO_CODEC_TYPE_LDAC && 
        audio_drc_run_flag_get() == AUDIO_CODE_MODE_LDAC_DRC) {
        TRACE(0, "[audio_ldac_alog_process] LDAC codec DRC type, no dolby audio process");
        app_ldac_sysfreq_set(APP_SYSFREQ_208M);
    }
}

static void audio_ldac_delay_reset(void)
{
    ux_sync_power_reset(APP_RESET);
}

//设置正在开关LDAC标志位
uint8_t audio_ldac_switch_get(void)
{
    return app_user_nv_get_audio_cfg(APP_AUDIO_LDAC_SWITCH, NULL, 0);
}

void audio_ldac_switch_set(uint8_t onoff)
{
    USER_TRACE(0, "[%s] onoff:%d", __func__, onoff);
    app_user_nv_set_audio_cfg(APP_AUDIO_LDAC_SWITCH, &onoff, 1);
}

static void audio_ldac_set_process(void)
{
    audio_ldac_switch_set(1);
    ux_user_sync_tws_data();
    app_user_flash_refresh();
    //主耳发送重启同步指令
    if(bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_timer_ctrl_stop((uint32_t)audio_ldac_delay_reset);
        user_timer_ctrl_start(2000, (uint32_t)audio_ldac_delay_reset, 0, 0, 0);
	}
}

//LDAC开关
void audio_ldac_set_switch(uint8_t onoff)
{   
    USER_TRACE(0, "[%s] onoff:%d", __func__, onoff);
    app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &onoff, 1);
    if (onoff) {
#ifdef DOLBY_AUDIO_DAW_ENABLE
        //ldac和杜比互斥,所以ldac打开之前如果是杜比需要将杜比关闭
        uint8_t dolby_state = app_user_nv_get_audio_cfg(APP_AUDIO_DOLBY, NULL, 0);
        if (dolby_state) {
            static uint8_t off = 0;
            app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, &off, 1);
        }
#endif
    }
    audio_ldac_set_process();
}
#endif

#ifdef DOLBY_AUDIO_DAW_ENABLE
void audio_set_dolby_mode_process(AUDIO_DOLBY_MODE_T mode)
{
    TRACE(1, "[%s] mode:0x%x", __func__, mode);
    app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, (uint8_t *)&mode, 1);
    app_user_flash_refresh();
    example_set_dolby_mode(mode);
}

void audio_dolby_mode_sync_process(uint8_t* p_buff, uint16_t length)
{
    AUDIO_DOLBY_MODE_T mode = (AUDIO_DOLBY_MODE_T)p_buff[0];
    TRACE(1, "[%s] mode:0x%x", __func__, mode);
    audio_set_dolby_mode_process(mode);
}

void audio_dolby_mode_sync_send(uint8_t mode)
{
    if (bt_get_ibrt_tws_link_connected() && bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_tws_msg_send(TWS_MSG_AUDIO_DOLBY_MODE, 1, (uint8_t *)&mode);
    }
}

//设置dolby模式
void audio_set_dolby_mode(AUDIO_DOLBY_MODE_T mode)
{
    USER_TRACE(0, "[%s] mode:%d", __func__, mode);
    if (mode != AUDIO_DOLBY_MODE_CLOSE) {
        static uint8_t off = 0;
        //杜比和DRC互斥
        if (audio_a2dp_get_drc_mode()) {
            app_user_nv_set_audio_cfg(APP_AUDIO_DRC, &off, 0);
        }
#ifdef A2DP_LDAC_ON
        //LDAC和杜比互斥,所以杜比打开之前如果是LDAC需要关闭LDAC并重启
        if (audio_a2dp_get_is_ldac_mode()) {
            app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &off, 1);
            app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, (uint8_t *)&mode, 1);
            audio_ldac_set_process();
            return;
        }
#endif
    }
    //warning因为在播放音乐的过程中开关杜比会死机暂时没找到原因所以开关的时候重启
    uint8_t status = ux_get_ear_wear_local_state();
    bool is_play = adapter_audio_get_media_is_play(status);
    if (is_play && (audio_drc_run_flag_get() != AUDIO_CODE_MODE_DOLBY 
        || mode == AUDIO_DOLBY_MODE_CLOSE)) {
        app_user_nv_set_audio_cfg(APP_AUDIO_DOLBY, (uint8_t *)&mode, 1);
        audio_ldac_set_process();
        return;
    }//END
    audio_dolby_mode_sync_send(mode);
    audio_set_dolby_mode_process(mode);
}
#endif

//设置drc模式的处理函数
void audio_set_drc_mode_process(AUDIO_DRC_MODE_T mode)
{
    app_user_nv_set_audio_cfg(APP_AUDIO_DRC, (uint8_t *)&mode, 0);
    if (mode == AUDIO_DRC_MODE_CLOSE) {
        audio_process_set_drc_bypass(true);//drc bypass，等同于drc关闭
        audio_drc_run_flag_set(AUDIO_CODE_MODE_NONE);
    } else {
        audio_process_set_drc_bypass(false);//drc 有效果
        audio_drc_run_flag_set(AUDIO_CODE_MODE_DRC);
#ifdef DOLBY_AUDIO_DAW_ENABLE
        //drc和杜比互斥,所以drc打开之前如果是杜比需要关闭杜比
        uint8_t dolby_state = app_user_nv_get_audio_cfg(APP_AUDIO_DOLBY, NULL, 0);
        if (dolby_state) {
            audio_set_dolby_mode_process(AUDIO_DOLBY_MODE_CLOSE);
        }
#endif
    }
#ifdef A2DP_LDAC_ON
    //LDAC和DRC可以共存
    if (audio_a2dp_get_is_ldac_mode()) {
        if (mode == AUDIO_DRC_MODE_CLOSE) {
            audio_drc_run_flag_set(AUDIO_CODE_MODE_LDAC);
        } else {
            audio_drc_run_flag_set(AUDIO_CODE_MODE_LDAC_DRC);
        }
    }
#endif
}

//drc模式同步处理
void audio_drc_mode_sync_process(uint8_t* p_buff, uint16_t length)
{
    AUDIO_DRC_MODE_T mode = (AUDIO_DRC_MODE_T)p_buff[0];
    TRACE(1, "[%s] onoff:0x%x", __func__, mode);
    audio_set_drc_mode_process(mode);
}

//drc模式同步发送
void audio_drc_mode_sync_send(AUDIO_DRC_MODE_T mode)
{
    if (bt_get_ibrt_tws_link_connected() && bt_get_tws_role() == TWS_MASTER_ROLE) {
        user_tws_msg_send(TWS_MSG_AUDIO_DRC_MODE, 1, (uint8_t *)&mode);
    }
}

//设置drc模式
void audio_set_drc_mode(AUDIO_DRC_MODE_T mode)
{
    USER_TRACE(0, "[%s] mode:%d", __func__, mode);
    audio_drc_mode_sync_send(mode);
    audio_set_drc_mode_process(mode);
}
#endif