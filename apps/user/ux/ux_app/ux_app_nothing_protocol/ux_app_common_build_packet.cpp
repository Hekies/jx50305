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
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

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
    return COMMON_EQ_MODE_BYPASS;
}

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_dirac_opteo_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_dirac_opteo_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_hires_codec(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_hires_codec(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_audiodo_sound_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_audiodo_sound_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_audiodo_sound_connected(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_audiodo_sound_connected(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_paired_device_list(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_device_connect(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_extra_feature_status(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_extra_feature_status(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_find_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_set_ear_leak_detect(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_protocol_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_config(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_status(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_name(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_model_id(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_device_color_id(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

void ux_app_common_build_get_all_features(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{

}

const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_common_build_get_battery_level, GET_BATTERY_LEVEL_EVENT}, // 获取设备电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_common_build_get_eq_mode, GET_EQ_MODE_EVENT},                         // 获取当前EQ模式
    {ux_app_common_build_set_eq_mode, SET_EQ_MODE_EVENT},                         // 设置EQ模式
    {ux_app_common_build_get_dirac_opteo_eq_mode, GET_DIRAC_OPTEO_EQ_MODE_EVENT}, // 获取Dirac Opteo EQ模式
    {ux_app_common_build_set_dirac_opteo_eq_mode, SET_DIRAC_OPTEO_EQ_MODE_EVENT}, // 设置Dirac Opteo EQ模式

    // 音频编码
    {ux_app_common_build_get_hires_codec, GET_HIRES_CODEC_EVENT}, // 获取高清音频编码格式
    {ux_app_common_build_set_hires_codec, SET_HIRES_CODEC_EVENT}, // 设置高清音频编码格式

    // 音效增强
    {ux_app_common_build_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_common_build_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
    {ux_app_common_build_get_spatial_sound, GET_SPATIAL_SOUND_EVENT},         // 获取空间音效
    {ux_app_common_build_set_spatial_sound, SET_SPATIAL_SOUND_EVENT},         // 设置空间音效

    // AudioDo音效
    {ux_app_common_build_get_audiodo_sound_switch, GET_AUDIODO_SOUND_SWITCH_EVENT},       // 获取AudioDo音效开关状态
    {ux_app_common_build_set_audiodo_sound_switch, SET_AUDIODO_SOUND_SWITCH_EVENT},       // 设置AudioDo音效开关状态
    {ux_app_common_build_get_audiodo_sound_connected, GET_AUDIODO_SOUND_CONNECTED_EVENT}, // 获取AudioDo音效连接状态
    {ux_app_common_build_set_audiodo_sound_connected, SET_AUDIODO_SOUND_CONNECTED_EVENT}, // 设置AudioDo音效连接状态

    //------------------- 降噪功能 -------------------
    {ux_app_common_build_get_anc_mode, GET_ANC_MODE_EVENT}, // 获取ANC模式
    {ux_app_common_build_set_anc_mode, SET_ANC_MODE_EVENT}, // 设置ANC模式

    //------------------- 连接相关 -------------------
    {ux_app_common_build_get_paired_device_list, GET_PAIRED_DEVICE_LIST_EVENT}, // 获取耳机配对连接列表
    {ux_app_common_build_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},   // 获取双连接开关状态
    {ux_app_common_build_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},   // 设置双连接开关状态
    {ux_app_common_build_set_device_connect, SET_DEViCE_CONNECT_EVENT},         // 设置设备连接或断开

    //------------------- 设备功能配置 -------------------
    {ux_app_common_build_get_extra_feature_status, GET_EXTRA_FEATURE_STATUS_EVENT}, // 获取耳机特殊功能状态
    {ux_app_common_build_set_extra_feature_status, SET_EXTRA_FEATURE_STATUS_EVENT}, // 设置耳机特殊功能状态
    {ux_app_common_build_get_button, GET_BUTTON_EVENT},                             // 获取按键事件
    {ux_app_common_build_set_button, SET_BUTTON_EVENT},                             // 设置按键事件
    {ux_app_common_build_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},     // 获取低延时开关状态
    {ux_app_common_build_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},     // 设置低延时开关状态

    //------------------- 其他功能 -------------------
    {ux_app_common_build_set_find_earbuds, SET_FIND_EARBUDS_EVENT},       // 设置耳机查找功能
    {ux_app_common_build_set_ear_leak_detect, SET_EAR_LEAK_DETECT_EVENT}, // 设置耳道检测功能

    //------------------- 基础设备信息 -------------------
    {ux_app_common_build_get_protocol_version, GET_PROTOCOL_VERSION_EVENT}, // 获取协议版本号
    {ux_app_common_build_get_device_version, GET_DEVICE_VERSION_EVENT},     // 获取耳机版本号
    {ux_app_common_build_get_device_config, GET_DEVICE_CONFIG_EVENT},       // 获取设备配置信息
    {ux_app_common_build_get_device_status, GET_DEVICE_STATUS_EVENT},       // 获取设备状态
    {ux_app_common_build_get_device_name, GET_DEVICE_NAME_EVENT},           // 获取耳机蓝牙名称
    {ux_app_common_build_get_device_model_id, GET_DEVICE_MODEL_ID_EVENT},   // 获取耳机型号
    {ux_app_common_build_get_device_color_id, GET_DEVICE_COLOR_ID_EVENT},   // 获取耳机颜色
    {ux_app_common_build_get_all_features, GET_ALL_FEATURES_EVENT},         // 查询耳机支持的所有功能
};

const size_t ux_app_common_build_func_handle_size = sizeof(ux_app_common_build_func_handle) / sizeof(ux_app_common_build_func_handle_t);