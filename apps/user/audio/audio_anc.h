#ifndef __AUDIO_ANC_H__
#define __AUDIO_ANC_H__

#include "stdint.h"

typedef enum {
    USER_ANC_SWITCH_WEAR = 0,
    USER_ANC_SWITCH_KEY,	
    USER_ANC_SWITCH_APP,
} USER_ANC_SWITCH_T;

typedef enum {
    USER_ANC_MODE_OFF = 0,
    USER_ANC_MODE_STRONG,	//强降噪
    USER_ANC_MODE_THROUGH,	//透传
    USER_ANC_MODE_NORMAL,	//中降噪
    USER_ANC_MODE_WEAK,	    //弱降噪
    USER_ANC_MODE_QUITE,	//自适应
    USER_ANC_MODE_FIR,      //FIR
} USER_ANC_MODE_T;

#ifdef __cplusplus
extern "C" {
#endif
uint8_t audio_anc_mode_converted_to_app(uint8_t anc_mode);
void audio_anc_mode_print_log(void);
void audio_anc_set_anc_key_type(uint8_t type);
void audio_anc_switch_handler(uint8_t mode, bool is_sync);
void audio_anc_tone_play_start(void);
void audio_anc_tone_set_end(void);
void audio_anc_tws_sync_process(uint8_t* p_buff, uint16_t length);
void audio_anc_switch(uint8_t type);
void audio_anc_wear_box(bool is_wear);
void audio_anc_tws_connect_sync_mode(void);
// 环境自适应
void audio_anc_adapt_set_mode_handler(uint8_t mode);
void audio_anc_adapt_mode_default(bool onoff);
bool audio_anc_adapt_onoff_process(uint8_t mode);
void audio_anc_set_adapt_onoff(bool onoff);
bool audio_anc_get_adapt_onoff(void);
//FIR自适应
void audio_anc_fir_set_test_anc(bool status);
void audio_anc_fir_stop_delay(uint8_t aud_id);
void audio_anc_fir_tone_resume_delay(void);
bool audio_anc_fir_process(uint8_t anc_mode);
void audio_anc_strong_fir_set_cfg(uint8_t anc_mode);
void audio_anc_fir_test_fail_sync_send(void);
bool audio_anc_switch_mode_impl_handle(uint8_t *mode);

void audio_anc_check_ear_process(uint8_t status);
uint8_t audio_anc_get_mode_to_app(void);
void audio_anc_app_set_process(uint8_t app_noise);
void audio_anc_cfg_init(void);

void audio_anc_factory_test(USER_ANC_MODE_T mode);
USER_ANC_MODE_T audio_anc_get_factory_test(void);

void audio_anc_close_anc_for_app(uint8_t is_sync);
void audio_anc_resume_anc_for_app(uint8_t is_sync);
#ifdef APS_ENABLE
void audio_anc_set_aps_is_start(bool is_start);
void audio_anc_set_is_switching(bool is_switch);
bool audio_anc_get_is_switching(void);
void audio_anc_aps_stop_fir(void);
#endif
#ifdef __cplusplus
}
#endif
#endif


