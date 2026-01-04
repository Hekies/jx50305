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
#ifndef __USER_AUDIO_H__
#define __USER_AUDIO_H__

#include "stdint.h"

#ifdef PRODUCT_NT24232
#define EQ_CUSTOM_MODE_DEFAULT     (0)
#elif PRODUCT_NT24241
#define EQ_CUSTOM_MODE_DEFAULT     (3)
#elif PRODUCT_LAVA
#define EQ_CUSTOM_MODE_DEFAULT     (3)
#elif defined(PRODUCT_PM136)
#define EQ_CUSTOM_MODE_DEFAULT     (7)
#elif defined(PRODUCT_BO1165)
#define EQ_CUSTOM_MODE_DEFAULT     (7)
#else
#define EQ_CUSTOM_MODE_DEFAULT     (3)
#endif
#define FACTORY_IIR_PARAM_NUM      (6)

typedef enum {
    MIC_TEST_NORMAl,
    MIC_TEST_TALK,
    MIC_TEST_FF,
    MIC_TEST_FB,
} factory_mic_code_e;

typedef enum {
    LOOP_TEST_OFF,
    LOOP_TEST_TALK,
    LOOP_TEST_FF,
} factory_loop_code_e;
    
typedef enum {
#ifdef PRODUCT_NT24241
    SNDP_ANC_MODE_OFF = 0,
    SNDP_ANC_MODE_STRONG,
	SNDP_ANC_MODE_MID,
    SNDP_ANC_MODE_TRANSPARENCYORWEAK,
#else
    SNDP_ANC_MODE_OFFORMIDDLE = 0,
    SNDP_ANC_MODE_STRONG,
    SNDP_ANC_MODE_TRANSPARENCYORWEAK,
#endif
} SNDP_ANC_MODE_E;

typedef enum {
    AUTO_PLAY_INIT = 0,
    AUTO_PLAY_START,
    AUTO_PLAY_STOP,
} AUTO_PLAY_STATUE_E;

typedef enum {
    PLAY_SYNC_TYPE_STATUS = 1,
    PLAY_SYNC_TYPE_MASTER,
} PLAY_SYNC_TYPE_E;

typedef enum {
    MUTE_TYPE_NULL = 0,
    MUTE_TYPE_MUSIC,
    AUTO_PLAY_SCO,
    AUTO_PLAY_TONE,
} MUTE_TYPE_E;

typedef enum
{
    EQ_MODE_DIRAC = 0,
    EQ_MODE_ROCK = 1,
    EQ_MODE_ELECTRONIC = 2,
    EQ_MODE_POP = 3,
    EQ_MODE_ENHANCE_VOCALS = 4,
    EQ_MODE_CLASSICAL = 5,
    EQ_MODE_CUSTOM = 6,
    EQ_MODE_BYPASS = 7,
#ifdef PRODUCT_BO1165
    EQ_MODE_BASS_BOOST = 8,
    EQ_MODE_BASS_IS_ATTENUATED = 9,
    EQ_MODE_BALLAD = 10,
    EQ_MODE_TREBLE_BOOST = 11,
    EQ_MODE_DEFAULT = 12,
#elif defined(PRODUCT_PM136)
    EQ_MODE_TREBLE_BOOST = 8,   // 高音增强
    EQ_MODE_HIFI = 9,           // hifi现场
    EQ_MODE_ORIGINAL = 10,      // 原声
    EQ_MODE_JAZZ = 11,          // 爵士
    EQ_MODE_BASS_BOOST = 12,    // 澎湃低音
    EQ_MODE_SOUND_BY_BOSE = 13, // BOSE
    EQ_MODE_BASEUS_LDAC = 14,   // LDAC
    EQ_MODE_DOLBY_MUSIC = 1,
    EQ_MODE_DOLBY_MOVIE = 2,
    EQ_MODE_BASEUS_CLASSICAL = 7, // 倍思经典
    EQ_MODE_BASEUS_LOW_POWER = 7, // 增强模式用 倍思经典
    EQ_MODE_VOCAL_BOOST = 16, // 人声增强
    EQ_MODE_INVAIL = 0xFF,
#endif
} EQ_MODE_E;

typedef enum {
    USER_FIR_CLOSE = 0,
    USER_FIR_OPEN,
} USER_FIR_SET_T;

typedef enum {
    USER_DIRAC_CLOSE = 0,
    USER_DIRAC_OPEN,
} USER_DIRAC_SET_T;

typedef enum {
    USER_DYNAMIC_CLOSE = 0,
    USER_DYNAMIC_OPEN,
} USER_DYNAMIC_SET_T;

typedef enum {
    FACTORY_EQ_BYPASS_CLOSE = 0,
    FACTORY_EQ_BYPASS_OPEN,
} FACTORY_EQ_BYPASS_T;

#pragma pack(1)
typedef struct {
    uint32_t type;
    float    gain;
    float    fc;
    float    Q;
} FACTORY_IIR_T;

#ifdef SDK_WITH_USER_PROGRAM
typedef enum {
    DOLBY_NOT_NEED_DELAY = 0,
    DOLBY_NEED_DELAY,
}DOLBY_DELAY_OPEN_MODE_T;

typedef enum{
    DOLBY_OFF = 0,
    DOLBY_ON,
}DOLBY_SWITCH_MODE_T;

typedef enum {
    AUDIO_CODE_MODE_NONE = 0,
    AUDIO_CODE_MODE_DOLBY,
    AUDIO_CODE_MODE_DRC,
    AUDIO_CODE_MODE_LDAC,
    AUDIO_CODE_MODE_LDAC_DRC,
} AUDIO_CODE_MODE_T;

typedef enum {
    AUDIO_DOLBY_MODE_CLOSE = 0,
    AUDIO_DOLBY_MODE_MUSIC,
    AUDIO_DOLBY_MODE_MOVIE
} AUDIO_DOLBY_MODE_T;

typedef enum {
    AUDIO_DYNAMIC_EQ_SWITCH_OFF = 0,
    AUDIO_DYNAMIC_EQ_SWITCH_ON,
} AUDIO_DYNAMIC_EQ_SWITCH_T;

typedef enum {
    AUDIO_DYNAMIC_MODE_CLOSE,
    AUDIO_DYNAMIC_MODE_BASS,
    AUDIO_DYNAMIC_MODE_BALANCE,
    AUDIO_DYNAMIC_MODE_BYPASS,
} AUDIO_DRC_MODE_T;
#endif

#ifdef SDK_WITH_USER_PROGRAM
typedef enum {
    AUDIO_SW_EQ_NORMAL = 0,
    AUDIO_SW_EQ_BASS,
    AUDIO_SW_EQ_BALANCE,
}AUDIO_EQ_CUSTOM_TYPE_T;
#endif

typedef struct {
    float gain0;
    float gain1;
    int num;
    FACTORY_IIR_T param[FACTORY_IIR_PARAM_NUM];
} FACTORY_IIR_CFG_T;
#pragma pack()

typedef enum {
    SNDP_LICENSE_FAIL = 0,
    SNDP_LICENSE_PASS,
} SNDP_LICENSE_T;

typedef enum {
    DOLBY_AUDIO_NOT_INIT = 0,
    DOLBY_AUDIO_INIT,
} DOLBY_AUDIO_INIT_T;

typedef enum {
    LDAC_SWITCH_NOT_ONGOING = 0,
    LDAC_SWITCH_ONGOING,
} LDAC_SWITCH_T;
	
#ifdef __cplusplus
extern "C" {
#endif

void iot_ctrl_app_set_ear_reboot_flag(bool reboot_flag);
factory_mic_code_e audio_sco_get_factory_select_mic(void);
void audio_sco_set_factory_select_mic(factory_mic_code_e mic);
#ifdef SDK_WITH_USER_PROGRAM
void SetMicResponse(uint8_t mic);
#endif
void audio_sco_slave_txproc_pass(void);
bool audio_sco_get_slave_pass(void);
void audio_sco_set_role_switch_prepare_status(bool pre_role_switch);
uint32_t audio_sco_role_switch_handler_ind(void);
void audio_sco_role_switch_sync_process(uint8_t* p_buff, uint16_t length);
#if defined(SPEECH_TX_THIRDPARTY_SNDP)
void audio_sco_set_sndp_anc_mode(uint8_t anc_mode);
SNDP_ANC_MODE_E audio_sco_get_sndp_anc_mode(void);
#endif

void audio_dirac_set_enable(bool enable);
bool audio_dirac_get_enable(void);

uint32_t audio_a2dp_get_dma_size(void);
uint32_t audio_a2dp_get_latency_time(uint32_t codec_tyepe);
void audio_a2dp_latency_mode_process(void);
bool audio_a2dp_get_is_ldac_mode(void);
void audio_set_nt_game_mode(bool enable, uint8_t device_id);
uint8_t audio_get_nt_game_mode_device_id(void);
void audio_set_app_latency_mode(bool status);
bool audio_get_latency_mode(void);
void audio_set_latency_play_tone(bool status);
bool audio_get_latency_play_tone(void);
void ux_sync_close_latency(void);

void audio_set_eq_mode_change(bool is_allow);
bool audio_get_eq_mode_change(void);
void audio_set_eq_mode_for_vol_change(bool is_allow);
bool audio_get_eq_mode_for_vol_change(void);
uint8_t audio_get_nv_dynamic_level(void);
uint8_t audio_get_nv_eq_mode(void);
uint8_t* audio_get_eq_iir_cfg(void);
#ifdef PRODUCT_PM136
uint8_t audio_get_nv_low_power_mode(void);
uint8_t audio_get_app_cywee_algo_check(void);
uint8_t audio_get_app_call_increase_check(void);
#endif
bool audio_get_app_wear_check(void);
void audio_auto_play_sync_status_send(void);
void ux_tone_wear_connect_tws_connect_sync(void);
void audio_auto_play_sync_process(uint8_t* p_buff, uint16_t length);
void audio_control_a2dp_status(uint8_t type);
void audio_control_a2dp_resume_init(void);
void audio_control_wear_tone_resume_play(void);
void audio_control_pc_sync_play_status(bool is_play);

void audio_dynamic_level_set_process(uint8_t onoff, uint8_t level);
void audio_virtual_surround_set_process(uint8_t onoff);

void audio_sound_algorithms_init(void);

void audio_mute_process(uint8_t *buf, uint32_t len, uint8_t type);

uint8_t audio_factory_fir_anc_set(USER_FIR_SET_T type);
uint8_t audio_factory_fir_anc_get(void);
void audio_factory_dynamic_boost_switch_set(USER_DYNAMIC_SET_T type);
USER_DYNAMIC_SET_T audio_factory_dynamic_switch_get(void);
void audio_factory_dirac_switch_set(USER_DIRAC_SET_T type);
USER_DIRAC_SET_T audio_factory_dirac_switch_get(void);
void audio_factory_eq_bypass_set(FACTORY_EQ_BYPASS_T onoff);
FACTORY_EQ_BYPASS_T audio_factory_eq_bypass_get(void);
SNDP_LICENSE_T audio_factory_get_sndp_license(void);
void audio_capsensor_freq_temp(void);

void audio_restore_factory_tws_recv_handle(uint8_t* p_buff, uint16_t length);

void audio_set_open_siri_flag(uint8_t status);
uint8_t audio_get_open_siri_flag(void);
#ifdef AGING_TEST
void at_audio_status_ctrl(bool enable);
#endif

#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
void audio_set_spatial_audio_onoff(uint8_t status);
#endif
uint8_t audio_get_spatial_audio_onoff(void);
void audio_set_spatial_audio_is_support(uint8_t status, uint8_t device_id);
uint8_t audio_get_spatial_audio_is_support(void);
uint8_t audio_get_spatial_audio_device(void);
void audio_sco_to_a2dp_mute_timer_start(void);
void audio_set_sco_to_a2dp_mute_flag(uint8_t flag);
uint8_t audio_get_sco_to_a2dp_mute_flag(void);
void audio_set_sco_to_a2dp_mute_cnt(uint8_t cnt);

void user_audio_mode_print_log(void);
void audio_set_cur_spatial_device_id(uint8_t id);
uint8_t audio_get_cur_spatial_device_id(void);
uint8_t audio_get_spatial_audio_is_match(uint8_t id);

void user_audio_set_aps_enable(uint8_t is_enable);
uint8_t user_audio_get_aps_enable(void);
uint8_t audio_set_a2dp_volume_default(uint8_t cur_volume, uint8_t device_id);

#if defined(SDK_WITH_USER_PROGRAM) && (defined(PRODUCT_PM136) || defined(PRODUCT_BO1165))
void dynamic_audio_set_running(bool set_one_time);
bool dynamic_audio_get_running(void);
void ux_dynamic_eq_mode(void);
void ux_set_dynamic_audio_eq(void);
void audio_dyn_mute_set(uint32_t ms);
#ifdef PRODUCT_BO1165
void audio_dyn_mute_set2(uint32_t ms);
#endif
bool audio_dyn_mute_get(void);
void dynamic_audio_set_flag(uint8_t is_running);
uint8_t dynamic_audio_get_flag(void);
uint8_t audio_dolby_process_delay_get_mode(void);
void audio_dolby_process_delay_set_mode(AUDIO_DOLBY_MODE_T mode);
#endif
#ifdef PRODUCT_PM136
bool audio_get_app_battery_saver_mode(void);
void audio_set_app_battery_saver_mode(bool mode);
#endif
void audio_mode_running_set(AUDIO_CODE_MODE_T audio_mode);

//获取当前APP设置的杜比音效模式
AUDIO_DOLBY_MODE_T dolby_get_current_mode(void);
//设置延时打开杜比音频；true延时开启杜比；false不延时开启杜比
void audio_set_delay_open_dolby_flag(bool need_delay);
bool audio_get_delay_open_flag(void);

//设置dolby模式
void audio_set_dolby_mode(AUDIO_DOLBY_MODE_T mode);
void audio_dolby_mode_sync_process(uint8_t* p_buff, uint16_t length);
void audio_dolby_mode_sync_send(void);
#if defined(PRODUCT_BO1165)
//设置动态eq开关
void audio_set_dynamic_eq_switch(bool is_switch);
bool audio_get_dynamic_eq_switch(void);
void audio_dynamic_eq_sync_process(uint8_t* p_buff, uint16_t length);
#endif

//设置动态音效模式
void audio_set_dynamic_audio_mode(AUDIO_DRC_MODE_T mode);
uint8_t audio_a2dp_get_dynamic_audio_mode(void);
void audio_drc_mode_sync_process(uint8_t* p_buff, uint16_t length);

#if defined(A2DP_LDAC_ON)
//LDAC开关
void audio_ldac_codec_switch(uint8_t ldac_codec_mode);
bool audio_get_ldac_is_switching(void);
#endif /*A2DP_LDAC_ON*/
void user_app_clear_reset(void);

#if defined(PRODUCT_PM136)
typedef enum {
    UX_AVRCP_PLAYBACK_UNKNOW = 0x00,
    UX_AVRCP_PLAYBACK_PLAYING = 0x01,
    UX_AVRCP_PLAYBACK_PAUSE = 0x02,
}UX_AVRCP_PLAYBACK_STATUS;

void ux_set_avrcp_playback_status(uint8_t status);
uint8_t ux_get_avrcp_playback_status(void);
void ux_set_resume_music_flag(bool need_resume);
bool ux_get_resume_music_flag(void);
void ux_dolby_eq_mode(void);
#endif
bool iot_ctrl_app_get_ear_reboot_flag(void);
#ifdef __cplusplus
}
#endif
#endif