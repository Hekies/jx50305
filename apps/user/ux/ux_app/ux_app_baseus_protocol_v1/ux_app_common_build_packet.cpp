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
#include "app_tws_ibrt_conn.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "audio_anc.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_public.h"
#include "ux_app_common_init.h"

common_key_operation_e ux_app_common_build_convert_wear_operation_to_key_operation(WearSdkKeyOperation wear_operation)
{
    for (size_t i = 0; i < ux_app_parse_payload_key_operation_map_size; i++)
    {
        if (common_operation_map_entry[i].wear_operation == wear_operation)
        {
            return common_operation_map_entry[i].key_operation;
        }
    }
    return KEY_OPERATION_NONE;
}

common_eq_mode_e ux_app_common_build_convert_eq_mode_to_common_eq_mode(EQ_MODE_E eq_mode)
{
    for (size_t i = 0; i < ux_app_parse_payload_eq_mode_map_size; i++)
    {
        if (common_eq_mode_map_entry[i].audio_eq_mode == eq_mode)
        {
            return common_eq_mode_map_entry[i].common_eq_mode;
        }
    }
    return COMMON_EQ_MODE_DEFAULT;
}

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_battery_level \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_battery_level module_data is NULL\n");
        return;
    }
    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_BATTERY_LEVEL_EVENT;
    pkt->payload[index++] = battery_level->left_ear_battery;
    pkt->payload[index++] = 0x00;
    pkt->payload[index++] = battery_level->right_ear_battery;
    pkt->payload[index++] = 0x01;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_EQ_MODE_EVENT;
    pkt->payload[index++] = (common_eq_mode_e)ux_app_common_build_convert_eq_mode_to_common_eq_mode((EQ_MODE_E)eq_mode->eq_mode);
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_EQ_MODE_EVENT;
    pkt->payload[index++] = eq_mode->is_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_button \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_BUTTON_EVENT;
    pkt->payload[index++] = ux_app_common_build_convert_wear_operation_to_key_operation((WearSdkKeyOperation)custom_key->operation);
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_button \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_BUTTON_EVENT;
    pkt->payload[index++] = custom_key->is_set_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_factory_reset_support(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_factory_reset_support \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_factory_reset_support module_data is NULL\n");
        return;
    }

    ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_FACTORY_RESET_SUPPORT_EVENT;
    pkt->payload[index++] = factory_reset->is_support;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_factory_reset(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset \n");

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

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_LOW_LATENCY_SWITCH_EVENT;
    pkt->payload[index++] = low_latency_switch->is_low_latency;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_LOW_LATENCY_SWITCH_EVENT;
    pkt->payload[index++] = low_latency_switch->is_low_latency_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_anc_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_anc_switch module_data is NULL\n");
        return;
    }

    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_ANC_MODE_EVENT;

    // noise_mode
    if (anc_mode->noise_mode == UX_APP_NOISE_OFF)
    {
        pkt->payload[index++] = 0x00;
    }
    else if (anc_mode->noise_mode >= UX_APP_NOISE_STRONG && anc_mode->noise_mode <= UX_APP_NOISE_ADAPT)
    {
        pkt->payload[index++] = 0x01;
    }
    else if (anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
    {
        pkt->payload[index++] = 0x02;
    }

    // noise_level
    if (anc_mode->noise_mode == UX_APP_NOISE_OFF || anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
    {
        pkt->payload[index++] = 0xff; // 关闭模式和通透模式的降噪level为0xff
    }
    else
    {
        if (anc_mode->noise_mode == UX_APP_NOISE_STRONG)
        {
            pkt->payload[index++] = 0x06;
        }
        else if (anc_mode->noise_mode == UX_APP_NOISE_NORMAL)
        {
            pkt->payload[index++] = 0x07;
        }
        else if (anc_mode->noise_mode == UX_APP_NOISE_WEAK)
        {
            pkt->payload[index++] = 0x05;
        }
        else if (anc_mode->noise_mode == UX_APP_NOISE_ADAPT)
        {
            pkt->payload[index++] = 0x04;
        }
    }
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_anc_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_anc_switch module_data is NULL\n");
        return;
    }

    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_ANC_MODE_EVENT;
    pkt->payload[index++] = anc_mode->is_anc_mode_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_SPATIAL_SOUND_EVENT;
    pkt->payload[index++] = spatial_sound->spatial_sound_mode;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_SPATIAL_SOUND_EVENT;
    pkt->payload[index++] = spatial_sound->is_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_wind_noise_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_WIND_NOISE_SWITCH_EVENT;
    pkt->payload[index++] = wind_noise->is_wind_noise;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_wind_noise_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_WIND_NOISE_SWITCH_EVENT;
    pkt->payload[index++] = wind_noise->is_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_sleep_mode \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_SLEEP_MODE_EVENT;
    pkt->payload[index++] = sleep_mode->is_sleep_mode;
    pkt->payload[index++] = sleep_mode->music_index;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_sleep_mode \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_SLEEP_MODE_EVENT;
    pkt->payload[index++] = sleep_mode->is_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_get_device_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_device_version \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_version module_data is NULL\n");
        return;
    }
}

void ux_app_common_build_send_firmware_size_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_send_firmware_size_version \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_send_firmware_size_version module_data is NULL\n");
        return;
    }
}

void ux_app_common_build_end_firmware_data(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_end_firmware_data \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_end_firmware_data module_data is NULL\n");
        return;
    }
}

void ux_app_common_build_confirm_firmware_transfer(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_confirm_firmware_transfer \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_confirm_firmware_transfer module_data is NULL\n");
        return;
    }
}

void ux_app_common_build_get_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_LDAC_SWITCH_EVENT;
    pkt->payload[index++] = ldac_switch->is_ldac;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_ldac_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_LDAC_SWITCH_EVENT;
    pkt->payload[index++] = ldac_switch->is_ldac_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);    
}

void ux_app_common_build_get_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_get_bass_boost_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = GET_BASS_BOOST_SWITCH_EVENT;
    pkt->payload[index++] = bass_boost_switch->is_bass_boost;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

void ux_app_common_build_set_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    APP_LOG_DBG(0, "ux_app_common_build_set_bass_boost_switch \n");

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)ux_app_module_data->module_data;

    int index = 0;
    pkt->command = SET_BASS_BOOST_SWITCH_EVENT;
    pkt->payload[index++] = bass_boost_switch->is_bass_boost_switch_success;
    pkt->payload_len = index;

    DUMP8("0x%02x ", (uint8_t *)pkt, pkt->payload_len + 4);
}

const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[] = {
    // 电量显示
    {ux_app_common_build_get_battery_level, GET_BATTERY_LEVEL_EVENT}, // 获取设备电量

    // EQ模式
    {ux_app_common_build_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取当前EQ模式
    {ux_app_common_build_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式

    // 按键功能配置
    {ux_app_common_build_get_button, GET_BUTTON_EVENT}, // 获取按键事件
    {ux_app_common_build_set_button, SET_BUTTON_EVENT}, // 设置按键事件

    // 恢复出厂设置
    {ux_app_common_build_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_common_build_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置

    // 低延时开关
    {ux_app_common_build_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT}, // 获取低延时开关状态
    {ux_app_common_build_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT}, // 设置低延时开关状态

    // ANC
    {ux_app_common_build_get_anc_mode, GET_ANC_MODE_EVENT}, // 获取ANC模式
    {ux_app_common_build_set_anc_mode, SET_ANC_MODE_EVENT}, // 设置ANC模式

    // 空间音效
    {ux_app_common_build_get_spatial_sound, GET_SPATIAL_SOUND_EVENT}, // 获取空间音效
    {ux_app_common_build_set_spatial_sound, SET_SPATIAL_SOUND_EVENT}, // 设置空间音效

    // 抗风噪开关
    {ux_app_common_build_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_common_build_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    // 助眠模式
    {ux_app_common_build_get_sleep_mode, GET_SLEEP_MODE_EVENT}, // 获取助眠模式
    {ux_app_common_build_set_sleep_mode, SET_SLEEP_MODE_EVENT}, // 设置助眠模式

    // 听力保护

    // OTA
    {ux_app_common_build_get_device_version, GET_DEVICE_VERSION_EVENT},                 // 获取耳机版本号
    {ux_app_common_build_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_common_build_end_firmware_data, SEND_FIRMWARE_DATA_EVENT},                  // 传输固件数据
    {ux_app_common_build_confirm_firmware_transfer, CONFIRM_FIRMWARE_TRANSFER_EVENT},   // 确认传输完成

    // LDAC
    {ux_app_common_build_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_common_build_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态

    // 低音增强
    {ux_app_common_build_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_common_build_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
};

const size_t ux_app_common_build_func_handle_size = sizeof(ux_app_common_build_func_handle) / sizeof(ux_app_common_build_func_handle_t);