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
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_common_build_packet.cpp*/
/*brief: 业务层用于组包*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "audio_anc.h"
#include "adapter_audio.h"
#include "user_audio.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

void ux_app_common_build_convert_wear_operation_to_key_operation(WearSdkKeyOperation wear_operation)
{
}

void ux_app_common_build_convert_eq_mode_to_common_eq_mode(EQ_MODE_E eq_mode)
{
}

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_left_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_left_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_LEFT_BATTERY_LEVEL_EVENT;
    pkt->payload[index++] = battery_level->left_ear_battery;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_left_battery_level left_ear_battery: %d\n", battery_level->left_ear_battery);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_right_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_right_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_RIGHT_BATTERY_LEVEL_EVENT;
    pkt->payload[index++] = 0x00;
    pkt->payload[index++] = battery_level->right_ear_battery;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_right_battery_level right_ear_battery: %d\n", battery_level->right_ear_battery);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_box_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_box_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt ->command = GET_BOX_BATTERY_LEVEL_EVENT;
    pkt->payload[index++] = 0x00;
    pkt->payload[index++] = battery_level->box_battery;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_box_battery_level box_battery: %d\n", battery_level->box_battery);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)ux_app_module_data->module_data;

    if(eq_mode->is_switch_success == 0)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode is_switch_success is 0\n");
        return;
    }

    int index = 0;
    pkt->command = SET_EQ_MODE_EVENT;
    pkt->payload[index++] = eq_mode->is_switch_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode is_success\n");
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_dynamic_eq_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_dynamic_eq_switch module_data is NULL\n");
        return;
    }

    ux_app_dynamic_eq_switch_t *eq_switch = (ux_app_dynamic_eq_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_DYNAMIC_EQ_SWITCH_EVENT;
    pkt->payload[index++] = 0x00;
    pkt->payload[index++] = eq_switch->is_open;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_dynamic_eq_switch is_open: %d\n", eq_switch->is_open);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_dynamic_eq_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_dynamic_eq_switch module_data is NULL\n");
        return;
    }

    ux_app_dynamic_eq_switch_t *eq_switch = (ux_app_dynamic_eq_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_DYNAMIC_EQ_SWITCH_EVENT;
    pkt->payload[index++] = eq_switch->is_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_dynamic_eq_switch is_success: %d\n", eq_switch->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

#ifdef A2DP_LDAC_ON
void ux_app_common_build_get_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_LDAC_SWITCH_EVENT;
    pkt->payload[index++] = 0x00;
    pkt->payload[index++] = ldac_switch->is_ldac;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch ldac_switch: %d\n", ldac_switch->is_ldac);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_LDAC_SWITCH_EVENT;
    pkt->payload[index++] = ldac_switch->is_ldac_switch_success;

    APP_LOG_DBG(0, "ux_app_common_build_set_ldac_switch is_ldac_switch_success:%d\n", ldac_switch->is_ldac_switch_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}
#endif

void ux_app_common_build_get_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_SPATIAL_SOUND_EVENT;

    pkt->payload[index++] = 0x00; // 占位符
    uint8_t module_mode = spatial_sound->spatial_sound_mode;
    uint8_t converted_mode = ux_app_parse_payload_convert_from_module_to_payload_by_table(module_mode, COMMON_SPATIAL_SOUND_NORMAL, PAYLOAD_MAP_TABLE_SPATIAL_SOUND);

    if (converted_mode == COMMON_SPATIAL_SOUND_NORMAL)
    {
        pkt->payload[index++] = 0x00; // 未启用杜比
    }
    else if (converted_mode == COMMON_SPATIAL_SOUND_MUSIC || converted_mode == COMMON_SPATIAL_SOUND_CINEMA)
    {
        pkt->payload[index++] = 0x01; // 启用杜比
        pkt->payload[index++] = converted_mode;
    }

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound module_mode:%d converted_mode:%d\n", module_mode, converted_mode);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_SPATIAL_SOUND_EVENT;
    pkt->payload[index++] = spatial_sound->is_switch_success;

    APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound is_switch_success:%d\n", spatial_sound->is_switch_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_dolby_support(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_dolby_support module_data is NULL\n");
        return;
    }

    ux_app_dolby_support_t *dolby_support = (ux_app_dolby_support_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SWITCH_SPATIAL_SOUND_EVENT;
    pkt->payload[index++] = dolby_support->is_success;

    APP_LOG_DBG(0, "ux_app_common_build_set_dolby_support is_success:%d\n", dolby_support->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_switch_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_switch_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SWITCH_SPATIAL_SOUND_EVENT;

    pkt->payload[index++] = 0x00; // 占位符
    uint8_t module_mode = spatial_sound->spatial_sound_mode;
    uint8_t converted_mode = ux_app_parse_payload_convert_from_module_to_payload_by_table(module_mode, COMMON_SPATIAL_SOUND_NORMAL, PAYLOAD_MAP_TABLE_SPATIAL_SOUND);

    if (converted_mode == COMMON_SPATIAL_SOUND_NORMAL)
    {
        pkt->payload[index++] = 0x00; // 未启用杜比
    }
    else if (converted_mode == COMMON_SPATIAL_SOUND_MUSIC || converted_mode == COMMON_SPATIAL_SOUND_CINEMA)
    {
        pkt->payload[index++] = 0x01; // 启用杜比
        pkt->payload[index++] = converted_mode;
    }

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_switch_spatial_sound module_mode:%d converted_mode:%d\n", module_mode, converted_mode);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_hearing_protection(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_hearing_protection(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;
    ux_app_ear_config_t left_ear_config = custom_key->ear_configs[LEFT_KEY];
    ux_app_ear_config_t right_ear_config = custom_key->ear_configs[RIGHT_KEY];
    uint8_t left_gesture_size = left_ear_config.gesture_count;
    uint8_t right_gesture_size = right_ear_config.gesture_count;
    uint8_t operation_temp = KEY_OPERATION_NONE;
    uint8_t gesture_temp = KEY_CLICK_EVENT;
    user_key_ear_type ear_key = LEFT_KEY;

    int index = 0;
    pkt->command = GET_BUTTON_EVENT;
    //左耳按键
    for (int i = 0; i < left_gesture_size; i++)
    {
        if(left_gesture_size == 0){
            APP_LOG_DBG(0, "ux_app_common_build_get_button left_gesture_size is 0\n");
            break;
        }
        ear_key = LEFT_KEY;
        gesture_temp = left_ear_config.gesture_configs[i].gesture;
        operation_temp = left_ear_config.gesture_configs[i].operation;
        gesture_temp = ux_app_parse_payload_convert_ear_key_event_to_common_key_event(ear_key,(key_event)gesture_temp);
        operation_temp = ux_app_parse_payload_convert_from_module_to_payload_by_table(operation_temp,KEY_OPERATION_NONE,PAYLOAD_MAP_TABLE_OPERATION);
        //赋值按键指令
        pkt->payload[index++] = gesture_temp;
        //赋值功能
        pkt->payload[index++] = operation_temp;
    }
    //右耳按键
    for (int j = 0; j < right_gesture_size; j++)
    {
        if(right_gesture_size == 0){
            APP_LOG_DBG(0, "ux_app_common_build_get_button right_gesture_size is 0\n");
            break;
        }
        ear_key = RIGHT_KEY;
        gesture_temp = right_ear_config.gesture_configs[j].gesture;
        operation_temp = right_ear_config.gesture_configs[j].operation;
        gesture_temp = ux_app_parse_payload_convert_ear_key_event_to_common_key_event(ear_key,(key_event)gesture_temp);
        operation_temp = ux_app_parse_payload_convert_from_module_to_payload_by_table(operation_temp,KEY_OPERATION_NONE,PAYLOAD_MAP_TABLE_OPERATION);
        //赋值按键指令
        pkt->payload[index++] = gesture_temp;
        //赋值功能
        pkt->payload[index++] = operation_temp;
    }
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_button success\n");
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = SET_BUTTON_EVENT;

    module_validate_result_e validate_result = ux_app_module_get_last_validate_result();
    switch (validate_result)
    {
    case VALIDATE_FAIL_IN_MUSIC:
        pkt->payload[index++] = false;
        break;
    case VALIDATE_FAIL_IN_CALL:
        pkt->payload[index++] = false;
        break;
    case VALIDATE_PASS:
        pkt->payload[index++] = custom_key->is_set_success;
        break;
    default:
        pkt->payload[index++] = false;
        break;
    }
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_button validate_result:%d,is_set_success:%d\n",validate_result,custom_key->is_set_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_reset_buttons(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_reset_buttons module_data is NULL\n");
        return;
    }
    //重置和查询按键返回信息是相同的
    ux_app_common_build_get_button(remote, pkt, ux_app_module_data);

    int index = 0;
    pkt->command = SET_RESET_BUTTONS_EVENT;
    if(pkt->payload_len == 0){
        APP_LOG_DBG(0, "ux_app_common_build_set_reset_buttons Setting failed\n");
        pkt->payload[index++] = 0x00;
        pkt->payload[index++] = 0x00;
        pkt->payload_len = index;
        APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
    }
}

void ux_app_common_build_get_factory_reset_support(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_factory_reset(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset module_data is NULL\n");
        return;
    }

    ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_FACTORY_RESET_EVENT;
    pkt->payload[index++] = factory_reset->is_reset_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset is_reset_success: %d\n", factory_reset->is_reset_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_LOW_LATENCY_SWITCH_EVENT;
    pkt->payload[index++] = low_latency->is_low_latency;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch is_low_latency: %d\n", low_latency->is_low_latency);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_LOW_LATENCY_SWITCH_EVENT;
    pkt->payload[index++] = low_latency->is_low_latency_switch_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch is_low_latency_switch_success: %d\n", low_latency->is_low_latency_switch_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_find_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_find_left_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_find_left_earbuds module_data is NULL\n");
        return;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_FIND_LEFT_EARBUDS_EVENT;
    pkt->payload[index++] = find_earbuds->is_left_start;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_find_left_earbuds is_left_start: %d\n", find_earbuds->is_left_start);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_find_left_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_find_left_earbuds module_data is NULL\n");
        return;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_FIND_LEFT_EARBUDS_EVENT;
    pkt->payload[index++] = find_earbuds->is_set_success;

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_find_left_earbuds is_set_success:%d\n", find_earbuds->is_set_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_find_right_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_find_right_earbuds module_data is NULL\n");
        return;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_FIND_RIGHT_EARBUDS_EVENT;
    pkt->payload[index++] = find_earbuds->is_right_start;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_find_right_earbuds is_right_start: %d\n", find_earbuds->is_right_start);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_find_right_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_find_right_earbuds module_data is NULL\n");
        return;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_FIND_RIGHT_EARBUDS_EVENT;
    pkt->payload[index++] = find_earbuds->is_set_success;

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_find_right_earbuds is_set_success:%d\n", find_earbuds->is_set_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_MULTIPOINT_SWITCH_EVENT;
    pkt->payload[index++] = multipoint_switch->is_multipoint;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_multipoint_switch is_multipoint: %d\n", multipoint_switch->is_multipoint);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_MULTIPOINT_SWITCH_EVENT;
    pkt->payload[index++] = multipoint_switch->is_switch_success;

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_multipoint_switch is_switch_success:%d\n", multipoint_switch->is_switch_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_device_connected_count(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_pairing_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_device_connect_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_device_connect_state module_data is NULL\n");
        return;
    }

    ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_DEVICE_CONNECT_STATE_EVENT;
    pkt->payload[index++] = device_connect_state->is_operation_success;

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_device_connect_state is_operation_success:%d\n", device_connect_state->is_operation_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_paired_list(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    uint8_t send_index = g_paired_list.send_index;   // 当前要发送数据的索引
    uint8_t total_count = g_paired_list.total_count; // 总共的设备数量

    if (send_index >= total_count)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_paired_list send_index >= total_count\n");
        return;
    }

    ux_app_bt_device_info_t bt_device_info = g_paired_list.device_list[send_index];

    int index = 0;
    pkt->command = GET_PAIRED_LIST_EVENT;
    pkt->payload[index++] = bt_device_info.index + 1;
    pkt->payload[index++] = bt_device_info.is_connected;

    // 填充蓝牙地址
    for (uint8_t i = 0; i < 6; i++)
    {
        pkt->payload[index++] = bt_device_info.mac_addr[i];
    }

    // 填充设备名称
    const int MAX_NAME_BYTES = PAYLOAD_MAX_SIZE - index - 1; // 留1字节余量
    int name_bytes_copied = 0;

    for (uint8_t j = 0; j < 32 && name_bytes_copied < MAX_NAME_BYTES; j++)
    {
        if (bt_device_info.device_name[j] == '\0')
        {
            break;
        }

        pkt->payload[index++] = bt_device_info.device_name[j];
        name_bytes_copied++;
    }

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_paired_list send_index: %d\n", g_paired_list.send_index);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_restart(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_restart module_data is NULL\n");
        return;
    }

    int index = 0;
    pkt->command = SET_RESTART_EVENT;
    pkt->payload[index++] = 1;

    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_restart success\n");
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_wear_check_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_WEAR_CHECK_SWITCH_EVENT;
    pkt->payload[index++] = wear_check_switch->is_open;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_wear_check_switch is_open: %d\n", wear_check_switch->is_open);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_wear_check_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_WEAR_CHECK_SWITCH_EVENT;
    pkt->payload[index++] = wear_check_switch->is_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_wear_check_switch is_success:%d\n", wear_check_switch->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_pumpwater_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_pumpwater_switch module_data is NULL\n");
        return;
    }

    ux_app_pumpWater_switch_t *pumpWater_switch = (ux_app_pumpWater_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_PUMPWATER_SWITCH_EVENT;
    pkt->payload[index++] = pumpWater_switch->is_open;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_pumpwater_switch is_open: %d\n", pumpWater_switch->is_open);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_pumpwater_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_pumpwater_switch module_data is NULL\n");
        return;
    }

    ux_app_pumpWater_switch_t *pumpWater_switch = (ux_app_pumpWater_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_PUMPWATER_SWITCH_EVENT;
    pkt->payload[index++] = pumpWater_switch->is_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_pumpwater_switch is_success:%d\n", pumpWater_switch->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_tone_language(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_tone_language module_data is NULL\n");
        return;
    }

    ux_app_tone_language_t *tone_language = (ux_app_tone_language_t *)ux_app_module_data->module_data;
    uint8_t type = tone_language->type;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_TONE_LANGUAGE_EVENT;
    pkt->payload[index++] = ux_app_parse_payload_convert_from_module_to_payload_by_table(type, COMMON_TONE_TYPE_ENGLISH, PAYLOAD_MAP_TABLE_TONE_LANGUAGE);
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_tone_language type: %d\n", type);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_tone_language(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_tone_language module_data is NULL\n");
        return;
    }

    ux_app_tone_language_t *tone_language = (ux_app_tone_language_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_TONE_LANGUAGE_EVENT;
    pkt->payload[index++] = tone_language->is_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_tone_language is_success:%d\n", tone_language->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_tone_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_tone_level module_data is NULL\n");
        return;
    }

    ux_app_tone_level_t *tone_level = (ux_app_tone_level_t *)ux_app_module_data->module_data;
    uint8_t level = SET_MAX_MIN(100, 0, tone_level->level);

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_TONE_LEVEL_EVENT;
    pkt->payload[index++] = level;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_tone_level level: %d\n", tone_level->level);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_tone_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_tone_level module_data is NULL\n");
        return;
    }

    ux_app_tone_level_t *tone_level = (ux_app_tone_level_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_TONE_LEVEL_EVENT;
    pkt->payload[index++] = tone_level->is_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_tone_level is_success:%d\n", tone_level->is_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_disable_touch_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_disable_touch_switch module_data is NULL\n");
        return;
    }

    ux_app_disable_touch_switch_t *disable_touch_switch = (ux_app_disable_touch_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_DISABLE_TOUCH_SWITCH_EVENT;
    pkt->payload[index++] = disable_touch_switch->is_disable_touch;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_disable_touch_switch is_disable_touch_switch: %d\n", disable_touch_switch->is_disable_touch);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_set_disable_touch_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_disable_touch_switch module_data is NULL\n");
        return;
    }

    ux_app_disable_touch_switch_t *disable_touch_switch = (ux_app_disable_touch_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_DISABLE_TOUCH_SWITCH_EVENT;
    pkt->payload[index++] = disable_touch_switch->is_disable_touch_success;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_set_disable_touch_switch is_disable_touch_success:%d\n", disable_touch_switch->is_disable_touch_success);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_set_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_send_firmware_size_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_firmware_transfer_progress(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_firmware_transfer_finish(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_device_mac(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

void ux_app_common_build_get_device_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_version module_data is NULL\n");
        return;
    }

    ux_app_device_version_t *device_version = (ux_app_device_version_t *)ux_app_module_data->module_data;

    // 解析编译日期 "Jun 10 2025 15:07:06" -> "20250610"
    char date_str[9] = {0}; // YYYYMMDD + '\0'

    if (strlen((char *)device_version->build_date) > 0)
    {
        const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

        char month_str[4] = {0};
        int day = 0;
        int year = 0;

        if (sscanf((char *)device_version->build_date, "%s %d %d", month_str, &day, &year) == 3)
        {
            int month = 0;
            for (int i = 0; i < 12; i++)
            {
                if (strcmp(month_str, months[i]) == 0)
                {
                    month = i + 1;
                    break;
                }
            }

            snprintf(date_str, sizeof(date_str), "%04d%02d%02d", year, month, day);
            APP_LOG_DBG(0, "ux_app_common_build_get_device_version parsed date: %s from %s\n", date_str, device_version->build_date);
        }
        else
        {
            strcpy(date_str, "20250101");
            APP_LOG_DBG(0, "ux_app_common_build_get_device_version failed to parse date, using default\n");
        }
    }
    else
    {
        strcpy(date_str, "20250101");
        APP_LOG_DBG(0, "ux_app_common_build_get_device_version no build date, using default\n");
    }

    // 构建版本字符串: S7_20250610_v1.0.0
    char version_string[32] = {0};
    snprintf(version_string, sizeof(version_string), "S7_%s_v%d.%d.%d",
             date_str,
             device_version->version[1],
             device_version->version[2],
             device_version->version[3]);

    int index = 0;
    size_t version_str_len = strlen(version_string);
    memcpy(&pkt->payload[index], version_string, version_str_len);
    index += version_str_len;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_device_version final version_string: %s\n", version_string);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_bt_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_bt_state module_data is NULL\n");
        return;
    }

    ux_app_device_mac_t *device_mac = (ux_app_device_mac_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_BT_STATE_EVENT;
    pkt->payload[index++] = device_mac->is_bt_connected;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_bt_state is_bt_connected: %d\n", device_mac->is_bt_connected);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_device_color_id(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_color_id module_data is NULL\n");
        return;
    }

    ux_app_device_color_id_t *device_color_id = (ux_app_device_color_id_t *)ux_app_module_data->module_data;
    uint8_t color_id = COMMON_EAR_COLOR_BLACK; // 默认颜色

    color_id = ux_app_parse_payload_convert_from_module_to_payload_by_table(device_color_id->color_id, COMMON_EAR_COLOR_BLACK, PAYLOAD_MAP_TABLE_EAR_COLOR);

    int index = 0;
    pkt->payload[index++] = 0x00;
    pkt->command = GET_DEVICE_COLOR_ID_EVENT;
    pkt->payload[index++] = color_id;
    pkt->payload_len = index;

    APP_LOG_DBG(0, "ux_app_common_build_get_device_color_id color_id: %d\n", color_id);
    APP_LOG_DUMP((uint8_t *)pkt->payload, pkt->payload_len);
}

void ux_app_common_build_get_all_features(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
}

const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_common_build_get_battery_level, GET_BATTERY_LEVEL_EVENT},             // 获取设备电量
    {ux_app_common_build_get_left_battery_level, GET_LEFT_BATTERY_LEVEL_EVENT},   // 获取左耳电量
    {ux_app_common_build_get_right_battery_level, GET_RIGHT_BATTERY_LEVEL_EVENT}, // 获取右耳电量
    {ux_app_common_build_get_box_battery_level, GET_BOX_BATTERY_LEVEL_EVENT},     // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_common_build_get_eq_mode, GET_EQ_MODE_EVENT},                           // 获取当前EQ模式
    {ux_app_common_build_set_eq_mode, SET_EQ_MODE_EVENT},                           // 设置EQ模式
    {ux_app_common_build_get_dynamic_eq_switch, GET_DYNAMIC_EQ_SWITCH_EVENT},       // 获取动态EQ开关状态
    {ux_app_common_build_set_dynamic_eq_switch, SET_DYNAMIC_EQ_SWITCH_EVENT},       // 设置动态EQ开关状态
#ifdef A2DP_LDAC_ON
    // 音频编码
    {ux_app_common_build_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_common_build_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态
#endif
    // 音效增强
    {ux_app_common_build_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_common_build_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
    {ux_app_common_build_get_spatial_sound, GET_SPATIAL_SOUND_EVENT},         // 获取空间音效
    {ux_app_common_build_set_spatial_sound, SET_SPATIAL_SOUND_EVENT},         // 设置空间音效
    {ux_app_common_build_set_dolby_support, SET_DOLBY_SUPPORT_EVENT},         // 手机是否支持 Dolby音效
    {ux_app_common_build_switch_spatial_sound, SWITCH_SPATIAL_SOUND_EVENT},   // 切换空间音效模式

    {ux_app_common_build_get_dynamic_sound, GET_DYNAMIC_SOUND_EVENT}, // 获取动态音效状态
    {ux_app_common_build_set_dynamic_sound, SET_DYNAMIC_SOUND_EVENT}, // 设置动态音效状态

    // 听力保护
    {ux_app_common_build_get_hearing_protection, GET_HEARING_PROTECTION_EVENT}, // 获取听力保护开关
    {ux_app_common_build_set_hearing_protection, SET_HEARING_PROTECTION_EVENT}, // 设置听力保护开关

    //------------------- 降噪功能 -------------------
    {ux_app_common_build_get_anc_mode, GET_ANC_MODE_EVENT},                   // 获取ANC模式
    {ux_app_common_build_set_anc_mode, SET_ANC_MODE_EVENT},                   // 设置ANC模式
    {ux_app_common_build_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_common_build_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    {ux_app_common_build_get_button, GET_BUTTON_EVENT},                               // 获取按键事件
    {ux_app_common_build_set_button, SET_BUTTON_EVENT},                               // 设置按键事件
    {ux_app_common_build_set_reset_buttons, SET_RESET_BUTTONS_EVENT},                 // 重置按键事件
    {ux_app_common_build_get_disable_touch_switch, GET_DISABLE_TOUCH_SWITCH_EVENT},   // 获取[禁用全部触摸功能]开关状态
    {ux_app_common_build_set_disable_touch_switch, SET_DISABLE_TOUCH_SWITCH_EVENT},   // 设置[禁用全部触摸功能]开关状态
    {ux_app_common_build_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_common_build_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置
    {ux_app_common_build_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},       // 获取低延时开关状态
    {ux_app_common_build_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},       // 设置低延时开关状态
    {ux_app_common_build_set_find_earbuds, SET_FIND_EARBUDS_EVENT},                   // 设置查找耳机

    {ux_app_common_build_get_find_left_earbuds, GET_FIND_LEFT_EARBUDS_EVENT},          // 获取左耳机响铃状态
    {ux_app_common_build_set_find_left_earbuds, SET_FIND_LEFT_EARBUDS_EVENT},          // 设置左耳机响铃开关
    {ux_app_common_build_get_find_right_earbuds,  GET_FIND_RIGHT_EARBUDS_EVENT},       // 获取右耳机响铃状态
    {ux_app_common_build_set_find_right_earbuds,  SET_FIND_RIGHT_EARBUDS_EVENT},       // 设置右耳机响铃开关

    {ux_app_common_build_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},           // 获取双连接开关状态
    {ux_app_common_build_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},           // 设置双连接开关状态
    {ux_app_common_build_get_device_connected_count, GET_DEVICE_CONNECTED_COUNT_EVENT}, // 查询耳机已连接设备数量
    {ux_app_common_build_set_pairing_mode, SET_PAIRING_MODE_EVENT},                     // 设置耳机配对模式
    {ux_app_common_build_set_device_connect_state, SET_DEVICE_CONNECT_STATE_EVENT},     // 设置指定设备的连接状态
    {ux_app_common_build_get_paired_list, GET_PAIRED_LIST_EVENT},                       // 获取耳机连接列表

    {ux_app_common_build_set_restart, SET_RESTART_EVENT},                               // 设置重启
    {ux_app_common_build_get_wear_check_switch, GET_WEAR_CHECK_SWITCH_EVENT},           // 获取入耳检测开关状态 
    {ux_app_common_build_set_wear_check_switch, SET_WEAR_CHECK_SWITCH_EVENT},           // 设置入耳检测开关
    {ux_app_common_build_get_pumpwater_switch, GET_PUMPWATER_SWITCH_EVENT},             // 获取排水提示音开关状态 
    {ux_app_common_build_set_pumpwater_switch, SET_PUMPWATER_SWITCH_EVENT},             // 设置排水提示音开关状态
    {ux_app_common_build_get_tone_language, GET_TONE_LANGUAGE_EVENT},                   // 获取提示音语言 
    {ux_app_common_build_set_tone_language, SET_TONE_LANGUAGE_EVENT},                   // 设置提示音语言 
    {ux_app_common_build_get_tone_level, GET_TONE_LEVEL_EVENT},                         // 获取提示音音量大小 
    {ux_app_common_build_set_tone_level, SET_TONE_LEVEL_EVENT},                         // 设置提示音音量大小  

    //------------------- 助眠功能 -------------------
    {ux_app_common_build_get_sleep_mode, GET_SLEEP_MODE_EVENT}, // 获取助眠模式
    {ux_app_common_build_set_sleep_mode, SET_SLEEP_MODE_EVENT}, // 设置助眠模式

    //------------------- OTA升级 -------------------
    {ux_app_common_build_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_common_build_firmware_transfer_progress, FIRMWARE_TRANSFER_PROGRESS_EVENT}, // 固件数据传输
    {ux_app_common_build_firmware_transfer_finish, FIRMWARE_TRANSFER_FINISH_EVENT},     // 固件传输完成

    //------------------- 基础设备信息 -------------------
    {ux_app_common_build_get_device_mac, GET_DEVICE_MAC_EVENT},           // 获取耳机地址
    {ux_app_common_build_get_device_version, GET_DEVICE_VERSION_EVENT},   // 获取耳机版本号
    {ux_app_common_build_get_bt_state, GET_BT_STATE_EVENT},               // 获取经典蓝牙状态
    {ux_app_common_build_get_all_features, GET_ALL_FEATURES_EVENT},       // 查询耳机支持的所有功能
    {ux_app_common_build_get_device_color_id, GET_DEVICE_COLOR_ID_EVENT}, // 获取耳机颜色
};

const size_t ux_app_common_build_func_handle_size = sizeof(ux_app_common_build_func_handle) / sizeof(ux_app_common_build_func_handle_t);