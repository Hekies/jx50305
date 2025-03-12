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
/*file: ux_app_common_parse_payload.cpp*/
/*brief: 业务层用于解析payload 传递给功能层进行设置*/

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
#include "ux_key.h"
#include "user_audio.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

common_operation_map_entry_t common_operation_map_entry[] = {
    { WEARSDK_NONE,                            KEY_OPERATION_NONE },                    // 无功能
    { WEARSDK_PLAY_PAUSE,                      KEY_OPERATION_PLAY_PAUSE },              // 播放/暂停
    { WEARSDK_HUNGUP_ANSWER,                   KEY_OPERATION_HANG_UP_ANSWER },          // 接听/挂断
    { WEARSDK_REJECT,                          KEY_OPERATION_REJECT },                  // 拒接
    { WEARSDK_KEEP_THREE_WAY,                  KEY_OPERATION_KEEP_THREE_WAY_CALL },     // 保持三方通话
    { WEARSDK_VOLUME_UP,                       KEY_OPERATION_VOLUME_UP },               // 增大音量
    { WEARSDK_VOLUME_DOWN,                     KEY_OPERATION_VOLUME_DOWN },             // 减小音量
    { WEARSDK_BACK_SONG,                       KEY_OPERATION_PREVIOUS_TRACK },          // 上一曲
    { WEARSDK_FORWARD_SONG,                    KEY_OPERATION_NEXT_TRACK },              // 下一曲
    { WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION, KEY_OPERATION_NOISE_MODE_SWITCH },       // 降噪模式切换(OFF+ANC+通透)
    { WEARSDK_SIRI,                            KEY_OPERATION_START_VOICE_ASSISTANT },   // 自定义语音助手
    { WEARSDK_GOOGLE_SIRI,                     KEY_OPERATION_START_GOOGLE_ASSISTANT },  // 启动Google语音助手
    { WEARSDK_BISTO,                           KEY_OPERATION_START_BISTO },             // 启动Bisto
    { WEARSDK_ALEXA,                           KEY_OPERATION_START_ALEXA },             // 启动Alexa
    { WEARSDK_PLAY_COLLECTION_SONG,            KEY_OPERATION_COLLECT_FAVORITE },        // 播放收藏歌曲
    { WEARSDK_KEEP_VOLUME_UP,                  KEY_OPERATION_VOLUME_UP_LOOP },          // 持续增大音量
    { WEARSDK_KEEP_VOLUME_DOWN,                KEY_OPERATION_VOLUME_DOWN_LOOP },        // 持续减小音量
    { WEARSDK_OFF_NOISE_REDUCTION,             KEY_OPERATION_ANC_OFF_ANC },             // 降噪模式切换(OFF+ANC)
    { WEARSDK_PASSTHROUGH_OFF,                 KEY_OPERATION_ANC_OFF_TRANS },           // 降噪模式切换(OFF+通透)
    { WEARSDK_PASSTHROUGH_NOISE_REDUCTION,     KEY_OPERATION_ANC_ANC_TRANS },           // 降噪模式切换(ANC+通透)
    { WEARSDK_SYRROND_SWITCH,                  KEY_OPERATION_SPATIAL_AUDIO }            // Spatial audio切换
};


common_eq_mode_map_entry_t common_eq_mode_map_entry[] = {
    { EQ_MODE_DIRAC,                           COMMON_EQ_MODE_OPTEO},             //空间音频
    { EQ_MODE_ROCK,                            COMMON_EQ_MODE_ROCK},              //摇滚
    { EQ_MODE_ELECTRONIC,                      COMMON_EQ_MODE_ELECTRONIC},        //电音
    { EQ_MODE_POP,                             COMMON_EQ_MODE_POP},               //流行
    { EQ_MODE_ENHANCE_VOCALS,                  COMMON_EQ_MODE_ENHANCE_VOCALS},    //清晰人声
    { EQ_MODE_CLASSICAL,                       COMMON_EQ_MODE_CLASSICAL},         //古典
    { EQ_MODE_CUSTOM,                          COMMON_EQ_MODE_CUSTOM_EQ},         //自定义
    { EQ_MODE_BYPASS,                          COMMON_EQ_MODE_BYPASS}             //默认
};

const size_t ux_app_parse_payload_key_operation_map_size = sizeof(common_operation_map_entry) / sizeof(common_operation_map_entry_t);
const size_t ux_app_parse_payload_eq_mode_map_size = sizeof(common_eq_mode_map_entry) / sizeof(common_eq_mode_map_entry_t);

WearSdkKeyOperation ux_app_parse_payload_convert_key_operation_to_wear_operation(common_key_operation_e key_operation)
{
    for (size_t i = 0; i < ux_app_parse_payload_key_operation_map_size; i++)
    {
        if (common_operation_map_entry[i].key_operation == key_operation)
        {
            return common_operation_map_entry[i].wear_operation;
        }
    }
    return WEARSDK_NONE;
}

EQ_MODE_E ux_app_parse_payload_convert_common_eq_mode_to_audio_eq_mode(common_eq_mode_e eq_mode)
{
    for (size_t i = 0; i < ux_app_parse_payload_eq_mode_map_size; i++)
    {
        if (common_eq_mode_map_entry[i].common_eq_mode == eq_mode)
        {
            return common_eq_mode_map_entry[i].audio_eq_mode;
        }
    }
    return EQ_MODE_BYPASS;
}

bool ux_app_parse_payload_get_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_dirac_opteo_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_dirac_opteo_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_hires_codec(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_hires_codec(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_bass_boost_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_bass_boost_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_spatial_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_spatial_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_audiodo_sound_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_audiodo_sound_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_audiodo_sound_connected(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_audiodo_sound_connected(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_anc_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_anc_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_paired_device_list(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_multipoint_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_multipoint_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_device_connect(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_extra_feature_status(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_extra_feature_status(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_low_latency_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_low_latency_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_find_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_ear_leak_detect(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_protocol_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_config(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_status(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_name(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_model_id(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_color_id(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_all_features(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_parse_payload_get_battery_level, GET_BATTERY_LEVEL_EVENT}, // 获取设备电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_parse_payload_get_eq_mode, GET_EQ_MODE_EVENT},                         // 获取当前EQ模式
    {ux_app_parse_payload_set_eq_mode, SET_EQ_MODE_EVENT},                         // 设置EQ模式
    {ux_app_parse_payload_get_dirac_opteo_eq_mode, GET_DIRAC_OPTEO_EQ_MODE_EVENT}, // 获取Dirac Opteo EQ模式
    {ux_app_parse_payload_set_dirac_opteo_eq_mode, SET_DIRAC_OPTEO_EQ_MODE_EVENT}, // 设置Dirac Opteo EQ模式

    // 音频编码
    {ux_app_parse_payload_get_hires_codec, GET_HIRES_CODEC_EVENT}, // 获取高清音频编码格式
    {ux_app_parse_payload_set_hires_codec, SET_HIRES_CODEC_EVENT}, // 设置高清音频编码格式

    // 音效增强
    {ux_app_parse_payload_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_parse_payload_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
    {ux_app_parse_payload_get_spatial_sound, GET_SPATIAL_SOUND_EVENT},         // 获取空间音效
    {ux_app_parse_payload_set_spatial_sound, SET_SPATIAL_SOUND_EVENT},         // 设置空间音效

    // AudioDo音效
    {ux_app_parse_payload_get_audiodo_sound_switch, GET_AUDIODO_SOUND_SWITCH_EVENT},       // 获取AudioDo音效开关状态
    {ux_app_parse_payload_set_audiodo_sound_switch, SET_AUDIODO_SOUND_SWITCH_EVENT},       // 设置AudioDo音效开关状态
    {ux_app_parse_payload_get_audiodo_sound_connected, GET_AUDIODO_SOUND_CONNECTED_EVENT}, // 获取AudioDo音效连接状态
    {ux_app_parse_payload_set_audiodo_sound_connected, SET_AUDIODO_SOUND_CONNECTED_EVENT}, // 设置AudioDo音效连接状态

    //------------------- 降噪功能 -------------------
    {ux_app_parse_payload_get_anc_mode, GET_ANC_MODE_EVENT}, // 获取ANC模式
    {ux_app_parse_payload_set_anc_mode, SET_ANC_MODE_EVENT}, // 设置ANC模式

    //------------------- 连接相关 -------------------
    {ux_app_parse_payload_get_paired_device_list, GET_PAIRED_DEVICE_LIST_EVENT}, // 获取耳机配对连接列表
    {ux_app_parse_payload_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},   // 获取双连接开关状态
    {ux_app_parse_payload_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},   // 设置双连接开关状态
    {ux_app_parse_payload_set_device_connect, SET_DEViCE_CONNECT_EVENT},         // 设置设备连接或断开

    //------------------- 设备功能配置 -------------------
    {ux_app_parse_payload_get_extra_feature_status, GET_EXTRA_FEATURE_STATUS_EVENT}, // 获取耳机特殊功能状态
    {ux_app_parse_payload_set_extra_feature_status, SET_EXTRA_FEATURE_STATUS_EVENT}, // 设置耳机特殊功能状态
    {ux_app_parse_payload_get_button, GET_BUTTON_EVENT},                             // 获取按键事件
    {ux_app_parse_payload_set_button, SET_BUTTON_EVENT},                             // 设置按键事件
    {ux_app_parse_payload_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},     // 获取低延时开关状态
    {ux_app_parse_payload_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},     // 设置低延时开关状态

    //------------------- 其他功能 -------------------
    {ux_app_parse_payload_set_find_earbuds, SET_FIND_EARBUDS_EVENT},       // 设置耳机查找功能
    {ux_app_parse_payload_set_ear_leak_detect, SET_EAR_LEAK_DETECT_EVENT}, // 设置耳道检测功能

    //------------------- 基础设备信息 -------------------
    {ux_app_parse_payload_get_protocol_version, GET_PROTOCOL_VERSION_EVENT}, // 获取协议版本号
    {ux_app_parse_payload_get_device_version, GET_DEVICE_VERSION_EVENT},     // 获取耳机版本号
    {ux_app_parse_payload_get_device_config, GET_DEVICE_CONFIG_EVENT},       // 获取设备配置信息
    {ux_app_parse_payload_get_device_status, GET_DEVICE_STATUS_EVENT},       // 获取设备状态
    {ux_app_parse_payload_get_device_name, GET_DEVICE_NAME_EVENT},           // 获取耳机蓝牙名称
    {ux_app_parse_payload_get_device_model_id, GET_DEVICE_MODEL_ID_EVENT},   // 获取耳机型号
    {ux_app_parse_payload_get_device_color_id, GET_DEVICE_COLOR_ID_EVENT},   // 获取耳机颜色
    {ux_app_parse_payload_get_all_features, GET_ALL_FEATURES_EVENT},         // 查询耳机支持的所有功能
};

const size_t ux_app_parse_payload_func_handle_size = sizeof(ux_app_parse_payload_func_handle) / sizeof(ux_app_parse_payload_func_handle_t);