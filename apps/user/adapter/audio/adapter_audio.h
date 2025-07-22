#ifndef __ADAPTER_AUDIO_H__
#define __ADAPTER_AUDIO_H__

#include <stdio.h>
#include <string.h>
#include "app_utils.h"
#include "hal_aud.h"

#define USER_MUSIC_FORMAT_SBC           (1u<<0)
#define USER_MUSIC_FORMAT_AAC           (1u<<1)
#define USER_MUSIC_FORMAT_OPUS          (1u<<2)
#define USER_MUSIC_FORMAT_SCALABL       (1u<<3)
#define USER_MUSIC_FORMAT_LHDC          (1u<<4)
#define USER_MUSIC_FORMAT_LDAC          (1u<<5)
#define USER_MUSIC_FORMAT_LC3           (1u<<6)
#define USER_MUSIC_FORMAT_LHDCV5        (1u<<7)

#ifdef PROVISIONAL_SYSFREQ_BOOST
#define USER_SYSFREQ_BOOST           APP_SYSFREQ_USER_APP_19        //需要使用一个没有其他地方使用的场景(APP_SYSFREQ_USER_APP_X)
#endif

#define USER_SAMPRATE_44100         AUD_SAMPRATE_44100
#define USER_SAMPRATE_48000         AUD_SAMPRATE_48000
#define USER_SAMPRATE_96000         AUD_SAMPRATE_96000
#define USER_ARRAY_SIZE             ARRAY_SIZE

enum USER_SYSFREQ_FREQ_T {
    USER_SYSFREQ_32K = APP_SYSFREQ_32K,
    USER_SYSFREQ_26M =  APP_SYSFREQ_26M,
    USER_SYSFREQ_52M =  APP_SYSFREQ_52M,
    USER_SYSFREQ_78M =  APP_SYSFREQ_78M,
    USER_SYSFREQ_104M = APP_SYSFREQ_104M,
    USER_SYSFREQ_208M = APP_SYSFREQ_208M,

    USER_SYSFREQ_FREQ_QTY =  APP_SYSFREQ_FREQ_QTY
};

#ifdef __cplusplus
extern "C" {
#endif
bool adapter_audio_anc_work_status(void);
uint8_t adapter_audio_get_anc_use_mode(void);
void adapter_audio_anc_sync_mode(uint8_t mode);
void adapter_audio_anc_switch_locally(uint8_t mode);

int adapter_audio_bass_enhancer_get_switch(void);
void adapter_audio_bass_enhancer_switch(bool onoff);

int adapter_audio_dolby_get_switch(void);
void adapter_audio_dolby_switch(bool onoff);

int adapter_audio_dynamic_boost_get_switch(void);
void adapter_audio_dynamic_boost_switch(int val);
void adapter_audio_dynamic_boost_set_level(uint8_t level);

int32_t adapter_audio_get_virtual_status(void);
void adapter_audio_set_virtual_status(int32_t status);
void adapter_audio_set_surround_onoff(int32_t onoff);

void adapter_audio_freq_change_process(uint32_t freq);
uint32_t adapter_audio_get_codec_type(void);
uint32_t adapter_audio_get_sample_rate(void);
uint32_t adapter_audio_sysfreq_get(void);
void adapter_audio_sysfreq_req(uint32_t user, uint32_t freq);
void adapter_audio_sysfreq_req_sco(uint8_t freq);
uint8_t adapter_audio_is_sco_mode(void);
uint8_t adapter_audio_is_a2dp_mode(void);
uint8_t adapter_audio_count_straming_mobile_links(void);

void adapter_audio_tone_play(uint32_t id, uint8_t device_id);
void adapter_audio_tone_play_local(uint32_t id, uint8_t device_id);
int adapter_audio_get_aud_id(void);

void adapter_audio_set_jitter_buf_length(uint16_t target_ms);

bool adapter_audio_noise_anc_open(void);
bool adapter_audio_noise_anc_close(void);

uint8_t adapter_audio_fir_anc_open(void);
uint8_t adapter_audio_fir_anc_close(void);
bool adapter_audio_fir_is_runing(void);
void adapter_audio_fir_set_cfg(void);

void adapter_audio_a2dp_play(void);
void adapter_audio_a2dp_pause(void);
bool adapter_audio_get_media_is_play(uint8_t status);
bool adapter_audio_get_pc_is_pause(uint8_t status);
bool adapter_audio_get_is_device(void);
void ota_a2dp_pause(void);

int32_t adapter_audio_leak_detect_close(void);
int32_t adapter_audio_leak_detect_get_energy(void);
uint8_t adapter_audio_app_get_detect_flag(void);
void adapter_audio_app_set_detect_flag(uint8_t num);
void adapter_audio_app_stop_both_prompt_playing(void);

//volume
uint8_t adapter_audio_volume_abs_get(int id);
uint8_t adapter_audio_volume_local_get(int id);
void adapter_audio_set_a2dp_current_abs_volume(int device_id, uint8_t volume);

void adapter_audio_update_eq_cfg(void);
void adapter_audio_anc_voice_open_close_wind(bool is_open);
void adapter_audio_ldac_mute(void);
void adapter_audio_ldac_mute_resume(void);
#ifdef __cplusplus
}
#endif
#endif


