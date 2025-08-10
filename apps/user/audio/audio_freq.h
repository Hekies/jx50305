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
#ifndef __AUDIO_FREQ_H__
#define __AUDIO_FREQ_H__

#include "stdint.h"

#if defined(AUDIO_FREQ_SEARCH_CFG)
#define SCENE_NUM       (7)
#define SCENE_ANY       (2)
enum ANC_ON_OFF_T{
    ANC_OFF = 0,
    ANC_ON,
    ANC_ANY,
};

enum HD_MUSIC_ON_OFF_T{
    HD_MUSIC_OFF = 0,
    HD_MUSIC_ON,
    HD_MUSIC_ANY,
};

enum DIRAC_ON_OFF_T{
    DIRAC_OFF = 0,
    DIRAC_ON,
    DIRAC_ANY,
};

enum DYNAMIC_ON_OFF_T{
    DYNAMIC_OFF = 0,
    DYNAMIC_ON,
    DYNAMIC_ANY,
};

enum VIRTUAL_ON_OFF_T{
    VIRTUAL_OFF = 0,
    VIRTUAL_ON,
    VIRTUAL_ANY,
};

enum APS_ON_OFF_T{
    APS_OFF = 0,
    APS_ON,
    APS_ANY,
};

typedef union {
    uint8_t data[SCENE_NUM+1];
    struct {
        uint8_t music_format;
        uint8_t anc_on_off;
        uint8_t hd_music_on_off;
        uint8_t dirac_on_off;
        uint8_t dynamic_on_off;
        uint8_t virtual_on_off;
        uint8_t aps_on_off;
        uint8_t freq;
    } scene;
} MUSIC_FREQ_T;
#endif

#ifdef PROVISIONAL_SYSFREQ_BOOST
enum HOLD_FREQ_SET {
    HOLDFREQ_52M,
    HOLDFREQ_104M,
    HOLDFREQ_208M,
    HOLDFREQ_SET_NUM,
};
#endif

#ifdef __cplusplus
extern "C" {
#endif
void audio_freq_update_status(void);
void audio_freq_for_music_adjust_allow(uint8_t status);
uint32_t adapter_audio_sbc_player_reselect_freq(void);
void audio_freq_for_music_dynamic_adjust(void);

void audio_freq_for_sco_set_master_role(bool is_master);
void audio_freq_for_sco_set_freq(void);
void audio_freq_for_sco_set_freq_anc(uint8_t status);
void audio_freq_for_sco_dynamic_adjust(void);
void audio_freq_sco_resume_anc_wind(void);

#ifdef PROVISIONAL_SYSFREQ_BOOST
void audio_freq_frequency_run_timer_create(void);
void audio_freq_frequency_run_timer_stop(void);
void audio_freq_frequency_run_timer_start(enum HOLD_FREQ_SET ratio, uint8_t time_s);
#endif
#ifdef SDK_WITH_USER_PROGRAM
#if defined(PRODUCT_PM136)
void ux_dynamic_change_freq(void);
#endif
#endif
#ifdef __cplusplus
}
#endif
#endif