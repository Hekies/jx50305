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
#include "audio_freq.h"
#include "user_debug.h"
#include "adapter_audio.h"
#include "system.h"
#include "user_audio.h"
#include "ux_main.h"
#include "bt.h"

/******************************music******************************/
#define ANC_ASSIST_UPDATE_SYSFREQ           //与app_anc_assist.c里面的同步开关

#define DOWN_CNT        (50)

static uint8_t last_latency_mode = 0;
static uint8_t freq_change_allow_flag = 0x00;
static uint8_t freq_down_cnt = DOWN_CNT;

#ifdef AUDIO_FREQ_SEARCH_CFG
MUSIC_FREQ_T music_scene_status = {0};
const MUSIC_FREQ_T musci_freq_cfg[] = {
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ON, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_26M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_26M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
 
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_AAC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},

    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ON, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_26M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_SBC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},

    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ON, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_52M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_OFF, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_OFF, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_SBC, ANC_ON, HD_MUSIC_OFF, DIRAC_ON, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},
    
    {USER_MUSIC_FORMAT_LDAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ANY, DYNAMIC_ON, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_LDAC, ANC_OFF, HD_MUSIC_OFF, DIRAC_ANY, DYNAMIC_ANY, VIRTUAL_ANY, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_LDAC, ANC_OFF, HD_MUSIC_ON, DIRAC_ANY, DYNAMIC_ANY, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_78M},
    {USER_MUSIC_FORMAT_LDAC, ANC_OFF, HD_MUSIC_ON, DIRAC_ANY, DYNAMIC_ANY, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},

    {USER_MUSIC_FORMAT_LDAC, ANC_ON, HD_MUSIC_ANY, DIRAC_ANY, DYNAMIC_ANY, VIRTUAL_OFF, APS_ANY, USER_SYSFREQ_104M},
    {USER_MUSIC_FORMAT_LDAC, ANC_ON, HD_MUSIC_ANY, DIRAC_ANY, DYNAMIC_ANY, VIRTUAL_ON, APS_ANY, USER_SYSFREQ_208M},
};
#else
static uint8_t last_anc_status = 0;
static uint8_t last_dirac_enable = 0;
static uint8_t last_dynamic_boost_enable = 0;
static uint8_t last_virtual_enable = 0;
#endif

/***************************************************************************
*函 数 名：audio_freq_for_music_adjust_allow
*功能描述：设置状态，用于判断是否立马切换主频，算法关闭的时候避免出现杂音需要
*          先关闭算法再切换主频
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_for_music_adjust_allow(uint8_t status)
{
    freq_change_allow_flag = status;
    freq_down_cnt = DOWN_CNT;
}

#if defined(AUDIO_FREQ_SEARCH_CFG)
uint32_t adapter_audio_sbc_player_reselect_freq(void)
{
    enum USER_SYSFREQ_FREQ_T freq = USER_SYSFREQ_26M; 
    uint8_t i = 0;
    uint8_t j = 0;
    uint8_t scene_total_num = ARRAY_SIZE(musci_freq_cfg);

    music_scene_status.scene.music_format = adapter_audio_get_codec_type(); 
    if (adapter_audio_get_sample_rate() > USER_SAMPRATE_48000) {
        music_scene_status.scene.hd_music_on_off = HD_MUSIC_ON;
    } else {
        music_scene_status.scene.hd_music_on_off = HD_MUSIC_OFF;
    }
    
    for (i = 0; i < scene_total_num; i++) {
        if (music_scene_status.data[0] == musci_freq_cfg[i].data[0]) {
            for (j = 1; j < SCENE_NUM; j++) {
                if((music_scene_status.data[j] != musci_freq_cfg[i].data[j]) && (musci_freq_cfg[i].data[j] != SCENE_ANY)) {
                    break;
                }
            }
            if (j == SCENE_NUM) {
                break;
            }
        }
    }
    if (i == scene_total_num) {
        USER_TRACE(1, "[%s] Not Scene", __func__);
    } else {
        freq = (USER_SYSFREQ_FREQ_T)musci_freq_cfg[i].scene.freq;
    }

#ifndef ANC_ASSIST_UPDATE_SYSFREQ
    if (adapter_audio_anc_work_status()) {
        freq = freq - 1;
    }
#endif

    if (audio_get_latency_mode()) {
        freq = USER_SYSFREQ_208M;
        TRACE(0,"latency_mode APP_SYSFREQ_208M TEST");
    }

    USER_TRACE(3, "[%s] codec_type:%d  freq:%d", __func__, adapter_audio_get_codec_type(), freq);
    return (uint32_t)freq;
}

/***************************************************************************
*函 数 名：audio_freq_update_status
*功能描述：更新当前场景状态(anc、低延时等的开关)
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_update_status(void)
{
    music_scene_status.scene.anc_on_off = adapter_audio_anc_work_status();
    music_scene_status.scene.dirac_on_off = audio_dirac_get_enable();
    music_scene_status.scene.dynamic_on_off = adapter_audio_dynamic_boost_get_switch();
    music_scene_status.scene.virtual_on_off = adapter_audio_get_virtual_status();
    music_scene_status.scene.aps_on_off = user_audio_get_aps_enable();
    last_latency_mode = audio_get_latency_mode();
}

/***************************************************************************
*函 数 名：audio_freq_for_music_dynamic_adjust
*功能描述：动态调整不同音乐场景的主频
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_for_music_dynamic_adjust(void)
{
    uint32_t freq = USER_SYSFREQ_26M;

    if (music_scene_status.scene.anc_on_off != adapter_audio_anc_work_status()
        || music_scene_status.scene.dirac_on_off != audio_dirac_get_enable()
        || last_latency_mode != audio_get_latency_mode()
        || music_scene_status.scene.aps_on_off != user_audio_get_aps_enable()
        || music_scene_status.scene.dynamic_on_off != adapter_audio_dynamic_boost_get_switch()
        || music_scene_status.scene.virtual_on_off != adapter_audio_get_virtual_status()) {
        if (music_scene_status.scene.anc_on_off != adapter_audio_anc_work_status() ||
            freq_change_allow_flag == 0x01) {
            audio_freq_update_status();
            freq = adapter_audio_sbc_player_reselect_freq();
            adapter_audio_freq_change_process(freq);
        } else if (freq_change_allow_flag == 0x00) {
            freq_down_cnt--;
            if (freq_down_cnt == 0) {
                freq_change_allow_flag = 0x01;
            }
        }
    }
}
#else
static enum USER_SYSFREQ_FREQ_T adapter_audio_reselect_freq_sbc(uint32_t sample_rate)
{
    enum USER_SYSFREQ_FREQ_T freq = USER_SYSFREQ_26M;

    if (adapter_audio_anc_work_status()) {
        freq = USER_SYSFREQ_52M;
        if (audio_dirac_get_enable()) {
            freq = USER_SYSFREQ_104M;
        }
        if ((adapter_audio_dynamic_boost_get_switch() && audio_dirac_get_enable())
            || adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_208M;
        }
    } else {
        if (audio_dirac_get_enable()) {
            freq = USER_SYSFREQ_78M;
        }
        if (adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_104M;
        }
        if ((adapter_audio_dynamic_boost_get_switch() || adapter_audio_get_virtual_status())
            && audio_dirac_get_enable()) {
            freq = USER_SYSFREQ_208M;
        }
    }

    return freq;
}

static enum USER_SYSFREQ_FREQ_T adapter_audio_reselect_freq_aac(uint32_t sample_rate)
{
    enum USER_SYSFREQ_FREQ_T freq = USER_SYSFREQ_26M;

    if (adapter_audio_anc_work_status()) {
        freq = USER_SYSFREQ_52M;
        if (adapter_audio_dynamic_boost_get_switch() && audio_dirac_get_enable()) {
            freq = USER_SYSFREQ_78M;
        }
        if (adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_104M;
        }
        if (adapter_audio_dynamic_boost_get_switch() &&
            audio_dirac_get_enable() && adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_208M;
        }
    } else {
        if (audio_dirac_get_enable()) {
            freq = USER_SYSFREQ_52M;
        }
        if ((adapter_audio_dynamic_boost_get_switch() && audio_dirac_get_enable())
            || adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_78M;
        }
        if (adapter_audio_get_virtual_status() && 
            (adapter_audio_dynamic_boost_get_switch() || audio_dirac_get_enable())) {
            freq = USER_SYSFREQ_104M;
        }
        if (adapter_audio_dynamic_boost_get_switch() &&
            audio_dirac_get_enable() && adapter_audio_get_virtual_status()) {
            freq = USER_SYSFREQ_208M;
        }
    }

    return freq;
}

static enum USER_SYSFREQ_FREQ_T adapter_audio_reselect_freq_ldac(uint32_t sample_rate)
{
    enum USER_SYSFREQ_FREQ_T freq = USER_SYSFREQ_26M;

    if (adapter_audio_anc_work_status()) {
        freq = USER_SYSFREQ_104M;
        if (adapter_audio_get_virtual_status() && (adapter_audio_get_virtual_status() || (sample_rate > USER_SAMPRATE_48000))) {
            freq = USER_SYSFREQ_208M;
        }
    } else {
        freq = USER_SYSFREQ_78M;
        if (adapter_audio_get_virtual_status() && adapter_audio_dynamic_boost_get_switch()) {
            freq = USER_SYSFREQ_104M;
        }
        if (adapter_audio_get_virtual_status() &&  (adapter_audio_get_virtual_status() || (sample_rate > USER_SAMPRATE_48000))) {
            freq = USER_SYSFREQ_208M;
        }
    }

    return freq;
}

uint32_t adapter_audio_sbc_player_reselect_freq(void)
{
    enum USER_SYSFREQ_FREQ_T freq = USER_SYSFREQ_26M; 
    uint32_t codec_type = adapter_audio_get_codec_type(); 
    uint32_t sample_rate = adapter_audio_get_sample_rate();

    switch(codec_type)
    {
        case USER_MUSIC_FORMAT_SBC: {
            freq = adapter_audio_reselect_freq_sbc(sample_rate);
        }
        break;
        case USER_MUSIC_FORMAT_AAC: {
            freq = adapter_audio_reselect_freq_aac(sample_rate);
        }
        break;
        case USER_MUSIC_FORMAT_LDAC: {
            freq = adapter_audio_reselect_freq_ldac(sample_rate);
        }
        break;
        default:
        break;
    }

    if (audio_get_latency_mode()) {
        freq = (freq < USER_SYSFREQ_104M) ? USER_SYSFREQ_104M : freq;
    }

#ifndef ANC_ASSIST_UPDATE_SYSFREQ
    if (adapter_audio_anc_work_status()) {
        freq = freq - 1;
    }
#endif

    USER_TRACE(3, "[%s] codec_type:%d  freq:%d", __func__, codec_type, freq);
    return (uint32_t)freq;
}

/***************************************************************************
*函 数 名：audio_freq_update_status
*功能描述：更新当前场景状态(anc、低延时等的开关)
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_update_status(void)
{
    last_anc_status = adapter_audio_anc_work_status();
    last_latency_mode = audio_get_latency_mode();
    last_dirac_enable = audio_dirac_get_enable();
    last_dynamic_boost_enable = adapter_audio_dynamic_boost_get_switch();
    last_virtual_enable = adapter_audio_get_virtual_status();
}

/***************************************************************************
*函 数 名：audio_freq_for_music_dynamic_adjust
*功能描述：动态调整不同音乐场景的主频
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_for_music_dynamic_adjust(void)
{
    uint32_t freq = USER_SYSFREQ_26M;

    if (last_anc_status != adapter_audio_anc_work_status()
        || last_dirac_enable != audio_dirac_get_enable()
        || last_latency_mode != audio_get_latency_mode()
        || last_dynamic_boost_enable != adapter_audio_dynamic_boost_get_switch()
        || last_virtual_enable != adapter_audio_get_virtual_status()) {
        if (last_anc_status != adapter_audio_anc_work_status() || freq_change_allow_flag == 0x01) {
			audio_freq_update_status();
            freq = adapter_audio_sbc_player_reselect_freq();
            adapter_audio_freq_change_process(freq);
        } else if (freq_change_allow_flag == 0x00) {
            freq_down_cnt--;
            if (freq_down_cnt == 0) {
                freq_change_allow_flag = 0x01;
            }
        }
    }
}
#endif
/******************************music******************************/

/******************************sco******************************/
#define FREQ_SCO_MASTER             USER_SYSFREQ_104M
#define FREQ_SCO_SLAVE              USER_SYSFREQ_78M
#define FREQ_SCO_STRAMING_TWO       USER_SYSFREQ_208M

static uint8_t sco_anc_status = 0;
static uint8_t old_straming_cnt = 0;

void audio_freq_for_sco_set_master_role(bool is_master)
{
    uint8_t freq = USER_SYSFREQ_78M;
    uint8_t local_state = 0;

    if (adapter_audio_is_sco_mode()) {
        if (audio_get_app_wear_check()) {
            local_state = ux_get_ear_wear_local_state();
        } else {
            local_state = !ux_get_ear_inbox_local_state();
        }

        if (is_master) {
            freq = FREQ_SCO_MASTER;
            USER_TRACE(1, "[%s] SCO_MASTER", __func__);
        } else {
            freq = FREQ_SCO_SLAVE;
            USER_TRACE(1, "[%s] SCO_SLAVE", __func__);
        }

        if (sco_anc_status && local_state && (0 == ux_get_ear_inbox_local_state())) {
            adapter_audio_anc_voice_open_close_wind(is_master);
            USER_TRACE(1, "[%s] ANC ON", __func__);
        } else {
            USER_TRACE(1, "[%s] ANC OFF", __func__); 
        }

        if (adapter_audio_count_straming_mobile_links() > 1) {
            freq = FREQ_SCO_STRAMING_TWO;
        }
        USER_TRACE(2, "[%s] sco_freq:%d", __func__, freq);
        adapter_audio_sysfreq_req_sco(freq);
    }
}

void audio_freq_for_sco_set_freq(void)
{
    audio_freq_for_sco_set_master_role(TWS_SLAVE_ROLE != bt_get_tws_role());
    old_straming_cnt = adapter_audio_count_straming_mobile_links();
}

void audio_freq_for_sco_set_freq_anc(uint8_t status)
{
    sco_anc_status = status;
    audio_freq_for_sco_set_master_role(TWS_SLAVE_ROLE != bt_get_tws_role());
}

/***************************************************************************
*函 数 名：audio_freq_for_sco_dynamic_adjust
*功能描述：动态调整通话场景的主频
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_for_sco_dynamic_adjust(void)
{
    if (old_straming_cnt != adapter_audio_count_straming_mobile_links()) {
        audio_freq_for_sco_set_freq();
    }
}

void audio_freq_sco_resume_anc_wind(void)
{
    if (adapter_audio_anc_work_status() && (TWS_SLAVE_ROLE != bt_get_tws_role())) {
        adapter_audio_anc_voice_open_close_wind(false);
    }
}
/******************************sco******************************/


#ifdef PROVISIONAL_SYSFREQ_BOOST
#define HOLD_FREQUENCY_TIMER_DELAY_TIME_MS  (1000)
#define HOLD_FREQUENCY_TIMER_MAX  (20)

typedef struct
{
	uint8_t user;
	enum USER_SYSFREQ_FREQ_T freq;
	uint8_t freq_count[HOLDFREQ_SET_NUM];
} APP_HOLD_FREQ_T;

static APP_HOLD_FREQ_T hold_freq;

static void audio_freq_frequency_run_timehandler(void)
{
    USER_TRACE(3, "frequency_run_timehandler FREQ_52M_cnt=%d,FREQ_104M_cnt=%d,FREQ_208M_cnt=%d",
		hold_freq.freq_count[HOLDFREQ_52M], hold_freq.freq_count[HOLDFREQ_104M], hold_freq.freq_count[HOLDFREQ_208M]);

	enum USER_SYSFREQ_FREQ_T act_freq = (USER_SYSFREQ_FREQ_T)adapter_audio_sysfreq_get();

	for (int i = 0; i < HOLDFREQ_SET_NUM; i++) {
		if (hold_freq.freq_count[i] > 0) {
			hold_freq.freq_count[i]--;
		}
	}
	
	if (hold_freq.freq_count[HOLDFREQ_208M] > 0) {
		if (hold_freq.freq != USER_SYSFREQ_208M || act_freq != USER_SYSFREQ_208M) {
			hold_freq.freq = USER_SYSFREQ_208M;
			USER_TRACE(1, "frequency_run_timehandler:hold frequency to %d", hold_freq.freq);
			adapter_audio_sysfreq_req(hold_freq.user, hold_freq.freq);
		}
	} else if (hold_freq.freq_count[HOLDFREQ_104M] > 0) {
		if (hold_freq.freq != USER_SYSFREQ_104M) {
			hold_freq.freq = USER_SYSFREQ_104M;
			USER_TRACE(1, "frequency_run_timehandler:hold frequency to %d", hold_freq.freq);
			adapter_audio_sysfreq_req(hold_freq.user, hold_freq.freq);
		}
	} else if (hold_freq.freq_count[HOLDFREQ_52M] > 0) {
		if (hold_freq.freq != USER_SYSFREQ_52M) {
			hold_freq.freq = USER_SYSFREQ_52M;
			USER_TRACE(1, "frequency_run_timehandler:hold frequency to %d", hold_freq.freq);
			adapter_audio_sysfreq_req(hold_freq.user, hold_freq.freq);
		}
	} else {
		USER_TRACE(1, "release hold frequency");
		hold_freq.freq = USER_SYSFREQ_32K;
		adapter_audio_sysfreq_req(hold_freq.user, hold_freq.freq);
	}

    user_timer_ctrl_stop((uint32_t)audio_freq_frequency_run_timehandler);
    for (int i = 0; i < HOLDFREQ_SET_NUM; i++) {
		if (hold_freq.freq_count[i] > 0) {
	        user_timer_ctrl_start(HOLD_FREQUENCY_TIMER_DELAY_TIME_MS, (uint32_t)audio_freq_frequency_run_timehandler, 0, 0, 0);
            break;
		}
	}
}

void audio_freq_frequency_run_timer_create(void)
{
	hold_freq.user = USER_SYSFREQ_BOOST;
	hold_freq.freq = USER_SYSFREQ_32K;
	for (int i = 0; i < HOLDFREQ_SET_NUM; i++) {
		hold_freq.freq_count[i] = 0;
	}
}

/***************************************************************************
*函 数 名：audio_freq_frequency_run_timer_start
*功能描述：临时提频调用接口
*输入参数：
*返 回 值：
*修改记录：
****************************************************************************/
void audio_freq_frequency_run_timer_start(enum HOLD_FREQ_SET ratio, uint8_t time_s)
{
    enum USER_SYSFREQ_FREQ_T setfreq = USER_SYSFREQ_26M;
    enum USER_SYSFREQ_FREQ_T act_freq = (USER_SYSFREQ_FREQ_T)hal_sysfreq_get();

	//now it only support freq 52M / 104M / 208M.
	if ((ratio >= HOLDFREQ_SET_NUM) || time_s == 0) {
		USER_TRACE(2,"hold frequency is invalid. ratio=%d,time_s=%d",ratio,time_s);
		return ;
	}

	//max timeset 10s
	if (time_s >= HOLD_FREQUENCY_TIMER_MAX) {
        time_s = HOLD_FREQUENCY_TIMER_MAX;
    }

	if (ratio == HOLDFREQ_52M) {
		setfreq = USER_SYSFREQ_52M;
	} else if (ratio == HOLDFREQ_104M) {
		setfreq = USER_SYSFREQ_104M;
	} else if (ratio == HOLDFREQ_208M) {
		setfreq = USER_SYSFREQ_208M;
	}

	if (time_s > hold_freq.freq_count[ratio]) {
		hold_freq.freq_count[ratio] = time_s;
	}
	
	if (hold_freq.freq >= setfreq && act_freq >= setfreq) {
        return;
    }	

    hold_freq.user = USER_SYSFREQ_BOOST;
    hold_freq.freq = setfreq;
    USER_TRACE(1, "timer_start:hold frequency to %d", setfreq);
    adapter_audio_sysfreq_req(hold_freq.user, hold_freq.freq);
	user_timer_ctrl_stop((uint32_t)audio_freq_frequency_run_timehandler);
	user_timer_ctrl_start(HOLD_FREQUENCY_TIMER_DELAY_TIME_MS, (uint32_t)audio_freq_frequency_run_timehandler, 0, 0, 0);
}

#ifdef SDK_WITH_USER_PROGRAM
#if defined(PRODUCT_PM136)
void ux_dynamic_change_freq(void)
{
    uint32_t ux_change_freq = APP_SYSFREQ_32K;
    if (audio_a2dp_get_dynamic_audio_mode() == AUDIO_DYNAMIC_MODE_BASS) {
        ux_change_freq = APP_SYSFREQ_104M;
    } else {
        ux_change_freq = APP_SYSFREQ_208M;
    }
    if (audio_a2dp_get_is_ldac_mode()) {
        ux_change_freq = APP_SYSFREQ_208M;
    }
    adapter_audio_freq_change_process(ux_change_freq);
}
#endif
#endif
#endif

