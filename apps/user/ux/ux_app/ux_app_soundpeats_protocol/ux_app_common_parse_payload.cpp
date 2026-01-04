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
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

const ux_app_payload_table_value_t common_operation_map[] = {
    {KEY_OPERATION_NONE,                UX_APP_OPERATION_NONE},
    {KEY_OPERATION_PLAY_PAUSE,          UX_APP_OPERATION_PLAY_PAUSE},
    {KEY_OPERATION_PREVIOUS_TRACK,      UX_APP_OPERATION_PREVIOUS_TRACK},
    {KEY_OPERATION_NEXT_TRACK,          UX_APP_OPERATION_NEXT_TRACK},
    {KEY_OPERATION_VOICE_ASSISTANT,     UX_APP_OPERATION_VOICE_ASSISTANT},
    {KEY_OPERATION_LOW_LATENCY,         UX_APP_OPERATION_LOW_LATENCY},
    {KEY_OPERATION_AMBIENT_SOUND,       UX_APP_OPERATION_AMBIENT_SOUND},
    {KEY_OPERATION_SURROUND_SOUND,      UX_APP_OPERATION_SURROUND_SOUND},
    {KEY_OPERATION_VOLUME_UP,           UX_APP_OPERATION_VOLUME_UP},     
    {KEY_OPERATION_VOLUME_DOWN,         UX_APP_OPERATION_VOLUME_DOWN},
    {KEY_OPERATION_BASS_BOOST,          UX_APP_OPERATION_BASS_BOOST},
    {KEY_OPERATION_DYNAMIC_SOUND,       UX_APP_OPERATION_DYNAMIC_SOUND},
    {KEY_OPERATION_WAKE_UP_AI,          UX_APP_OPERATION_WAKE_UP_AI},
    {KEY_OPERATION_OFF_NOISE_REDUCTION, UX_APP_OPERATION_OFF_NOISE_REDUCTION},
};

common_ear_gesture_map_entry_t common_ear_gesture_map_entry[] = {
    {COMMON_LEFT_CLICK_EVENT,           LEFT_KEY,   KEY_CLICK_EVENT},
    {COMMON_RIGHT_CLICK_EVENT,          RIGHT_KEY,  KEY_CLICK_EVENT},
    {COMMON_LEFT_DOUBLECLICK_EVENT,     LEFT_KEY,   KEY_DOUBLECLICK_EVENT},
    {COMMON_RIGHT_DOUBLECLICK_EVENT,    RIGHT_KEY,  KEY_DOUBLECLICK_EVENT},
    {COMMON_LEFT_TRIPLECLICK_EVENT,     LEFT_KEY,   KEY_TRIPLECLICK_EVENT},
    {COMMON_RIGHT_TRIPLECLICK_EVENT,    RIGHT_KEY,  KEY_TRIPLECLICK_EVENT},
    {COMMON_LEFT_LONGPRESS_EVENT,       LEFT_KEY,   KEY_LONGPRESS_EVENT},
    {COMMON_RIGHT_LONGPRESS_EVENT,      RIGHT_KEY,  KEY_LONGPRESS_EVENT},
};

common_eq_mode_map_entry_t common_eq_mode_map_entry[] = {
    {EQ_MODE_DIRAC,                            COMMON_EQ_MODE_CINEMA},           // 空间音频
    {EQ_MODE_ROCK,                             COMMON_EQ_MODE_ROCK},             // 摇滚
    {EQ_MODE_ELECTRONIC,                       COMMON_EQ_MODE_DJ},               // 电音
    {EQ_MODE_POP,                              COMMON_EQ_MODE_POP},              // 流行
    {EQ_MODE_ENHANCE_VOCALS,                   COMMON_EQ_MODE_CLEAR_VOICE},      // 清晰人声
    {EQ_MODE_CLASSICAL,                        COMMON_EQ_MODE_CLASSICAL},        // 古典
    {EQ_MODE_CUSTOM,                           COMMON_EQ_MODE_CUSTOM},           // 自定义
    {EQ_MODE_VOCAL_BOOST,                      COMMON_EQ_MODE_VOCAL_BOOST},      // 人声增强 
    {EQ_MODE_BYPASS,                           COMMON_EQ_MODE_DEFAULT}           // 默认
};

const ux_app_payload_table_value_t common_spatial_sound_mode_map[] = {
    {COMMON_SPATIAL_SOUND_NORMAL, UX_APP_SPATIAL_SOUND_NORMAL},
    {COMMON_SPATIAL_SOUND_MUSIC, UX_APP_SPATIAL_SOUND_MUSIC},
    {COMMON_SPATIAL_SOUND_CINEMA, UX_APP_SPATIAL_SOUND_CINEMA},
};

const ux_app_payload_table_value_t common_ear_color_map[] = {
    {COMMON_EAR_COLOR_INVALID,              UX_APP_EAR_COLOR_INVALID},
    {COMMON_EAR_COLOR_BLACK,                UX_APP_EAR_COLOR_BLACK},
    {COMMON_EAR_COLOR_WHITE,                UX_APP_EAR_COLOR_WHITE},
    {COMMON_EAR_COLOR_GRAY,                 UX_APP_EAR_COLOR_GRAY},
    {COMMON_EAR_COLOR_BLUE,                 UX_APP_EAR_COLOR_BLUE},
    {COMMON_EAR_COLOR_PINK,                 UX_APP_EAR_COLOR_PINK},
    {COMMON_EAR_COLOR_GREEN,                UX_APP_EAR_COLOR_GREEN},
    {COMMON_EAR_COLOR_PURPLE,               UX_APP_EAR_COLOR_PURPLE},
    {COMMON_EAR_COLOR_RED,                  UX_APP_EAR_COLOR_RED},
    {COMMON_EAR_COLOR_GOLD,                 UX_APP_EAR_COLOR_GOLD},
    {COMMON_EAR_COLOR_SILVER,               UX_APP_EAR_COLOR_SILVER},
    {COMMON_EAR_COLOR_GRADIENT,             UX_APP_EAR_COLOR_GRADIENT},
    {COMMON_EAR_COLOR_TRANSPARENT_GRAY ,    UX_APP_EAR_COLOR_TRANSPARENT_GRAY },
    {COMMON_EAR_COLOR_TRANSLUCENT_WHITE,    UX_APP_EAR_COLOR_TRANSLUCENT_WHITE},
};

const ux_app_payload_table_value_t common_tone_language_map[] = {
    {COMMON_TONE_TYPE_ENGLISH,              UX_APP_TONE_TYPE_ENGLISH},
    {COMMON_TONE_TYPE_JAPANESE,             UX_APP_TONE_TYPE_JAPANESE},
};

const ux_app_payload_map_table_t g_payload_map_table_groups[] = {
    {.map_table = common_spatial_sound_mode_map,
     .table_size = sizeof(common_spatial_sound_mode_map) / sizeof(common_spatial_sound_mode_map[0]),
     .table_name = PAYLOAD_MAP_TABLE_SPATIAL_SOUND,
     .entry_size = sizeof(ux_app_payload_table_value_t)},
     
    {.map_table = common_ear_color_map,
     .table_size = sizeof(common_ear_color_map) / sizeof(common_ear_color_map[0]),
     .table_name = PAYLOAD_MAP_TABLE_EAR_COLOR,
     .entry_size = sizeof(ux_app_payload_table_value_t)},

    {.map_table = common_operation_map,
    .table_size = sizeof(common_operation_map) / sizeof(common_operation_map[0]),
    .table_name = PAYLOAD_MAP_TABLE_OPERATION,
    .entry_size = sizeof(ux_app_payload_table_value_t)},

    {.map_table = common_tone_language_map,
    .table_size = sizeof(common_tone_language_map) / sizeof(common_tone_language_map[0]),
    .table_name = PAYLOAD_MAP_TABLE_TONE_LANGUAGE,
    .entry_size = sizeof(ux_app_payload_table_value_t)},
};

const size_t g_payload_map_table_count = sizeof(g_payload_map_table_groups) / sizeof(g_payload_map_table_groups[0]);

int ux_app_parse_payload_convert_from_payload_to_module_by_table(int src_value, int default_value, const char *table_name)
{
    if (table_name == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_payload_to_module_by_table table_name is NULL\n");
        return default_value;
    }

    for (size_t table_idx = 0; table_idx < g_payload_map_table_count; table_idx++)
    {
        const ux_app_payload_map_table_t *table = &g_payload_map_table_groups[table_idx];

        if (strcmp(table->table_name, table_name) == 0)
        {
            const ux_app_payload_table_value_t *map_entries = (const ux_app_payload_table_value_t *)table->map_table;

            for (size_t i = 0; i < table->table_size; i++)
            {
                if (map_entries[i].src_value == src_value)
                {
                    APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_payload_to_module_by_table found src=%d, dst=%d\n",
                                src_value, map_entries[i].dst_value);
                    return map_entries[i].dst_value;
                }
            }

            APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_payload_to_module_by_table not found src=%d return default=%d\n",
                        src_value, default_value);
            return default_value;
        }
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_payload_to_module_by_table not found return default=%d\n", default_value);
    return default_value;
}

int ux_app_parse_payload_convert_from_module_to_payload_by_table(int dst_value, int default_value, const char *table_name)
{
    if (table_name == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_module_to_payload_by_table table_name is NULL\n");
        return default_value;
    }

    for (size_t table_idx = 0; table_idx < g_payload_map_table_count; table_idx++)
    {
        const ux_app_payload_map_table_t *table = &g_payload_map_table_groups[table_idx];

        if (strcmp(table->table_name, table_name) == 0)
        {
            const ux_app_payload_table_value_t *map_entries =
                (const ux_app_payload_table_value_t *)table->map_table;

            for (size_t i = 0; i < table->table_size; i++)
            {
                if (map_entries[i].dst_value == dst_value)
                {
                    APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_module_to_payload_by_table found dst=%d, src=%d\n",
                                dst_value, map_entries[i].src_value);
                    return map_entries[i].src_value;
                }
            }

            APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_module_to_payload_by_table not found dst=%d return default=%d\n",
                        dst_value, default_value);
            return default_value;
        }
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_convert_from_module_to_payload_by_table not found, return default=%d\n", default_value);
    return default_value;
}

const size_t ux_app_parse_payload_key_operation_map_size = sizeof(common_operation_map) / sizeof(ux_app_payload_table_value_t);
const size_t ux_app_parse_payload_eq_mode_map_size = sizeof(common_eq_mode_map_entry) / sizeof(common_eq_mode_map_entry_t);
const size_t ux_app_parse_payload_ear_gesture_map_size = sizeof(common_ear_gesture_map_entry) / sizeof(common_ear_gesture_map_entry[0]);

WearSdkKeyOperation ux_app_parse_payload_convert_key_operation_to_wear_operation(common_key_operation_e key_operation)
{
    for (size_t i = 0; i < ux_app_parse_payload_key_operation_map_size; i++)
    {
        if (common_operation_map[i].src_value == key_operation)
        {
            return (WearSdkKeyOperation)common_operation_map[i].dst_value;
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

common_key_event_enum_e ux_app_parse_payload_convert_ear_key_event_to_common_key_event(user_key_ear_type ear, key_event gesture)
{
    for (size_t i = 0; i < ux_app_parse_payload_ear_gesture_map_size; i++)
    {
        if (common_ear_gesture_map_entry[i].ear == ear && common_ear_gesture_map_entry[i].gesture == gesture)
        {
            return common_ear_gesture_map_entry[i].common_key_event;
        }
    }
    return COMMON_KEY_EVENT_NONE;
}

bool ux_app_parse_payload_convert_common_key_event_to_ear_key_event(common_key_event_enum_e common_event,user_key_ear_type* ear,key_event* gesture)
{
    for (size_t i = 0; i < ux_app_parse_payload_ear_gesture_map_size; i++)
    {
        if (common_ear_gesture_map_entry[i].common_key_event == common_event)
        {
            *ear = common_ear_gesture_map_entry[i].ear;
            *gesture = common_ear_gesture_map_entry[i].gesture;
            return true;
        }
    }
    *ear = LEFT_KEY;
    *gesture = KEY_CLICK_EVENT;
    return false;
}

const char* ux_app_parse_payload_convert_common_eq_mode_to_string(common_eq_mode_e eq_mode)
{
    switch (eq_mode)
    {
        case COMMON_EQ_MODE_DEFAULT:     return "COMMON_EQ_MODE_DEFAULT";
        case COMMON_EQ_MODE_BASS_BOOST:  return "COMMON_EQ_MODE_BASS_BOOST";
        case COMMON_EQ_MODE_CINEMA:      return "COMMON_EQ_MODE_CINEMA";
        case COMMON_EQ_MODE_HIFI:        return "COMMON_EQ_MODE_HIFI";
        case COMMON_EQ_MODE_CLEAR_VOICE: return "COMMON_EQ_MODE_CLEAR_VOICE";
        case COMMON_EQ_MODE_DJ:          return "COMMON_EQ_MODE_DJ";
        case COMMON_EQ_MODE_POP:         return "COMMON_EQ_MODE_POP";
        case COMMON_EQ_MODE_JAZZ:        return "COMMON_EQ_MODE_JAZZ";
        case COMMON_EQ_MODE_CLASSICAL:   return "COMMON_EQ_MODE_CLASSICAL";
        case COMMON_EQ_MODE_TREBLE_BOOST:return "COMMON_EQ_MODE_TREBLE_BOOST";
        case COMMON_EQ_MODE_ORIGINAL:    return "COMMON_EQ_MODE_ORIGINAL";
        case COMMON_EQ_MODE_ROCK:        return "COMMON_EQ_MODE_ROCK";
        case COMMON_EQ_MODE_VOCAL_BOOST: return "COMMON_EQ_MODE_VOCAL_BOOST";
        case COMMON_EQ_MODE_CUSTOM:      return "COMMON_EQ_MODE_CUSTOM";
        default:                         return "UNKNOWN_COMMON_EQ_MODE";
    }
}

const char* ux_app_parse_payload_convert_audio_eq_mode_to_string(EQ_MODE_E eq_mode)
{
    switch (eq_mode)
    {
        case EQ_MODE_DIRAC:          return "EQ_MODE_DIRAC";
        case EQ_MODE_ROCK:           return "EQ_MODE_ROCK";
        case EQ_MODE_ELECTRONIC:     return "EQ_MODE_ELECTRONIC";
        case EQ_MODE_POP:            return "EQ_MODE_POP";
        case EQ_MODE_ENHANCE_VOCALS: return "EQ_MODE_ENHANCE_VOCALS";
        case EQ_MODE_CLASSICAL:      return "EQ_MODE_CLASSICAL";
        case EQ_MODE_CUSTOM:         return "EQ_MODE_CUSTOM";
        case EQ_MODE_BYPASS:         return "EQ_MODE_BYPASS";
        default:                     return "UNKNOWN_EQ_MODE";
    }
}

bool ux_app_parse_payload_get_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_left_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_left_battery_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_left_battery_level no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_right_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_right_battery_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_right_battery_level no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_box_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_box_battery_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_box_battery_level no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 10)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode payload < 10\n");
        return false;
    }

    uint8_t eq_num = payload[0];  // 总频点数
    uint8_t rev_num = payload[1]; // 此次发送是第几个频点
    uint16_t master_gain_value = (payload[2] << 8 | payload[3]);
    uint16_t freq_value = (payload[4] << 8 | payload[5]);
    uint16_t gain_value = (payload[6] << 8 | payload[7]);
    uint16_t q_value = (payload[8] << 8 | payload[9]);

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;

    if (eq_num < rev_num)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode payload[1] invalid\n");
        return false;
    }

    eq_mode->rev_num = rev_num;
    eq_mode->eq_config.num = eq_num;
    eq_mode->eq_config.gain = (float)((int16_t)master_gain_value) / 60.0f;
    eq_mode->eq_config.param[0].fc = (float)freq_value / 3.0f;
    eq_mode->eq_config.param[0].gain = (float)((int16_t)gain_value) / 60.0f;
    eq_mode->eq_config.param[0].Q = (float)q_value / 4096.0f;

    if (rev_num == 1)
    {
        eq_mode->eq_config.param[0].type = 4; // 503-11项目规定除了第一条频点滤波器类型是IIR_TYPE_HIGH_PASS，其余都是IIR_TYPE_PEAK,
    }
    else
    {
        eq_mode->eq_config.param[0].type = 1;
    }

    return true;
}

bool ux_app_parse_payload_get_dynamic_eq_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_dynamic_eq_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_dynamic_eq_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_dynamic_eq_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_eq_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_eq_switch payload < 1\n");
        return false;
    }

    bool is_open = payload[0];
    ux_app_dynamic_eq_switch_t *dynamic_eq_switch = (ux_app_dynamic_eq_switch_t *)params;

    if (is_open)
    {
        dynamic_eq_switch->is_open = true;
    }
    else
    {
        dynamic_eq_switch->is_open = false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_eq_switch is_open:%d\n", dynamic_eq_switch->is_open);
    return true;
}

bool ux_app_parse_payload_get_ldac_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_ldac_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_ldac_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_ldac_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch payload < 1\n");
        return false;
    }

    bool is_open = payload[0];
    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)params;

    if (is_open)
    {
        ldac_switch->is_ldac = true;
    }
    else
    {
        ldac_switch->is_ldac = false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch is_ldac:%d\n", ldac_switch->is_ldac);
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
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_spatial_sound invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_spatial_sound no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_spatial_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_spatial_sound invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_spatial_sound payload_len < 1 \n");
        return false;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    uint8_t protocol_mode = payload[0];
    uint8_t converted_mode = ux_app_parse_payload_convert_from_payload_to_module_by_table(protocol_mode, UX_APP_SPATIAL_SOUND_NORMAL, PAYLOAD_MAP_TABLE_SPATIAL_SOUND);
    spatial_sound->spatial_sound_mode = converted_mode;

    APP_LOG_DBG(0, "ux_app_parse_payload_set_spatial_sound protocol_mode:%d converted_mode:%d\n", protocol_mode, converted_mode);
    return true;
}

bool ux_app_parse_payload_set_dolby_support(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dolby_support invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dolby_support payload_len < 1 \n");
        return false;
    }

    ux_app_dolby_support_t *dolby_support = (ux_app_dolby_support_t *)params;
    dolby_support->is_dolby_support = (payload[0] == 0x01) ? true : false;

    APP_LOG_DBG(0, "ux_app_parse_payload_set_dolby_support is_dolby_support:%d\n", dolby_support->is_dolby_support);
    return true;
}

bool ux_app_parse_payload_switch_spatial_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_switch_spatial_sound invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_switch_spatial_sound payload_len < 1 \n");
        return false;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    spatial_sound->is_enable = (payload[0] == 0x01) ? true : false;

    APP_LOG_DBG(0, "ux_app_parse_payload_switch_spatial_sound is_enable:%d\n", spatial_sound->is_enable);
    return true;
}

bool ux_app_parse_payload_get_dynamic_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_dynamic_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_hearing_protection(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_hearing_protection(uint8_t *payload, uint16_t payload_len, cmd_params *params)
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

bool ux_app_parse_payload_get_wind_noise_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_wind_noise_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_button invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_button no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_button invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_button payload_len < 1 \n");
        return false;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(custom_key, 0, sizeof(ux_app_custom_key_t));

    user_key_ear_type ear;
    key_event gesture;
    uint8_t operation = ux_app_parse_payload_convert_from_payload_to_module_by_table(payload[1], UX_APP_OPERATION_NONE, PAYLOAD_MAP_TABLE_OPERATION);
    //填充按键操作设置
    ux_app_parse_payload_convert_common_key_event_to_ear_key_event((common_key_event_enum_e)payload[0], &ear, &gesture);
    custom_key->ear_configs[ear].gesture_configs[0].gesture = gesture;
    custom_key->ear_configs[ear].gesture_configs[0].operation = operation;
    custom_key->ear_configs[ear].gesture_count++;
    custom_key->is_reset = false;//决定module层方法钟是否使用双向转化表

    APP_LOG_DBG(0, "ux_app_parse_payload_set_button ear:%d gesture:%d operation:%d\n",ear, gesture, operation);
    return true;
}

bool ux_app_parse_payload_set_reset_buttons(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_reset_buttons invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_reset_buttons no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_factory_reset_support(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_factory_reset(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_factory_reset invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_factory_reset no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_get_low_latency_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_low_latency_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_low_latency_switch no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_low_latency_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_low_latency_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_low_latency_switch payload_len < 1 \n");
        return false;
    }

    ux_app_low_latency_switch_t *low_latency = (ux_app_low_latency_switch_t *)params;
    low_latency->is_low_latency = (payload[0] == 0x01) ? true : false;

    APP_LOG_DBG(0, "ux_app_parse_payload_set_low_latency_switch is_low_latency:%d\n", low_latency->is_low_latency);
    return true;
}

bool ux_app_parse_payload_set_find_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_find_left_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_find_left_earbuds invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_find_left_earbuds no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_find_left_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_left_earbuds invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_left_earbuds payload_len < 1 \n");
        return false;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)params;
    find_earbuds->ear_side = UX_APP_EAR_SIDE_LEFT;

    if (payload[0] == 0x00)
    {
        find_earbuds->is_start = false;
    }
    else if (payload[0] == 0x01)
    {
        find_earbuds->is_start = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_left_earbuds invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_find_left_earbuds is_start:%d ear_side:%d\n", find_earbuds->is_start, find_earbuds->ear_side);
    return true;
}

bool ux_app_parse_payload_get_find_right_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_find_right_earbuds invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_find_right_earbuds no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_find_right_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_right_earbuds invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_right_earbuds payload_len < 1 \n");
        return false;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)params;
    find_earbuds->ear_side = UX_APP_EAR_SIDE_RIGHT;

    if (payload[0] == 0x00)
    {
        find_earbuds->is_start = false;
    }
    else if (payload[0] == 0x01)
    {
        find_earbuds->is_start = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_right_earbuds invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_find_right_earbuds is_start:%d ear_side:%d\n", find_earbuds->is_start, find_earbuds->ear_side);
    return true;
}

bool ux_app_parse_payload_get_multipoint_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_multipoint_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_multipoint_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_multipoint_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_multipoint_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_multipoint_switch payload_len < 1 \n");
        return false;
    }

    ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)params;

    if (payload[0] == 0x00)
    {
        multipoint_switch->is_multipoint = false;
    }
    else
    {
        multipoint_switch->is_multipoint = true;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_multipoint_switch is_multipoint:%d\n", multipoint_switch->is_multipoint);
    return true;
}

bool ux_app_parse_payload_get_device_connected_count(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_pairing_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_device_connect_state(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state invalid parameters \n");
        return false;
    }

    if (payload_len < 7)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state payload_len < 7 \n");
        return false;
    }

    ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)params;

    memcpy(device_connect_state->mac_addr, payload, 6);
    device_connect_state->operation_type = (payload[6] == 0x00) ? UX_APP_DEVICE_DISCONNECT : UX_APP_DEVICE_CONNECT;

    APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state operation_type:%d\n", device_connect_state->operation_type);
    return true;
}

bool ux_app_parse_payload_get_paired_list(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_paired_list invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_paired_list no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_restart(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_restart invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_restart no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_wear_check_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_wear_check_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_wear_check_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_wear_check_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_wear_check_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_wear_check_switch payload_len < 1 \n");
        return false;
    }

    ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)params;

    if (payload[0] == 0x00)
    {
        wear_check_switch->is_open = false;
    }
    else if (payload[0] == 0x01)
    {
        wear_check_switch->is_open = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_wear_check_switch invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_wear_check_switch is_open:%d\n", wear_check_switch->is_open);
    return true;
}

bool ux_app_parse_payload_get_pumpwater_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_pumpwater_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_pumpwater_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_pumpwater_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{  
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_pumpwater_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_pumpwater_switch payload_len < 1 \n");
        return false;
    }

    ux_app_pumpWater_switch_t *pumpWater_switch = (ux_app_pumpWater_switch_t *)params;

    if (payload[0] == 0x00)
    {
        pumpWater_switch->is_open = false;
    }
    else if (payload[0] == 0x01)
    {
        pumpWater_switch->is_open = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_pumpwater_switch invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_pumpwater_switch is_open:%d\n", pumpWater_switch->is_open);
    return true;
}

bool ux_app_parse_payload_get_tone_language(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_tone_language invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_tone_language no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_tone_language(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_language invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_language payload < 1\n");
        return false;
    }

    ux_app_tone_language_t *tone_language = (ux_app_tone_language_t *)params;
    tone_language->type = ux_app_parse_payload_convert_from_payload_to_module_by_table(payload[0], UX_APP_TONE_TYPE_ENGLISH, PAYLOAD_MAP_TABLE_TONE_LANGUAGE);

    APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_language payload[0]:%d\n", payload[0]);
    return true;
}

bool ux_app_parse_payload_get_tone_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_tone_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_tone_level no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_tone_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_level payload < 1\n");
        return false;
    }

    ux_app_tone_level_t *tone_level = (ux_app_tone_level_t *)params;
    tone_level->level = SET_MAX_MIN(100,0,payload[0]);

    APP_LOG_DBG(0, "ux_app_parse_payload_set_tone_level payload[0]:%d\n", payload[0]);
    return true;
}

bool ux_app_parse_payload_get_disable_touch_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_disable_touch_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_disable_touch_switch no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_disable_touch_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_disable_touch_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_disable_touch_switch payload_len < 1 \n");
        return false;
    }

    ux_app_disable_touch_switch_t *disable_touch_switch = (ux_app_disable_touch_switch_t *)params;

    if (payload[0] == 0x00)
    {
        disable_touch_switch->is_disable_touch = false;
    }
    else if (payload[0] == 0x01)
    {
        disable_touch_switch->is_disable_touch = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_disable_touch_switch invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_disable_touch_switch is_disable_touch:%d\n", disable_touch_switch->is_disable_touch);
    return true;
}

bool ux_app_parse_payload_get_sleep_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_set_sleep_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_send_firmware_size_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_firmware_transfer_progress(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_firmware_transfer_finish(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_mac(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

bool ux_app_parse_payload_get_device_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_version invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_version no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_bt_state(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_bt_state invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_bt_state no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_device_color_id(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_color_id invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_color_id no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_all_features(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    return true;
}

ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_parse_payload_get_battery_level, GET_BATTERY_LEVEL_EVENT},             // 获取设备电量
    {ux_app_parse_payload_get_left_battery_level, GET_LEFT_BATTERY_LEVEL_EVENT},   // 获取左耳电量
    {ux_app_parse_payload_get_right_battery_level, GET_RIGHT_BATTERY_LEVEL_EVENT}, // 获取右耳电量
    {ux_app_parse_payload_get_box_battery_level, GET_BOX_BATTERY_LEVEL_EVENT},     // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_parse_payload_get_eq_mode, GET_EQ_MODE_EVENT},                          // 获取当前EQ模式
    {ux_app_parse_payload_set_eq_mode, SET_EQ_MODE_EVENT},                          // 设置EQ模式
    {ux_app_parse_payload_get_dynamic_eq_switch, GET_DYNAMIC_EQ_SWITCH_EVENT},      // 获取动态EQ开关状态
    {ux_app_parse_payload_set_dynamic_eq_switch, SET_DYNAMIC_EQ_SWITCH_EVENT},      // 设置动态EQ开关状态
#ifdef A2DP_LDAC_ON
    // 音频编码
    {ux_app_parse_payload_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_parse_payload_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态
#endif
    // 音效增强
    {ux_app_parse_payload_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_parse_payload_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
    {ux_app_parse_payload_get_spatial_sound, GET_SPATIAL_SOUND_EVENT},         // 获取空间音效
    {ux_app_parse_payload_set_spatial_sound, SET_SPATIAL_SOUND_EVENT},         // 设置空间音效
    {ux_app_parse_payload_set_dolby_support, SET_DOLBY_SUPPORT_EVENT},         // 手机是否支持 Dolby音效
    {ux_app_parse_payload_switch_spatial_sound, SWITCH_SPATIAL_SOUND_EVENT},   // 切换空间音效模式

    {ux_app_parse_payload_get_dynamic_sound, GET_DYNAMIC_SOUND_EVENT}, // 获取动态音效状态
    {ux_app_parse_payload_set_dynamic_sound, SET_DYNAMIC_SOUND_EVENT}, // 设置动态音效状态

    // 听力保护
    {ux_app_parse_payload_get_hearing_protection, GET_HEARING_PROTECTION_EVENT}, // 获取听力保护开关
    {ux_app_parse_payload_set_hearing_protection, SET_HEARING_PROTECTION_EVENT}, // 设置听力保护开关

    //------------------- 降噪功能 -------------------
    {ux_app_parse_payload_get_anc_mode, GET_ANC_MODE_EVENT},                   // 获取ANC模式
    {ux_app_parse_payload_set_anc_mode, SET_ANC_MODE_EVENT},                   // 设置ANC模式
    {ux_app_parse_payload_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_parse_payload_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    {ux_app_parse_payload_get_button, GET_BUTTON_EVENT},                               // 获取按键事件
    {ux_app_parse_payload_set_button, SET_BUTTON_EVENT},                               // 设置按键事件
    {ux_app_parse_payload_set_reset_buttons, SET_RESET_BUTTONS_EVENT},                 // 重置按键事件
    {ux_app_parse_payload_get_disable_touch_switch, GET_DISABLE_TOUCH_SWITCH_EVENT},   // 获取[禁用全部触摸功能]开关状态
    {ux_app_parse_payload_set_disable_touch_switch, SET_DISABLE_TOUCH_SWITCH_EVENT},   // 设置[禁用全部触摸功能]开关状态
    {ux_app_parse_payload_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_parse_payload_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置
    {ux_app_parse_payload_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},       // 获取低延时开关状态
    {ux_app_parse_payload_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},       // 设置低延时开关状态
    {ux_app_parse_payload_set_find_earbuds, SET_FIND_EARBUDS_EVENT},                   // 设置查找耳机

    {ux_app_parse_payload_get_find_left_earbuds, GET_FIND_LEFT_EARBUDS_EVENT},         // 获取左耳机响铃状态
    {ux_app_parse_payload_set_find_left_earbuds, SET_FIND_LEFT_EARBUDS_EVENT},         // 设置左耳机响铃开关
    {ux_app_parse_payload_get_find_right_earbuds, GET_FIND_RIGHT_EARBUDS_EVENT},       // 获取右耳机响铃状态
    {ux_app_parse_payload_set_find_right_earbuds, SET_FIND_RIGHT_EARBUDS_EVENT},       // 设置右耳机响铃开关

    {ux_app_parse_payload_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},           // 获取双连接开关状态
    {ux_app_parse_payload_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},           // 设置双连接开关状态
    {ux_app_parse_payload_get_device_connected_count, GET_DEVICE_CONNECTED_COUNT_EVENT}, // 查询耳机已连接设备数量
    {ux_app_parse_payload_set_pairing_mode, SET_PAIRING_MODE_EVENT},                     // 设置耳机配对模式
    {ux_app_parse_payload_set_device_connect_state, SET_DEVICE_CONNECT_STATE_EVENT},     // 设置指定设备的连接状态
    {ux_app_parse_payload_get_paired_list, GET_PAIRED_LIST_EVENT},                       // 获取耳机连接列表

    {ux_app_parse_payload_set_restart, SET_RESTART_EVENT},                               // 设置重启
    {ux_app_parse_payload_get_wear_check_switch, GET_WEAR_CHECK_SWITCH_EVENT},           // 获取入耳检测开关状态 
    {ux_app_parse_payload_set_wear_check_switch, SET_WEAR_CHECK_SWITCH_EVENT},           // 设置入耳检测开关 
    {ux_app_parse_payload_get_pumpwater_switch, GET_PUMPWATER_SWITCH_EVENT},             // 获取排水提示音开关状态 
    {ux_app_parse_payload_set_pumpwater_switch, SET_PUMPWATER_SWITCH_EVENT},             // 设置排水提示音开关状态 
    {ux_app_parse_payload_get_tone_language, GET_TONE_LANGUAGE_EVENT},                   // 获取提示音语言 
    {ux_app_parse_payload_set_tone_language, SET_TONE_LANGUAGE_EVENT},                   // 设置提示音语言 
    {ux_app_parse_payload_get_tone_level, GET_TONE_LEVEL_EVENT},                         // 获取提示音音量大小 
    {ux_app_parse_payload_set_tone_level, SET_TONE_LEVEL_EVENT},                         // 设置提示音音量大小 


    //------------------- 助眠功能 -------------------
    {ux_app_parse_payload_get_sleep_mode, GET_SLEEP_MODE_EVENT}, // 获取助眠模式
    {ux_app_parse_payload_set_sleep_mode, SET_SLEEP_MODE_EVENT}, // 设置助眠模式

    //------------------- OTA升级 -------------------
    {ux_app_parse_payload_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_parse_payload_firmware_transfer_progress, FIRMWARE_TRANSFER_PROGRESS_EVENT}, // 固件数据传输
    {ux_app_parse_payload_firmware_transfer_finish, FIRMWARE_TRANSFER_FINISH_EVENT},     // 固件传输完成

    //------------------- 基础设备信息 -------------------
    {ux_app_parse_payload_get_device_mac, GET_DEVICE_MAC_EVENT},           // 获取耳机地址
    {ux_app_parse_payload_get_device_version, GET_DEVICE_VERSION_EVENT},   // 获取设备版本号
    {ux_app_parse_payload_get_bt_state, GET_BT_STATE_EVENT},               // 获取经典蓝牙状态
    {ux_app_parse_payload_get_all_features, GET_ALL_FEATURES_EVENT},       // 查询耳机支持的所有功能
    {ux_app_parse_payload_get_device_color_id, GET_DEVICE_COLOR_ID_EVENT}, // 获取耳机颜色
};

const size_t ux_app_parse_payload_func_handle_size = sizeof(ux_app_parse_payload_func_handle) / sizeof(ux_app_parse_payload_func_handle_t);