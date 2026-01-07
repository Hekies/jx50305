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

#include "stdio.h"
#include "ux_tone.h"
#include "adapter_audio.h"
#include "bt.h"
#include "user_audio.h"
#include "audio_freq.h"
#include "audio_anc.h"
#include "system.h"
#include "ux_main.h"
#include "tws_msg_sync.h"
#include "app_user.h"
#include "app_tws_ibrt.h"
#include "ux_bt.h"
#include "app_bt.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif
#include "bts_core_conn.h"
#include "ux_app_protocol_manager.h"
#include "gsensor.h"

#define UX_TONE_DEBUG_OPEN
#define UX_TONE_LOW_BAT_WEAR_MS             (3000)
#define UX_TONE_WEAR_DELAY_MS               (200)
#define UX_TONE_WEAR_DELAY_MS_TWS           (500)
#define UX_TONE_BEYOND_DISTANCE_PROMPT_MS   (2000)
#define UX_TONE_DIS_DELAY_MS                (200)
#define UX_TONE_TOUCH_MS                    (400)
#define UX_TONE_LOWBAT_DELAY_MS             (5*60*1000)

#define VOLUME_LEVEL_MIN                    (0)
#define VOLUME_LEVEL_MAX                    (16)

#define UX_TONE_KEY_EVENT_DOUBLECLICK       (9)
#define UX_TONE_KEY_EVENT_TRIPLECLICK       (10)

#define UX_TONE_BT_DEVICE_NUM               (2)

#ifdef UX_TONE_DEBUG_OPEN
#define TONE_TRACE(n, s, ...)      TRACE(n, "[UX_TONE]" s, ##__VA_ARGS__)
#else
#define TONE_TRACE(...)
#endif

static POSSIBLY_UNUSED char *wear_status_s[2] = {
    "wear peer",
    "wear local",
};

typedef enum {
    USER_AUD_ID_POWER_OFF = 0x01,
    USER_AUD_ID_BT_CALL_INCOMING_CALL = 0x15,
    USER_AUD_ID_BT_CONNECTED = 0x1B,
    USER_AUD_ID_BT_DIS_CONNECT = 0x1C,
    USER_AUD_ID_CUSTOM_LEAK_DETECT = 0x2E,
    USER_AUD_ID_BT_VOL_UP = 0x30,
    USER_AUD_ID_BT_VOL_DOWN = 0x31,
    USER_AUD_ID_BT_VOL_MIN = 0x32,
    USER_AUD_ID_BT_VOL_MAX = 0x33,
    USER_AUD_ID_BT_BAT_LOW = 0x34,
    USER_AUD_ID_BT_WHERE_AM_I = 0x35,
    USER_AUD_ID_BT_ANC_ON = 0x36,
    USER_AUD_ID_BT_ANC_OFF = 0x37,
    USER_AUD_ID_BT_ON_EAR = 0x38,
    USER_AUD_ID_BT_DIRAC = 0x39,
    USER_AUD_ID_BT_DOUBLEKEY = 0x3A,
    USER_AUD_ID_BT_TRIPLEKEY = 0x3B,
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    USER_AUD_ID_POWER_ON_DU = 0x3C,
    USER_AUD_ID_BT_CONNECTED_DU = 0x3D,
    USER_AUD_ID_BT_DIS_CONNECT_DI = 0x3E,
    USER_AUD_ID_LOW_LATENCY_ON_DU = 0x3F,
    USER_AUD_ID_LOW_LATENCY_OFF_DU = 0x40,
    USER_AUD_ID_BASS_ENHANCER_DU = 0x41,
    USER_AUD_ID_BAT_LOW_DI = 0x42,
    USER_AUD_ID_POWER_OFF_DU = 0x43,
    USER_AUD_ID_PUMPWATER_DU = 0x44,
#endif
#ifdef AGING_TEST
    USER_AUD_ID_BT_PINK_NOISE = 0x3C,
#endif
#ifdef PRODUCT_LAVA
    USER_AUD_ID_BT_PAIRING = 0x3D,
    USER_AUD_ID_BT_FACTORY_RESER = 0x3E,
#endif
} USER_AUD_ID_ENUM;

enum TONE_VOLUME_LEVEL_T {
    TONE_VOLUME_LEVEL_MUTE = 0,
    TONE_VOLUME_LEVEL_1,
    TONE_VOLUME_LEVEL_2,
    TONE_VOLUME_LEVEL_3,
    TONE_VOLUME_LEVEL_4,
    TONE_VOLUME_LEVEL_5,
    TONE_VOLUME_LEVEL_6,
    TONE_VOLUME_LEVEL_7,
    TONE_VOLUME_LEVEL_8,
    TONE_VOLUME_LEVEL_9,
    TONE_VOLUME_LEVEL_10,
    TONE_VOLUME_LEVEL_11,
    TONE_VOLUME_LEVEL_12,
    TONE_VOLUME_LEVEL_13,
    TONE_VOLUME_LEVEL_14,
    TONE_VOLUME_LEVEL_15,
    TONE_VOLUME_LEVEL_MAX,

    TONE_VOLUME_LEVEL_QTY
};

typedef enum {
    WEAR_CONNECT_NO = 0x00,
    WEAR_CONNECT_CON,
    WEAR_CONNECT_WE,
} WEAR_CONNECT_ENUM;

static bool dirac_onoff = false;
static bool dirac_tone_is_play = false;
static bool lowbat_is_10s_wear = false;     //触发佩戴10s后播放低电提示音
static uint8_t current_anc_tone_id = 0;
static uint8_t wear_connect_play_status = WEAR_CONNECT_NO;
static uint8_t sco_click_event = 0;
static uint16_t off_aud_id = 0;
static bool volume_from_mobile = false;     //调节音量的方式
static bool bt_status_max_incoming_conn = false;//抢连标志
static uint8_t mobile_disconn_event[UX_TONE_BT_DEVICE_NUM] = {0xff, 0xff};
static bool find_ear_tone_is_play = false; //是否播放查找耳机提示音

static uint8_t ux_tone_dirac_get_dirac_mode(void)
{
    uint8_t eq_mode = app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);

    return ((0 == eq_mode) || (6 == eq_mode));
}

static void ux_tone_lowbat_wear_process(void)
{
    TONE_TRACE(1, "[%s] is low:%d", __func__,ux_get_battery_low_local());
    //添加低电条件
    if (ux_get_battery_low_local()) {
        ux_tone_lowbat_play();
    }
}

static void ux_tone_wear_process(void)
{
    // if ((wear_connect_play_status == WEAR_CONNECT_NO) && (true == bt_get_bt_connect_status())) {    
    //     wear_connect_play_status = WEAR_CONNECT_CON;
    //     ux_tone_wear_connect_sync_send();
    //     TONE_TRACE(5, "[%s] connect tone not play,update status:%d", __func__, wear_connect_play_status);
    // }
    if (wear_connect_play_status == WEAR_CONNECT_CON) {
        wear_connect_play_status = WEAR_CONNECT_WE;
        ux_tone_wear_connect_sync_send();
        TONE_TRACE(1, "[%s] both", __func__);
        adapter_audio_tone_play(USER_AUD_ID_BT_ON_EAR, 0);
    }
}

static void ux_tone_disconnect_delay_process(void)
{
    //没有设备连接
    TONE_TRACE(0, "[%s]--->BT_status:%d", __func__, bt_get_bt_connect_status());
    if (false == bt_get_bt_connect_status()) {
        wear_connect_play_status = WEAR_CONNECT_NO;
        if (TWS_SLAVE_ROLE != bt_get_tws_role()) {
            ux_tone_wear_connect_sync_send();
        }
    }
#if !defined(PRODUCT_PM136)
    audio_control_a2dp_resume_init();
#endif
}

//贴合度检测提示音
void ux_tone_play_leak_detect(void)
{
    if (TWS_MASTER_ROLE == bt_get_tws_role()) {
        adapter_audio_tone_play(USER_AUD_ID_CUSTOM_LEAK_DETECT, 0);
    }
}

bool ux_tone_leak_detect_is_play(void)
{
    return (USER_AUD_ID_CUSTOM_LEAK_DETECT == adapter_audio_get_aud_id());
}

//查找提示音
void ux_tone_play_find_me(void)
{
    adapter_audio_tone_play(USER_AUD_ID_BT_WHERE_AM_I, 0);
}

bool ux_tone_is_find_me(void)
{
    return (USER_AUD_ID_BT_WHERE_AM_I == adapter_audio_get_aud_id());
}

//DIRAC提示音,遮盖切换Dirac引出的pop音
void ux_tone_play_dirac(void)
{
    if (ux_tone_dirac_get_dirac_mode()) {
        if (dirac_onoff == false) {
            dirac_onoff = true;
            if (bt_get_call_is_idle()) {
                if (TWS_SLAVE_ROLE != bt_get_tws_role()) {
                    adapter_audio_tone_play(USER_AUD_ID_BT_DIRAC, 0);
                }
                dirac_tone_is_play = true;
            } else {
                audio_dirac_set_enable(dirac_onoff);
            }
#ifdef MASS_DATA_DOT_ENABLED
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_EQ, EVENT_INFO2_DIRAC_EFFECT, EVENT_INFO3_DIRAC_EFFECT_OPEN);
#endif
        }
    } else {
        if (dirac_onoff) {
            dirac_onoff = false;
            if (bt_get_call_is_idle()) {
                if (TWS_SLAVE_ROLE != bt_get_tws_role()) {
                    adapter_audio_tone_play(USER_AUD_ID_BT_DIRAC, 0);
                }
                dirac_tone_is_play = true;
            } else {
                audio_dirac_set_enable(dirac_onoff);
            }
#ifdef MASS_DATA_DOT_ENABLED
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_EQ, EVENT_INFO2_DIRAC_EFFECT, EVENT_INFO3_DIRAC_EFFECT_CLOSE);
#endif
        }
    } 
}

void ux_tone_dirac_process(void)
{
    if (USER_AUD_ID_BT_DIRAC == adapter_audio_get_aud_id()) {
        if (dirac_tone_is_play) {
            dirac_tone_is_play = false;
            audio_dirac_set_enable(dirac_onoff);
            if (dirac_onoff) {
                audio_freq_for_music_adjust_allow(0x01);
            } else {
                audio_freq_for_music_adjust_allow(0x00);
            }
        }
    }
}

//在获取EQ模式指令的地方放置此函数
void ux_tone_set_dirac_onoff(void)
{
    if (ux_tone_dirac_get_dirac_mode()) {
        dirac_onoff = true;
    } else {
        dirac_onoff = false;
    }
}

//低电提示音
void ux_tone_lowbat_wear_delay_10s_play(uint8_t status)
{
    TONE_TRACE(1, "[%s] %s", __func__, wear_status_s[status]);
    if (status) {
        lowbat_is_10s_wear = true;
        user_timer_ctrl_stop((uint32_t)ux_tone_lowbat_wear_process);
        user_timer_ctrl_start(UX_TONE_LOW_BAT_WEAR_MS, (uint32_t)ux_tone_lowbat_wear_process, 0, 0, 0);
    } else {
        if (lowbat_is_10s_wear) {
            lowbat_is_10s_wear = false;
            user_timer_ctrl_stop((uint32_t)ux_tone_lowbat_wear_process);
        }
    }
}

void ux_tone_lowbat_process(void)
{
    if (lowbat_is_10s_wear == false) {
        if (ux_get_ear_wear_local_state()) {
            adapter_audio_tone_play(USER_AUD_ID_BT_BAT_LOW, 0);
        }
    }
}

bool ux_tone_power_off_flag(void)
{
    return (0 != (ux_get_power_off_reason_local() & (1 << LOW_BATTERY_POWER_OFF)));
}

void ux_tone_power_off_process(void)
{
    if (ux_tone_power_off_flag()) {
        adapter_audio_tone_play(USER_AUD_ID_POWER_OFF_DU, 0);
    }
}

void ux_tone_power_on_process(void)
{
    if (ux_tone_get_timer()) {
        ux_tone_timer_start(false);
        ux_app_reboot_tone_timer_start();
    }
    if (ux_app_reboot_get_tone_flag()) {
        return;
    }
    TONE_TRACE(1,"%s",__func__);
#ifdef PRODUCT_BO1165
    adapter_audio_tone_play(USER_AUD_ID_POWER_ON_DU, 0);
#endif
}

//降噪提示音
void ux_tone_anc_process(bool is_anc)
{
    if (TWS_SLAVE_ROLE == bt_get_tws_role()) {
        TONE_TRACE(1, "[%s]:is slave", __func__);
        return;
    }

    TONE_TRACE(2, "[%s] is anc:%d", __func__, is_anc);
    if (is_anc) {
        adapter_audio_tone_play(USER_AUD_ID_BT_ANC_ON, 0);
        current_anc_tone_id = USER_AUD_ID_BT_ANC_ON;
    } else {
        adapter_audio_tone_play(USER_AUD_ID_BT_ANC_OFF, 0);
        current_anc_tone_id = USER_AUD_ID_BT_ANC_OFF;
    }
}

void ux_tone_set_off_aud_id(uint16_t aud_id)
{
    off_aud_id = aud_id;
}

void ux_tone_anc_play_last(void)
{
    if (off_aud_id == USER_AUD_ID_BT_ANC_ON || off_aud_id == USER_AUD_ID_BT_ANC_OFF) {
        if (current_anc_tone_id != off_aud_id) {
            audio_anc_tone_set_end();
        }
    }
    off_aud_id = 0xff;
}

//佩戴提示音
void ux_tone_wear_connect_sync_send(void)
{
#ifndef USER_STEREO_CFG
    user_tws_msg_send(TWS_MSG_TONE, 1, &wear_connect_play_status);
#endif
}

void ux_tone_wear_connect_tws_connect_sync(void)
{
    if (bt_get_ibrt_tws_link_connected() && TWS_SLAVE_ROLE != bt_get_tws_role()) {
        ux_tone_wear_connect_sync_send();
    }
}

void ux_tone_wear_connect_sync_process(uint8_t* p_buff, uint16_t length)
{   
    if (p_buff[0] == WEAR_CONNECT_WE) {
        user_timer_ctrl_stop((uint32_t)ux_tone_wear_process);
        if (ux_get_ear_wear_local_state() == false && ux_get_ear_wear_peer_state() == false && wear_connect_play_status == WEAR_CONNECT_CON) {
            p_buff[0] = WEAR_CONNECT_CON;
        }
    }
    wear_connect_play_status = p_buff[0];
}

void ux_tone_play_connect_stop_wear_delay(uint16_t aud_id)
{
    if (aud_id == USER_AUD_ID_BT_CONNECTED) {
        user_timer_ctrl_stop((uint32_t)ux_tone_wear_process);
    }
}

void ux_tone_wear_play(uint8_t status)
{
    TONE_TRACE(5, "[%s] %s status:%d  local:%d peer:%d", __func__, wear_status_s[status], wear_connect_play_status, ux_get_ear_wear_local_state(), ux_get_ear_wear_peer_state());
    if (status) {
        if (wear_connect_play_status == WEAR_CONNECT_WE && ux_get_ear_wear_local_state() == false) {
            wear_connect_play_status = WEAR_CONNECT_CON;
            ux_tone_wear_connect_sync_send();
        }
    } else {
        if (ux_get_ear_wear_local_state() == true && ux_get_ear_wear_peer_state() == false) {
            user_timer_ctrl_stop((uint32_t)ux_tone_wear_process);
            if (bt_get_ibrt_tws_link_connected()) {
                user_timer_ctrl_start(UX_TONE_WEAR_DELAY_MS_TWS, (uint32_t)ux_tone_wear_process, 0, 0, 0);
            } else {
                user_timer_ctrl_start(UX_TONE_WEAR_DELAY_MS, (uint32_t)ux_tone_wear_process, 0, 0, 0);
            }
        } else if (ux_get_ear_wear_local_state() == false) {
            user_timer_ctrl_stop((uint32_t)ux_tone_wear_process);
            if (wear_connect_play_status == WEAR_CONNECT_WE && !bt_get_ibrt_tws_link_connected()) {
                wear_connect_play_status = WEAR_CONNECT_CON;
            }
        }
    }
}

bool ux_tone_wear_is_playing(void)
{
    if (USER_AUD_ID_BT_ON_EAR == adapter_audio_get_aud_id()) {
        return true;
    }
    return false;
}

bool ux_tone_wear_status_is_played(void)
{
    return (wear_connect_play_status == WEAR_CONNECT_WE);
}

//连接提示音
void ux_tone_connect_process(void)
{
    if (!ux_tone_wear_is_playing() &&
       (!(false == ux_get_ear_wear_local_state() && false == ux_get_ear_wear_peer_state()))) {
        adapter_audio_tone_play(USER_AUD_ID_BT_CONNECTED, 0);
    }

    user_timer_ctrl_stop((uint32_t)ux_tone_disconnect_delay_process);
    if (wear_connect_play_status == WEAR_CONNECT_NO) {
        user_timer_ctrl_stop((uint32_t)ux_tone_wear_process);
        wear_connect_play_status = WEAR_CONNECT_CON;
        ux_tone_wear_connect_sync_send();
    }
}

static void ux_tone_beyond_distance_disconnect_id_0_process(uint8_t id)
{
	TONE_TRACE(0, "[%s]--->CURRENT ROLE:%d", __func__, bt_get_tws_role());
    adapter_audio_tone_play(USER_AUD_ID_BT_DIS_CONNECT_DI, id);
}

static void ux_tone_beyond_distance_disconnect_id_1_process(uint8_t id)
{
	TONE_TRACE(0, "[%s]--->CURRENT ROLE:%d", __func__, bt_get_tws_role());
    
    adapter_audio_tone_play(USER_AUD_ID_BT_DIS_CONNECT_DI, id);
}

static void ux_tone_beyond_distance_prompt_delay_2s_play(uint8_t id)
{
    if (id == 0) {
        user_timer_ctrl_stop((uint32_t)ux_tone_beyond_distance_disconnect_id_0_process);
        user_timer_ctrl_start(UX_TONE_BEYOND_DISTANCE_PROMPT_MS, (uint32_t)ux_tone_beyond_distance_disconnect_id_0_process, id, 0, 0);
    } else {
        user_timer_ctrl_stop((uint32_t)ux_tone_beyond_distance_disconnect_id_1_process);
        user_timer_ctrl_start(UX_TONE_BEYOND_DISTANCE_PROMPT_MS, (uint32_t)ux_tone_beyond_distance_disconnect_id_1_process, id, 0, 0);
    }
}

bool ux_tone_tws_is_slave_mode(void)
{
    if (BTIF_BCR_SLAVE == bt_get_local_tws_role() && !app_tws_ibrt_get_custom_config()->freeman_enable) {
        TONE_TRACE(0," Current mode is Slave mode");
        return true;
    }

    return false;
}

void ux_tone_set_bt_status_max_incoming_conn_flag(bool incoming_flag)
{
    bt_status_max_incoming_conn = incoming_flag;
}

bool ux_tone_get_bt_status_max_incoming_conn_flag(void)
{
    return bt_status_max_incoming_conn;
}

static bool ux_tone_disconnect_play_is_allowed(void)
{
    if (ux_bt_get_ibrt_tws_link_connected() == true) {
        if (ux_get_ear_inbox_local_state() == true && ux_get_ear_inbox_peer_state() == false) {
            return false;
        } else if (ux_get_ear_inbox_local_state() == false && ux_get_ear_inbox_peer_state() == false && ux_tone_tws_is_slave_mode()) {
            return false;
        } else if (ux_get_ear_inbox_local_state() == true && ux_get_ear_inbox_peer_state() == true) {
            return false;
        }
    } else {
        if (ux_get_ear_inbox_local_state() == true) {
            return false;
        }
    }

    return true;
}

//断连提示音
void ux_tone_disconnect_process(uint8_t id, uint8_t discReason)
{
    TONE_TRACE(0, "[%s]--->incoming_conn_flag:%d", __func__, ux_tone_get_bt_status_max_incoming_conn_flag());

#ifdef MASS_DATA_DOT_ENABLED
    if (discReason == 0x08) {
        mass_data_dot_add_event_info(ERROR_ID_BLUETOOTH, EVENT_INFO1_BT_CONNECT, EVENT_INFO2DISCONNECTED_REASON_0X08, ERROR_INFO3_BT_MOBILE_08DISCONNECT);
    } else if (discReason == 0x14) {
        mass_data_dot_add_event_info(ERROR_ID_BLUETOOTH, EVENT_INFO1_BT_CONNECT, EVENT_INFO2_DISCONNECTED_REASON_0X14, 0);
    } else if (discReason == 0x22) {
        mass_data_dot_add_event_info(ERROR_ID_BLUETOOTH, EVENT_INFO1_BT_CONNECT, EVENT_INFO2_DISCONNECTED_REASON_0X22, 0);
    }
#endif

    if (ux_tone_disconnect_play_is_allowed()) {
        if ((false == ux_tone_power_off_flag()) && (false == iot_ctrl_app_get_ear_reboot_flag()) 
            && !ux_tone_get_bt_status_max_incoming_conn_flag() && !bt_device_record_linkKey_is_null(id)) {
            if (discReason != 0x08) {
                    if(app_bt_count_connected_device() < 1){
                        TRACE(0, "%s , num_of_connected_dev = %d", __func__,app_bt_count_connected_device());
                        adapter_audio_tone_play(USER_AUD_ID_BT_DIS_CONNECT_DI, id);
                    }  
            } else {
                if (app_bt_count_connected_device() < 1) {
                    TRACE(0, "%s , num_of_connected_dev_01 = %d", __func__,app_bt_count_connected_device());
                    ux_tone_beyond_distance_prompt_delay_2s_play(id);
                }  
            }
        }

        if (ux_tone_get_bt_status_max_incoming_conn_flag()) {
            ux_tone_set_bt_status_max_incoming_conn_flag(false);
#ifndef USER_STEREO_CFG
            ux_bt_state_tws_send_handle(NULL, SYNC_MAX_INCOMING_CONN_FLAG);
#endif
        }
    }

    user_timer_ctrl_stop((uint32_t)ux_tone_disconnect_delay_process);
    user_timer_ctrl_start(UX_TONE_DIS_DELAY_MS, (uint32_t)ux_tone_disconnect_delay_process, 0, 0, 0);
}

//配置提示音音量

#ifdef PRODUCT_BO1165
#define UX_TONE_LAN_DEFAULT TONE_USE_EN
uint8_t ux_tone_language_default_get(void)
{
    return UX_TONE_LAN_DEFAULT;
}
void ux_tone_language_set(uint8_t lan)
{
    app_user_nv_set_audio_cfg(APP_TONE_LANGUAGE,&lan,1);
}
uint8_t ux_tone_language_get(void)
{
    return app_user_nv_get_audio_cfg(APP_TONE_LANGUAGE,NULL,0);
}
#define UX_TONE_VOL_DIV 6
#define UX_TONE_VOL_DEFAULT TONE_VOLUME_LEVEL_10
uint8_t ux_tone_volume_default_get(void)
{
    return UX_TONE_VOL_DEFAULT*UX_TONE_VOL_DIV;
}
void ux_tone_volume_set(uint8_t vol)
{
    app_user_nv_set_audio_cfg(APP_TONE_VOL,&vol,1);
}
uint8_t ux_tone_volume_get(void)
{
    return app_user_nv_get_audio_cfg(APP_TONE_VOL,NULL,0);
}
#endif
uint8_t ux_tone_get_volume(uint8_t aud_id)
{
    uint8_t tone_volume = TONE_VOLUME_LEVEL_5;
#ifdef PRODUCT_BO1165
    tone_volume = app_user_nv_get_audio_cfg(APP_TONE_VOL,NULL,0)/UX_TONE_VOL_DIV;
    if(tone_volume > TONE_VOLUME_LEVEL_MAX)
        tone_volume = TONE_VOLUME_LEVEL_MAX;
    return tone_volume;
#endif

#if defined(PRODUCT_PM136)
    if (aud_id == USER_AUD_ID_POWER_ON_DU)
    {
        tone_volume = TONE_VOLUME_LEVEL_2;
    }
    if (aud_id == USER_AUD_ID_BASS_ENHANCER_DU)
    {
        tone_volume = TONE_VOLUME_LEVEL_7;
    }
    if (aud_id == USER_AUD_ID_BT_CALL_INCOMING_CALL) {
        tone_volume = TONE_VOLUME_LEVEL_10;
    }
#else
    if (aud_id == USER_AUD_ID_BT_WHERE_AM_I 
#ifdef AGING_TEST
|| aud_id == USER_AUD_ID_BT_PINK_NOISE
#endif
    ) {
        tone_volume = TONE_VOLUME_LEVEL_MAX;
    } else if (aud_id == USER_AUD_ID_BT_CONNECTED || aud_id == USER_AUD_ID_BT_DIS_CONNECT 
            || aud_id == USER_AUD_ID_BT_DIS_CONNECT_DI
            || aud_id == USER_AUD_ID_BT_ON_EAR || aud_id == USER_AUD_ID_BT_ANC_OFF) {
        tone_volume = TONE_VOLUME_LEVEL_4;
    } else {
        if (aud_id == USER_AUD_ID_BT_VOL_UP || aud_id == USER_AUD_ID_BT_VOL_DOWN) {
            tone_volume = bt_get_local_volume();
            if (tone_volume > TONE_VOLUME_LEVEL_12) {
                tone_volume = TONE_VOLUME_LEVEL_12;
            } else if (tone_volume == TONE_VOLUME_LEVEL_MUTE) {
                tone_volume = TONE_VOLUME_LEVEL_1;
            }
        } else if (aud_id == USER_AUD_ID_BT_VOL_MIN) {
            tone_volume = TONE_VOLUME_LEVEL_3;
        }
    }
#endif

    return tone_volume;
}

//判断是否是佩戴或者连接提示音，提供给FIR自适应使用
bool ux_tone_is_ear_or_connect(uint8_t aud_id)
{
    if (aud_id == USER_AUD_ID_BT_ON_EAR || aud_id == USER_AUD_ID_BT_CONNECTED) {
        return true;
    }
    return false;
}

void ux_tone_volume_play(int8_t volume) 
{
    if (volume_from_mobile == false) {
        if (VOLUME_LEVEL_MIN == volume) {
            adapter_audio_tone_play(USER_AUD_ID_BT_VOL_MIN, 0);
        } else if (VOLUME_LEVEL_MAX == volume) {
            adapter_audio_tone_play(USER_AUD_ID_BT_VOL_MAX, 0);
        }
    } else {
        volume_from_mobile = false;
    }
}

#ifdef PRODUCT_LAVA
void ux_factory_reset_tone_play(void)
{
    TRACE(2, "lava factory_reset tone play");
    adapter_audio_tone_play(USER_AUD_ID_BT_FACTORY_RESER, 0);
}

void ux_tone_enter_pairing_play(void)
{
    adapter_audio_tone_play(USER_AUD_ID_BT_PAIRING,0);
}
#endif

static void ux_tone_touch_play(uint8_t key_event)
{
    TONE_TRACE(0, "%s->key_event : [%d]",  __func__, key_event);
    if (adapter_audio_get_aud_id() == AUD_ID_BT_CALL_INCOMING_CALL) {
        ux_tone_set_sco_click_event(key_event);
    } else if (ux_get_ear_wear_local_state()) {
        switch (key_event) {
            case UX_TONE_KEY_EVENT_DOUBLECLICK:
            {
                adapter_audio_tone_play(USER_AUD_ID_BT_DOUBLEKEY, 0);
            }
            break;
            
            case UX_TONE_KEY_EVENT_TRIPLECLICK:
            {
                adapter_audio_tone_play(USER_AUD_ID_BT_TRIPLEKEY, 0);
            }
            break;
            
            default:
            break;
        }
    }
}

void ux_tone_touch_delay_play(uint8_t key_event)
{
    user_timer_ctrl_stop((uint32_t)ux_tone_touch_play);
    user_timer_ctrl_start(UX_TONE_TOUCH_MS, (uint32_t)ux_tone_touch_play, key_event, 0, 0);
}

void ux_tone_incoming_call_delay_click_tone(void)
{
    if (sco_click_event == UX_TONE_KEY_EVENT_DOUBLECLICK || sco_click_event == UX_TONE_KEY_EVENT_TRIPLECLICK)
    {
        ux_tone_touch_delay_play(sco_click_event);
        sco_click_event = 0;
    }
}

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
//播放连接提示音
void ux_tone_connect_play(void)
{
    if (ux_app_reboot_get_tone_flag()) {
        return;
    }
    if (nv_userdata_get_connect_type()){
        if(app_bt_count_connected_device() <2){
            TONE_TRACE(0, "%s , num_of_connected_dev = %d", __func__,app_bt_count_connected_device());
            adapter_audio_tone_play(USER_AUD_ID_BT_CONNECTED_DU, 0);
        }
    } else {
        adapter_audio_tone_play(USER_AUD_ID_BT_CONNECTED_DU, 0);
    }
}

//播放低延时开启提示音
void ux_tone_low_latency_on_play(void)
{
    if(TWS_SLAVE_ROLE != bt_get_tws_role())
    {
        TONE_TRACE(1,"%s",__func__);
        adapter_audio_tone_play(USER_AUD_ID_LOW_LATENCY_ON_DU, 0);
    }
}

//播放低延时关闭提示音
void ux_tone_low_latency_off_play(void)
{
    if(TWS_SLAVE_ROLE != bt_get_tws_role())
    {
        TONE_TRACE(1,"%s is need play:%d",__func__,audio_get_latency_play_tone());
        if(!audio_get_latency_play_tone())
        {
            audio_set_latency_play_tone(true);
            return;
        }
        adapter_audio_tone_play(USER_AUD_ID_LOW_LATENCY_OFF_DU, 0);
    }
}

//播放低音增强提示音
void ux_tone_bass_enhancer_play(void)
{
    if(TWS_MASTER_ROLE == bt_get_tws_role())
    {
        TONE_TRACE(1,"%s",__func__);
        adapter_audio_tone_play(USER_AUD_ID_BASS_ENHANCER_DU, 0);
    }
}

//播放低电量提示音
void ux_tone_lowbat_play(void)
{
    TONE_TRACE(1,"%s",__func__);
    if (ux_tone_get_timer()) {
        ux_tone_timer_start(false);
        ux_app_reboot_tone_timer_start();
    }
    
    if (ux_app_reboot_get_tone_flag()) {
        TONE_TRACE(1,"%s by app_reboot",__func__);
        return;
    }
    adapter_audio_tone_play_local(USER_AUD_ID_BAT_LOW_DI, 0);
}

#if defined(PRODUCT_BO1165)
//更新提示音状态
void ux_tone_update_find_ear_state(void)
{
    uint8_t ear_side = gsensor_side_local_get();

    if(ear_side == CYWEE_SIDE_LEFT)
    {
        app_user_set_find_left_status(find_ear_tone_is_play);
        TRACE(1, "ux_tone_update_find_ear_state left_state:%d\n", find_ear_tone_is_play);
    }
    else
    {
        app_user_set_find_right_status(find_ear_tone_is_play);
        TRACE(1, "ux_tone_update_find_ear_state right_state:%d\n", find_ear_tone_is_play);
    }

    if(TWS_SLAVE_ROLE == bt_get_tws_role()) //从耳才去同步状态，因为从耳不发数据给手机
    {
        ux_userdata_ibrt_send();//发送数据到对耳
    }
}
#endif

void ux_tone_sound_where_play(bool isplay)
{
    static uint8_t sound_where_am_i_cnt = 0;
    bool hfcall_machine = bt_get_call_is_idle();
#if defined(PRODUCT_BO1165)
    uint8_t ear_side = gsensor_side_local_get();
#endif

    if (sound_where_am_i_cnt > 30)
    {
        TONE_TRACE(0, "FIND_EARBUD 60s play time out\n");
        sound_where_am_i_cnt = 0;
        user_timer_ctrl_stop((uint32_t)ux_tone_sound_where_play);
        find_ear_tone_is_play = false;
#if defined(PRODUCT_BO1165)
        ux_tone_update_find_ear_state();
        user_timer_ctrl_start(4000, (uint32_t)ux_app_protocol_manager_notify_find_earbuds, ear_side, 0, 0);//延迟4秒上报数据
#endif
        return;
    }

    TONE_TRACE(0, "FIND_EARBUD hfcall_machine:%d is_on_ear%d\n", hfcall_machine, ux_get_ear_wear_local_state());

    if (!isplay)
    {
        TONE_TRACE(0, "FIND_EARBUD stop \n");
        adapter_audio_app_stop_both_prompt_playing();
        user_timer_ctrl_stop((uint32_t)ux_tone_sound_where_play);
        sound_where_am_i_cnt = 0;
        find_ear_tone_is_play = false;
#if defined(PRODUCT_BO1165)
        ux_tone_update_find_ear_state();
#endif
        return;
    }
    else
    {
        if (hfcall_machine == false)
        {
            adapter_audio_app_stop_both_prompt_playing();
            sound_where_am_i_cnt++;
            TONE_TRACE(0, "FIND_EARBUD don't play because of at call \n");
        }
        else
        {
            ux_tone_play_find_me();
            TONE_TRACE(0, "FIND_EARBUD play sound_cnt:%d\n", sound_where_am_i_cnt);
            sound_where_am_i_cnt++;
            find_ear_tone_is_play = true;
        }
    }
    user_timer_ctrl_stop((uint32_t)ux_tone_sound_where_play);
    user_timer_ctrl_start(2000, (uint32_t)ux_tone_sound_where_play, true, 0, 0);
}
#endif

void ux_tone_set_sco_click_event(uint8_t event)
{
    sco_click_event = event;
}

void ux_tone_set_volume_from_mobile(bool status)
{
    volume_from_mobile = status;
}

void ux_tone_set_mobile_disconn_event(uint8_t event_id, uint8_t event)
{
    if (event_id == 0) {
        mobile_disconn_event[0] = event;
    } else {
        mobile_disconn_event[1] = event;
    }
}

uint8_t ux_tone_get_mobile_disconn_event(uint8_t event_id)
{
    if (event_id == 0 || event_id == 1) {
        return mobile_disconn_event[event_id];
    }
    return 0xff;
}

#ifdef AGING_TEST
void ux_tone_at_loop_tone(void)
{
    adapter_audio_tone_play_local(USER_AUD_ID_BT_PINK_NOISE, 0);
}
#endif

static bool tone_play_flag = false;
static bool tone_timer_start = false;

#define UX_APP_TONE_RESUME_TIME_S (15000)
static void ux_app_reboot_set_tone_flag(bool need_play)
{
    tone_play_flag = need_play;
}

bool ux_app_reboot_get_tone_flag(void)
{
    return tone_play_flag;
}

static void ux_app_reboot_tone_handle(void)
{
    user_timer_ctrl_stop((uint32_t)ux_app_reboot_tone_handle);
    ux_app_reboot_set_tone_flag(false);
    TRACE(0, "ux_app_reboot_set_tone_flag...\n");
}

void ux_app_reboot_tone_timer_start(void)
{
    user_timer_ctrl_stop((uint32_t)ux_app_reboot_tone_handle);
    user_timer_ctrl_start(UX_APP_TONE_RESUME_TIME_S, (uint32_t)ux_app_reboot_tone_handle, 0, 0, 0);
    ux_app_reboot_set_tone_flag(true);
}

void ux_tone_timer_start(bool need_start)
{
    tone_timer_start = need_start;
}

bool ux_tone_get_timer(void)
{
    return tone_timer_start;
}

#ifdef PRODUCT_BO1165

bool ux_tone_pumpWater_get(void)
{
    return (USER_AUD_ID_PUMPWATER_DU == adapter_audio_get_aud_id());
}
void ux_tone_pumpWater_ctrl(bool isplay)
{
    static uint8_t cnt = 0;
    bool hfcall_machine = bt_get_call_is_idle();

    if (cnt > 15)
    {
        TONE_TRACE(0, "%s timeout\n",__func__);
        cnt = 0;
        user_timer_ctrl_stop((uint32_t)ux_tone_pumpWater_ctrl);
        user_timer_ctrl_start(5000, (uint32_t)ux_app_protocol_manager_notify_pumpwater, 0, 0, 0);//延迟5秒上报数据
        return;
    }

    if (!isplay)
    {
        TONE_TRACE(0, "%s stop \n",__func__);
        adapter_audio_app_stop_both_prompt_playing();
        user_timer_ctrl_stop((uint32_t)ux_tone_pumpWater_ctrl);
        cnt = 0;
        user_timer_ctrl_start(2000, (uint32_t)ux_app_protocol_manager_notify_pumpwater, 0, 0, 0);//延迟2秒上报数据
        return;
    }
    else
    {
        if (hfcall_machine == false)
            adapter_audio_app_stop_both_prompt_playing();
        else
            adapter_audio_tone_play(USER_AUD_ID_PUMPWATER_DU, 0);
        cnt++;
    }
    TONE_TRACE(0, "%s [%d] call_ide:%d is_on_ear%d\n", __func__,cnt, hfcall_machine, ux_get_ear_wear_local_state());
    user_timer_ctrl_stop((uint32_t)ux_tone_pumpWater_ctrl);
    user_timer_ctrl_start(2000, (uint32_t)ux_tone_pumpWater_ctrl, true, 0, 0);
}
#endif