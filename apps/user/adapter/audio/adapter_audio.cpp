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

#include "adapter_audio.h"
#include "app_anc.h"
#include "app_anc_sync.h"
#include "audio_process.h"
#include "a2dp_decoder.h"
#include "app_bt_stream.h"
#include "hal_trace.h"
#include "app_media_player.h"
#include "audio_policy.h"
#include "app_voice_assist_noise_adapt_anc.h"
#include "btapp.h"
#include "earbud_profiles_api.h"
#ifdef VOICE_ASSIST_FF_FIR_LMS
#include "app_voice_assist_fir_lms.h"
#endif
#if defined (VOICE_ASSIST_CUSTOM_LEAK_DETECT)
#include "app_voice_assist_custom_leak_detect.h"
#endif
#ifdef DOLBY_AUDIO_ENABLE
#include "example.h"
#endif
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
extern "C" int32_t stereo_surround_status;
extern "C" int32_t audio_process_stereo_surround_onoff(int32_t onoff);
#endif

#ifdef SDK_WITH_USER_PROGRAM
extern bool app_audio_is_init(void);
#endif

extern "C" uint8_t is_sco_mode (void);
extern "C" uint8_t is_a2dp_mode(void);
extern "C" void user_af_codec_dac1_set_algo_gain(float coef);
extern bool app_bt_audio_judge_is_pc_bydevid(uint8 devid);

bool adapter_audio_anc_work_status(void)
{
    return app_anc_work_status();
}

#ifdef ANC_ENABLE
uint8_t adapter_audio_get_anc_use_mode(void)
{
    return app_anc_get_curr_mode();
}
#endif

void adapter_audio_anc_sync_mode(uint8_t mode)
{
    app_anc_sync_mode(mode);
}

void adapter_audio_anc_switch_locally(uint8_t mode)
{
    app_anc_switch_locally((app_anc_mode_t)mode);
}

//bass enhancer
void adapter_audio_bass_enhancer_switch(bool onoff)
{
#ifdef __AUDIO_BASS_ENHANCER__
    audio_virtual_bass_switch(onoff);
#endif
}

int adapter_audio_bass_enhancer_get_switch(void)
{
#ifdef __AUDIO_BASS_ENHANCER__
    return audio_virtual_bass_get_switch();
#else
    return false;
#endif
}

//dloby
int adapter_audio_dolby_get_switch(void)
{
#ifdef DOLBY_AUDIO_ENABLE
    return app_get_dolby_lwh_state();
#endif

}

void adapter_audio_dolby_switch(bool onoff)
{
#ifdef DOLBY_AUDIO_ENABLE
    app_set_dolby_lwh_state((DOLBY_STATE_t)onoff);
#endif
}

int adapter_audio_dynamic_boost_get_switch(void)
{
#ifdef __AUDIO_DYNAMIC_BOOST__
    return audio_dynamic_boost_get_switch();
#else
    return false;
#endif
}

void adapter_audio_dynamic_boost_switch(int val)
{
#if defined(__AUDIO_DYNAMIC_BOOST__)
    audio_dynamic_boost_switch(val);
#endif
}

void adapter_audio_dynamic_boost_set_level(uint8_t level)
{
#if defined(__AUDIO_DYNAMIC_BOOST__)
    dynamic_boost_set_level(level);
#endif
}

int32_t adapter_audio_get_virtual_status(void)
{
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
    return stereo_surround_status;
#else
    return false;
#endif    
}

void adapter_audio_set_virtual_status(int32_t status)
{
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
    stereo_surround_status = status;
#endif    
}

void adapter_audio_set_surround_onoff(int32_t onoff)
{
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
    audio_process_stereo_surround_onoff(onoff);
#endif    
}

void adapter_audio_freq_change_process(uint32_t freq)
{
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    a2dp_audio_sysfreq_boost_init(freq);
#endif
}

/**
 * @brief 获取音频编解码器类型
 * @return 返回表示音频编解码器类型的uint32_t值
 */
uint32_t adapter_audio_get_codec_type(void)
{
    return a2dp_get_codec_type();
}

uint32_t adapter_audio_get_sample_rate(void)
{
    return bt_get_sbc_sample_rate();
}

uint32_t adapter_audio_sysfreq_get(void)
{
    return (uint32_t)hal_sysfreq_get();
}

void adapter_audio_sysfreq_req(uint32_t user, uint32_t freq)
{
    app_sysfreq_req((enum APP_SYSFREQ_USER_T)user, (enum APP_SYSFREQ_FREQ_T)freq);
}

void adapter_audio_sysfreq_req_sco(uint8_t freq)
{
    app_sysfreq_req(APP_SYSFREQ_USER_BT_SCO, (enum APP_SYSFREQ_FREQ_T)freq);
}

uint8_t adapter_audio_is_sco_mode(void)
{
    return (is_sco_mode() == 1);
}

uint8_t adapter_audio_is_a2dp_mode(void)
{
    return (is_a2dp_mode() == 1);
}

uint8_t adapter_audio_count_straming_mobile_links(void)
{
    return app_bt_audio_count_straming_mobile_links();
}

void adapter_audio_tone_play(uint32_t id, uint8_t device_id)
{
#ifdef SDK_WITH_USER_PROGRAM
if(app_audio_is_init())
#endif
    media_PlayAudio((AUD_ID_ENUM)id, device_id);
}

void adapter_audio_tone_play_local(uint32_t id, uint8_t device_id)
{
#ifdef SDK_WITH_USER_PROGRAM
if(app_audio_is_init())
#endif
    media_PlayAudio_locally((AUD_ID_ENUM)id, device_id);
}

int adapter_audio_get_aud_id(void)
{
    return app_play_audio_get_aud_id();
}

void adapter_audio_set_jitter_buf_length(uint16_t target_ms)
{
    sbm_update_target_jitter_buf_length(target_ms);
}

//环境自适应接口
bool adapter_audio_noise_anc_open(void)
{
    return (app_voice_assist_noise_adapt_anc_open() == 0);
}

bool adapter_audio_noise_anc_close(void)
{
    return (app_voice_assist_noise_adapt_anc_close() == 0);
}

//FIR自适应接口
uint8_t adapter_audio_fir_anc_open(void)
{
#ifdef VOICE_ASSIST_FF_FIR_LMS
    return app_voice_assist_fir_lms_open();
#else
    return 0;
#endif
} 

uint8_t adapter_audio_fir_anc_close(void)
{
#ifdef VOICE_ASSIST_FF_FIR_LMS
    return app_voice_assist_fir_lms_close();
#else
    return 0;
#endif
}

bool adapter_audio_fir_is_runing(void)
{
#ifdef VOICE_ASSIST_FF_FIR_LMS
    return is_fir_lms_runing();
#else
    return false;
#endif
}

void adapter_audio_fir_set_cfg(void)
{
#ifdef VOICE_ASSIST_FF_FIR_LMS
    set_fir_cache();
#endif
}

void adapter_audio_a2dp_play(void)
{
    a2dp_handleKey(AVRCP_KEY_PLAY);
}

void adapter_audio_a2dp_pause(void)
{
    a2dp_handleKey(AVRCP_KEY_PAUSE);
}

void ota_a2dp_pause(void)
{
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PLAYING)
    {
        TRACE(1,"current device is PLAYING");
        a2dp_handleKey(AVRCP_KEY_PAUSE);
    }
}

bool adapter_audio_get_media_is_play(uint8_t status)
{
    uint8_t media_status = 0;
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (app_bt_audio_judge_is_pc_bydevid(device_id)) {
        TRACE(1,"current device is pc");
#if 0
        if (!curr_device->a2dp_streamming) {
            media_status = BTIF_AVRCP_MEDIA_PAUSED;
        } else {
            if (a2dp_audio_is_mute_frame(device_id)) {
                media_status = BTIF_AVRCP_MEDIA_PAUSED;
            }
            media_status = BTIF_AVRCP_MEDIA_PLAYING;
        }
#else
        if (status) {
            media_status = BTIF_AVRCP_MEDIA_PAUSED;
        } else {
            media_status = BTIF_AVRCP_MEDIA_PLAYING;
        }
#endif
    } else {
        media_status = curr_device->avrcp_playback_status;
        if (0 == curr_device->a2dp_streamming && media_status == BTIF_AVRCP_MEDIA_PLAYING) {
            media_status = BTIF_AVRCP_MEDIA_PAUSED;
        }
    }
    TRACE(2,"%s %d",__func__, media_status);
    if (media_status == BTIF_AVRCP_MEDIA_PLAYING) {
        return true;
    }

    return false;
}

bool adapter_audio_get_pc_is_pause(uint8_t status)
{
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (app_bt_audio_judge_is_pc_bydevid(device_id)) {
        if (!curr_device->a2dp_streamming && (0 == status)) {
            return true;
        } else if (1 == status) {
            return true;
        }
    }
    return false;
}

bool adapter_audio_get_is_device(void)
{
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();

    if (app_bt_audio_judge_is_pc_bydevid(device_id)) {
        return true;
    }
    return false;
}

int32_t adapter_audio_leak_detect_close(void)
{
#if defined (VOICE_ASSIST_CUSTOM_LEAK_DETECT)
    return app_voice_assist_custom_leak_detect_close();
#endif
    return 0;
}

int32_t adapter_audio_leak_detect_get_energy(void)
{
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
#if defined (VOICE_ASSIST_CUSTOM_LEAK_DETECT)
	return app_voice_assist_custom_get_energy();
#endif
#endif
	return 0;
}

uint8_t adapter_audio_app_get_detect_flag(void)
{
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
#if defined (VOICE_ASSIST_CUSTOM_LEAK_DETECT)
	return app_get_detect_flag();
#endif
#endif
	return 0;
}

void adapter_audio_app_set_detect_flag(uint8_t num)
{
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
#if defined (VOICE_ASSIST_CUSTOM_LEAK_DETECT)
	app_set_detect_flag(num);
#endif
#endif
}

void adapter_audio_app_stop_both_prompt_playing(void)
{
	app_stop_both_prompt_playing();
}

//volume
uint8_t adapter_audio_volume_abs_get(int id)
{
    return a2dp_abs_volume_get(id);
}

uint8_t adapter_audio_volume_local_get(int id)
{
    return a2dp_volume_local_get(id);
}

void adapter_audio_set_a2dp_current_abs_volume(int device_id, uint8_t volume)
{
    app_ibrt_if_set_a2dp_current_abs_volume(device_id, volume);
}

void adapter_audio_update_eq_cfg(void)
{
#if defined(PRODUCT_PM136) || defined(__SW_IIR_EQ_PROCESS__) || defined(PRODUCT_BO1165)
    bt_audio_update_eq_config();
#endif
}

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
void adapter_audio_anc_voice_open_close_wind(bool is_open)
{
    app_anc_voice_open_close_wind(is_open);
}
#endif

void adapter_audio_ldac_mute(void)
{
    user_af_codec_dac1_set_algo_gain(0);
}

void adapter_audio_ldac_mute_resume(void)
{
    user_af_codec_dac1_set_algo_gain(1.0);
}