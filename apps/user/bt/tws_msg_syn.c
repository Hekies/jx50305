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
#include <stdio.h>
#include <string.h>
#include "bt.h"
#include "tws_msg_sync.h"
#include "bt.h"
#include "ux_bt.h"
#include "ux_wear.h"
#include "ux_main.h"
#include "user_debug.h"
#include "user_audio.h"
#include "audio_anc.h"
#include "ux_tone.h"
#include "app_user.h"
#include "system.h"
#include "cwm_port.h"
#include "adapter_audio.h"
#include "hal_codec.h"

#ifndef USER_STEREO_CFG

#if defined(PRODUCT_BO1165)
#include "ux_app_protocol_manager.h"
#include "../device/sensor/gsensor/gsensor.h"
#endif

#if defined(PRODUCT_PM136)
#include "earbud_ux_api.h"
#endif

typedef struct {
    uint8_t type;
    tws_msg_process_t tws_msg_process;
    tws_msg_send_t tws_msg_send;
    tws_msg_init_t tws_msg_init;
} tws_receive_msg_type_t;



#define TWS_SYNC_MAX_SIZE  80

#define TWS_data_SYNC_MAX_SIZE  512

void user_tws_msg_receive_handle(uint8_t* p_buff, uint16_t length);

void user_tws_msg_sync_init(void)
{
    app_tws_msg_mailbox_init();
    tws_msg_receive_ind_cb(user_tws_msg_receive_handle);
}

void user_tws_msg_send_delay_cb(void)
{
    uint8_t buf[120];
    uint8_t len = 0;
    uint8_t len_sum = 0;
    while(app_tws_msg_mailbox_get_count()) {
        if (len_sum > 40) {
            tws_msg_send(buf, len_sum);
            len_sum = 0;
        }
        app_tws_msg_mailbox_get(buf + len_sum, &len);
        len_sum  += len;
    }
    tws_msg_send(buf, len_sum);
    device_timer_stop(DEVICE_TIMER_TWSMSG);
}

void user_tws_msg_send(uint8_t type, uint8_t len, uint8_t *data)
{
    uint8_t buf[TWS_SYNC_MAX_SIZE];
    if (len + 2 > TWS_SYNC_MAX_SIZE) {
        return;
    }
    *buf = type;
    *(buf + 1) = len;
    if (len != 0) {
        memcpy(buf + 2, data, len);
    }
    TRACE(0, "user_tws_msg_send type %d, len %d", type, len);
    DUMP8("0x%02x ", buf, len + 2);
    if (bt_tws_is_connected() && !bt_is_in_factory_mode()) {
        app_tws_msg_mailbox_put(buf, len + 2);
        device_timer_start(DEVICE_TIMER_TWSMSG, 30, user_tws_msg_send_delay_cb);
        //tws_msg_send(buf, len + 2);
    }
}

void user_tws_data_send(uint8_t type, uint16_t len, uint8_t *data)
{
    uint8_t buf[TWS_data_SYNC_MAX_SIZE];
    if (len + 3 > TWS_data_SYNC_MAX_SIZE) {
        return;
    }
    *buf = type;
    *(buf + 1) = (uint8_t)(len >> 8) & 0xff;
    *(buf + 2) = (uint8_t)len & 0xff;
    if (len != 0) {
        memcpy(buf + 3, data, len);
    }
    TRACE(0, "user_tws_data_send type %d, len %d", type, len);
    DUMP8("0x%02x ", buf, len + 3);
    if (bt_tws_is_connected() && !bt_is_in_factory_mode()) {
        tws_data_send(buf, len + 3);
    }
}

#ifdef BOX_V3_BASEUS
void ux_factory_touch_test_tws_send_handle(uint8_t* isRun)
{
    user_tws_msg_send(TWS_MSG_TOUCH_TEST, sizeof(uint8_t*), isRun);
}

void ux_factory_mic_test_tws_send_handle(uint8_t* mic)
{
    user_tws_msg_send(TWS_MSG_MIC_TEST, sizeof(uint8_t*), mic);
}
#endif

void ux_battery_tws_send_handle(void)
{
#define BATTERY_MSG_LEN 2
    uint8_t level[BATTERY_MSG_LEN];
    level[0] = ux_get_battery_level_local();
    level[1] = ux_get_battery_level_box_local();
    user_tws_msg_send(TWS_MSG_BATTERY, BATTERY_MSG_LEN, level);
}

void ux_battery_tws_recv_handle(uint8_t* p_buff, uint16_t length)
{
    ux_set_battery_level_peer(*p_buff);
    ux_set_battery_level_box_peer(*(p_buff + 1));
}

void ux_battery_tws_init_handle(void)
{
    ux_set_battery_level_peer(0xFF);
    ux_set_battery_level_box_peer(0xFF);
}

void ux_ear_state_tws_send_handle(void)
{
    UX_EAR_STATUS_TYPE_T ear_state = EAR_INIT_STATE;
    uint8_t ear_inbox_state = 0;
    uint8_t ear_wear_state = 0;
    ear_inbox_state = ux_get_ear_inbox_local_state();
    ear_wear_state = ux_get_ear_wear_local_state();
    if (ear_inbox_state) {
        ear_state = EAR_IN_BOX;
    } else if (ear_wear_state) {
        ear_state = EAR_WEAR;
    } else {
        ear_state = EAR_OUT_BOX;
    }
    TRACE(0, "ux_ear_state_tws_send_handle %d", ear_state);
    user_tws_msg_send(TWS_MSG_EAR_STATUS, 1, (uint8_t *)&ear_state);
}

void ux_ear_state_tws_recv_handle(uint8_t* p_buff, uint16_t length)
{
    UX_EAR_STATUS_TYPE_T ear_state = *p_buff;
    TRACE(0, "ux_ear_state_tws_recv_handle event = %d", ear_state);
    if (ear_state > EAR_WEAR || ear_state < EAR_INIT_STATE) {
        return;
    }
    ux_ear_state_change_handle(1, ear_state);
}

void ux_ear_state_tws_init_handle(void)
{
    ux_ear_state_change_handle(1, EAR_INIT_STATE);
}

void ux_bt_state_tws_send_handle(uint8_t *p_buff, uint8_t cmd)
{
#define BT_STATUS_MSG_LEN 2
    uint8_t bt_status_buff[BT_STATUS_MSG_LEN] = {0};

    if (bt_get_ibrt_tws_link_connected()) {
        switch (cmd) {
            case SYNC_MAX_INCOMING_CONN_FLAG:
            {
                bt_status_buff[0] = SYNC_MAX_INCOMING_CONN_FLAG;
                bt_status_buff[1] = ux_tone_get_bt_status_max_incoming_conn_flag();
            }
            break;

            case SYNC_POWER_OFF:
            {
                bt_status_buff[0] = SYNC_POWER_OFF;
            }
            break;
            case SYNC_POWER_RESET:
            {
                bt_status_buff[0] = SYNC_POWER_RESET;
            }
            break;
            case SYNC_CLOSE_LATENCY:
            {
                bt_status_buff[0] = SYNC_CLOSE_LATENCY;
            }
            break;
            case SYNC_MUTE_DAC:
            {
                bt_status_buff[0] = SYNC_MUTE_DAC;
            }
            break;             
            default:
            break;
        }
        user_tws_msg_send(TWS_MSG_BT_STATUS, BT_STATUS_MSG_LEN, bt_status_buff);
    }
}

void ux_bt_state_tws_recv_handle(uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "ux_bt_state_tws_recv_handle *p_buff:%d length:%d", *p_buff, length);

    if(p_buff == NULL || length == 0) {
        return;
    }

    switch (p_buff[0]) {
        case SYNC_MAX_INCOMING_CONN_FLAG:
        {
            ux_tone_set_bt_status_max_incoming_conn_flag(p_buff[1]);
        }
        break;

        case SYNC_POWER_OFF:
        {
            TRACE(0, "peer ux_sync_power_off");
            ux_power_off(DISCONNECT_TIMEOUT_POWER_OFF);
        }
        break;
        case SYNC_POWER_RESET:
        {
            TRACE(0, "peer ux_sync_power_reset");
            ux_power_reset(APP_RESET);
        }
        break;
        case SYNC_CLOSE_LATENCY:
        {
            TRACE(0, "peer ux_sync_latency");
            audio_set_latency_play_tone(false);
            audio_set_app_latency_mode(false);
        }
        break;
        case SYNC_MUTE_DAC:
        {
            TRACE(0, "peer ux_sync_mute_dac");
            hal_codec_dac_mute(true);
        }
        break;

        default:
        break;
    }
}

void ux_userdata_sync_tws_version(void)
{
	USER_TRACE(0,"*sync nv_userdata_sync_tws_version");
	uint8_t local_version[20] = {0};
	uint8_t fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3;
	bt_get_system_info(&fw_rev_0, &fw_rev_1, &fw_rev_2, &fw_rev_3);
	memset(local_version, 0, sizeof(local_version));
    sprintf((char*)local_version, "%d.%d.%d.%d", fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
	TRACE(1,"*sync *version: [%s]\n", local_version);
	user_tws_msg_send(TWS_MSG_SYNC_VERSION, (uint8_t)sizeof(local_version), (uint8_t *)local_version);
}

void ux_userdata_sync_rev_version(uint8_t* Buff, uint16_t length)
{
	if(length == 0 || Buff == NULL)
	{
		USER_TRACE(0,"*sync recv data is NULL\n");
		return;
	}
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
	handle_send_fw_version_handle(Buff, length);
#endif
}

void ux_userdata_ibrt_send(void)
{
	userdata_sync_type_t *userdata_sync = nv_userdata_get_sync_data();
	USER_TRACE(1, "*sync nv_userdata_sync_send : data %d\n", sizeof(userdata_sync_type_t));
	copy_sync_to_peer();
    user_tws_data_send(TWS_MSG_SYNC_DATA, (uint16_t)sizeof(userdata_sync_type_t), (uint8_t *)userdata_sync);
	USER_TRACE(0,"*sync nv_userdata_sync_send complied\n");
}

void ux_userdata_sync_rev_handler(uint8_t* Buff, uint16_t length)
{
	if(length == 0 || Buff == NULL)
	{
		USER_TRACE(0,"*sync recv data is NULL\n");
		return;
	}

    if(sizeof(userdata_sync_type_t) > length)
    {
        USER_TRACE(0,"*sync recv data is error, length =%d\n", length);
		return;
    }

	userdata_sync_type_t *userdata_sync = nv_userdata_get_sync_data();
	USER_TRACE(1, "*sync nv_userdata_sync_rev_handler, length =%d\n", length);
	memset(userdata_sync, 0, sizeof(userdata_sync_type_t));
	memcpy((uint8_t *)userdata_sync, Buff, length);
	copy_sync_to_local();
	USER_TRACE(0,"*sync ear rev_handler complied\n");

#if defined(PRODUCT_BO1165)
    if(TWS_MASTER_ROLE == bt_get_tws_role()) //主儿上报一次对耳查找耳机铃声的状态
    {
        uint8_t ear_side = gsensor_side_local_get();

        USER_TRACE(0,"*sync notify\n");

        if(ear_side == CYWEE_SIDE_LEFT)//上报从耳(对耳)的状态
        {
            user_timer_ctrl_start(3000, (uint32_t)ux_app_protocol_manager_notify_find_earbuds, CYWEE_SIDE_RIGHT, 0, 0);//延迟3秒上报数据
        }
        else
        {
            user_timer_ctrl_start(3000, (uint32_t)ux_app_protocol_manager_notify_find_earbuds, CYWEE_SIDE_LEFT, 0, 0);//延迟3秒上报数据
        }
    }
#endif
#if defined(PRODUCT_PM136)
    adapter_audio_update_eq_cfg();
    if (!audio_get_ldac_is_switching()) {
        audio_set_eq_mode_change(true);
    }
#endif
}

void ux_user_sync_tws_data(void)
{
	USER_TRACE(0,"*sync app_user_sync_tws_data");
	if(TWS_MASTER_ROLE == bt_get_tws_role())  //主耳发送数据同步给从耳
	{
		ux_userdata_ibrt_send();
	}
}

void ux_power_off_reason_send(void)
{
    uint8_t reason;
    reason = ux_get_power_off_reason_local();
    user_tws_msg_send(TWS_POWEROFF_SYNC, 1, &reason);
}

void ux_power_off_reason_rece_handle(uint8_t* p_buff, uint16_t length)
{
    ux_set_power_off_reason_peer(*p_buff);
}

extern EAR_STATUS_T ear_status;
void gsensor_side_peer_set(uint8_t side)
{
    ear_status.peer.gs_side = side;
#if defined(PRODUCT_PM136)
#if defined(CYWEE_ALGO)
    app_user_set_cywee_peer_side(ear_status.peer.gs_side);
#endif
#endif
}

void ux_gsensor_side_sync_rev_handle(uint8_t* p_buff, uint16_t length)
{
    if(length == 0 || p_buff == NULL)
	{
		USER_TRACE(0,"*sync recv data is NULL\n");
		return;
	}
    gsensor_side_peer_set(*p_buff);
}

#ifdef BOX_V3_BASEUS
extern bool touch_test_isRun;
void ux_factory_touch_test_rev_handler(uint8_t* p_buff, uint16_t length)
{
    touch_test_isRun = *p_buff;
    TRACE(0, "%s : %d",__func__,* p_buff);
}

void ux_factory_mic_test_rev_handler(uint8_t* p_buff, uint16_t length)
{
    SetMicResponse(* p_buff);
    TRACE(0, "%s : %d",__func__,* p_buff);
}
#endif

#ifdef CYWEE_ALGO
void ux_cywee_msg_sync_rev_handler(uint8_t* p_buff, uint16_t length)
{
    if (length == 0 || p_buff == NULL) {
        return;
    }
    TRACE(0, "[ux_cywee_msg_sync_rev_handler]");
    cwm_set_earside_sync_val(p_buff, length);
}
#endif

#ifdef PRODUCT_PM136
void ux_reconn_mobile_msg_sync_rev_handler(uint8_t* p_buff, uint16_t length)
{
    if (p_buff == NULL) {
        return;
    }
    if (app_ibrt_if_is_any_mobile_connected()) {
        TRACE(0, "[mobile_connected][return]");
        return;
    }
    ux_reconn_mobile();
}

#if defined(PRODUCT_PM136)
void ux_shipmode_msg_sync_rev_handler(uint8_t* p_buff, uint16_t length)
{
    if (p_buff == NULL) {
        return;
    }
    app_user_set_ux_enter_shipmode(INVAILD_VALUE);
}
#endif
#endif

const tws_receive_msg_type_t tws_receive_msg_process[] = {
    {TWS_MSG_BATTERY, ux_battery_tws_recv_handle, ux_battery_tws_send_handle, ux_battery_tws_init_handle},
    {TWS_MSG_EAR_STATUS, ux_ear_state_tws_recv_handle, ux_ear_state_tws_send_handle, ux_ear_state_tws_init_handle},
    {TWS_MSG_ROLE_SW, audio_sco_role_switch_sync_process, NULL, NULL},
#ifdef ANC_ENABLE
    {TWS_MSG_ANC, audio_anc_tws_sync_process, audio_anc_tws_connect_sync_mode, NULL},
#endif
    {TWS_MSG_TONE, ux_tone_wear_connect_sync_process, ux_tone_wear_connect_tws_connect_sync, NULL},
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    {TWS_MSG_APP, ux_app_ble_sync_process, NULL, NULL},
#endif
    {TWS_MSG_AUTO_PLAY, audio_auto_play_sync_process, audio_auto_play_sync_status_send, NULL},
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    {TWS_MSG_EAR_LEAK, ux_app_check_ear_rev_handler, NULL, NULL},
#endif
#ifdef SDK_WITH_USER_PROGRAM
#ifdef DOLBY_AUDIO_DAW_ENABLE
    {TWS_MSG_AUDIO_DOLBY_MODE, audio_dolby_mode_sync_process, audio_dolby_mode_sync_send, NULL},
#endif
    {TWS_MSG_DYNAMIC_AUDIO_MODE, audio_drc_mode_sync_process, NULL, NULL},
#ifdef PRODUCT_BO1165
    {TWS_MSG_AUDIO_DYNAMIC_EQ, audio_dynamic_eq_sync_process, NULL, NULL},
#endif
#endif
    {TWS_MSG_BT_STATUS, ux_bt_state_tws_recv_handle, NULL, NULL},
    {TWS_MSG_RESTORE_FACTORY, audio_restore_factory_tws_recv_handle, NULL, NULL},
    {TWS_MSG_SYNC_DATA, ux_userdata_sync_rev_handler, ux_user_sync_tws_data, NULL},
    {TWS_MSG_SYNC_VERSION, ux_userdata_sync_rev_version, ux_userdata_sync_tws_version, NULL},
    {TWS_POWEROFF_SYNC, ux_power_off_reason_rece_handle, ux_power_off_reason_send, NULL},
    {TWS_GSENSOR_SIDE_SYNC, ux_gsensor_side_sync_rev_handle, NULL, NULL},
#ifdef BOX_V3_BASEUS
    {TWS_MSG_TOUCH_TEST, ux_factory_touch_test_rev_handler, NULL, NULL},
    {TWS_MSG_MIC_TEST, ux_factory_mic_test_rev_handler, NULL, NULL},
#endif
#ifdef CYWEE_ALGO
    {TWS_CYWEE_MSG_SYNC, ux_cywee_msg_sync_rev_handler, NULL, NULL},
#endif
#ifdef PRODUCT_PM136
    {TWS_MSG_SYNC_UX_RECONN_MOBILE, ux_reconn_mobile_msg_sync_rev_handler, NULL, NULL},
    {TWS_MSG_SYNC_UX_SHIPMODE, ux_shipmode_msg_sync_rev_handler, NULL, NULL},
#endif
};

void user_tws_msg_receive_handle(uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "user_tws_msg_receive_handle  type %d, len %d", *p_buff, length);
    DUMP8("0x%02x ", p_buff, length);
    uint8_t len = 0;
    uint8_t position = 0;
    while (length > 2) {
        len = *(p_buff + position + 1);
        len += 2;
        if (length < len) {
            return;
        }
        length -= len;
        for(uint8_t i = 0; i < sizeof(tws_receive_msg_process) / sizeof(tws_receive_msg_type_t); i++) {
            if (*(p_buff + position) == tws_receive_msg_process[i].type) {
                tws_receive_msg_process[i].tws_msg_process(p_buff + position + 2, len - 2);
            }
        }
        position += len;
    }
}

void user_tws_msg_sync_tws_connected(void)
{
    TRACE(0, "user_tws_msg_sync_tws_connected");
    for (uint8_t i = 0; i < sizeof(tws_receive_msg_process) / sizeof(tws_receive_msg_type_t); i++) {
        if (tws_receive_msg_process[i].tws_msg_send != NULL) {
            tws_receive_msg_process[i].tws_msg_send();
        }
    }
}

void user_tws_msg_sync_tws_disconnected(void)
{
    TRACE(0, "user_tws_msg_sync_tws_disconnected");
    for (uint8_t i = 0; i < sizeof(tws_receive_msg_process) / sizeof(tws_receive_msg_type_t); i++) {
        if (tws_receive_msg_process[i].tws_msg_init != NULL) {
            tws_receive_msg_process[i].tws_msg_init();
        }
    }
}

#endif

#if defined(PRODUCT_PM136)
void ux_master_sync_shipmode(void)
{
    uint8_t send_buf[1] = {0};
    send_buf[0] = app_user_get_ux_enter_shipmode();
    user_tws_msg_send(TWS_MSG_SYNC_UX_SHIPMODE, (uint8_t)sizeof(send_buf), send_buf);
}
#endif
