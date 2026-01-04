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

common_operation_map_entry_t common_operation_map_entry[] = {
    { WEARSDK_NONE,                             KEY_OPERATION_NONE},
    { WEARSDK_PLAY_PAUSE,                       KEY_OPERATION_PLAY_PAUSE},
    { WEARSDK_BACK_SONG,                        KEY_OPERATION_PREVIOUS_TRACK},
    { WEARSDK_FORWARD_SONG,                     KEY_OPERATION_NEXT_TRACK},
    { WEARSDK_SIRI,                             KEY_OPERATION_VOICE_ASSISTANT},
    { WEARSDK_GAME_MODE,                        KEY_OPERATION_LOW_LATENCY},
    { WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION,  KEY_OPERATION_AMBIENT_SOUND},
    { WEARSDK_SYRROND_SWITCH,                   KEY_OPERATION_SURROUND_SOUND},
    { WEARSDK_VOLUME_UP,                        KEY_OPERATION_VOLUME_UP},
    { WEARSDK_VOLUME_DOWN,                      KEY_OPERATION_VOLUME_DOWN},
    { WEARSDK_BASS_ENHANCEMENT,                 KEY_OPERATION_BASS_BOOST},
    { WEARSDK_DYNAMIC_SOUND,                    KEY_OPERATION_DYNAMIC_SOUND},
    { WEARSDK_WAKE_UP_AI,                       KEY_OPERATION_WAKE_UP_AI}
};

//协议转自定义
common_eq_mode_map_entry_t common_eq_mode_map_entry[] = {
    { EQ_MODE_DIRAC,                            COMMON_EQ_MODE_CINEMA},             //空间音频
    { EQ_MODE_ROCK,                             COMMON_EQ_MODE_ROCK},               //摇滚
    { EQ_MODE_ELECTRONIC,                       COMMON_EQ_MODE_DJ},                 //电音
    { EQ_MODE_POP,                              COMMON_EQ_MODE_POP},                //流行
    { EQ_MODE_ENHANCE_VOCALS,                   COMMON_EQ_MODE_CLEAR_VOICE},        //清晰人声
    { EQ_MODE_CLASSICAL,                        COMMON_EQ_MODE_CLASSICAL},          //古典
    { EQ_MODE_CUSTOM,                           COMMON_EQ_MODE_CUSTOM},             //自定义
    { EQ_MODE_BYPASS,                           COMMON_EQ_MODE_DEFAULT},            //默认 倍思经典 Bose
    { EQ_MODE_TREBLE_BOOST,                     COMMON_EQ_MODE_TREBLE_BOOST},       //高音增强
    { EQ_MODE_HIFI,                             COMMON_EQ_MODE_HIFI},               //hifi现场
    { EQ_MODE_ORIGINAL,                         COMMON_EQ_MODE_ORIGINAL},           //原声
    { EQ_MODE_JAZZ,                             COMMON_EQ_MODE_JAZZ},               //爵士
    { EQ_MODE_BASS_BOOST,                       COMMON_EQ_MODE_BASS_BOOST},         //澎湃低音
    { EQ_MODE_SOUND_BY_BOSE,                    COMMON_EQ_MODE_SOUND_BY_BOSE},      //Sound by Bose
    { EQ_MODE_DOLBY_MUSIC,                      COMMON_EQ_MODE_ROCK},               //同EQ_MODE_ROCK
    { EQ_MODE_DOLBY_MOVIE,                      COMMON_EQ_MODE_DJ},                 //同EQ_MODE_ELECTRONIC
    { EQ_MODE_BASEUS_CLASSICAL,                 COMMON_EQ_MODE_DEFAULT},            //倍思经典
    { EQ_MODE_BASEUS_LOW_POWER,                 COMMON_EQ_MODE_DEFAULT},            //倍思经典
    { EQ_MODE_VOCAL_BOOST,                      COMMON_EQ_MODE_VOCAL_BOOST},        //人声增强
    { EQ_MODE_INVAIL,                           COMMON_EQ_MODE_INVAILD}             //未选中
};

ux_app_payload_table_value_t common_ear_color_map[] = {
    {COMMON_EAR_COLOR_INVALID           ,    UX_APP_EAR_COLOR_INVALID            },
    {COMMON_EAR_COLOR_BLACK             ,    UX_APP_EAR_COLOR_BLACK              },
    {COMMON_EAR_COLOR_WHITE             ,    UX_APP_EAR_COLOR_WHITE              },
    {COMMON_EAR_COLOR_GRAY              ,    UX_APP_EAR_COLOR_GRAY               },
    {COMMON_EAR_COLOR_BLUE              ,    UX_APP_EAR_COLOR_BLUE               },
    {COMMON_EAR_COLOR_PINK              ,    UX_APP_EAR_COLOR_PINK               },
    {COMMON_EAR_COLOR_GREEN             ,    UX_APP_EAR_COLOR_GREEN              },
    {COMMON_EAR_COLOR_PURPLE            ,    UX_APP_EAR_COLOR_PURPLE             },
    {COMMON_EAR_COLOR_RED               ,    UX_APP_EAR_COLOR_RED                },
    {COMMON_EAR_COLOR_GOLD              ,    UX_APP_EAR_COLOR_GOLD               },
    {COMMON_EAR_COLOR_SILVER            ,    UX_APP_EAR_COLOR_SILVER             },
    {COMMON_EAR_COLOR_GRADIENT          ,    UX_APP_EAR_COLOR_GRADIENT           }
};

const ux_app_payload_map_table_t g_payload_map_table_groups[] = {
    {.map_table = common_ear_color_map,
     .table_size = sizeof(common_ear_color_map) / sizeof(common_ear_color_map[0]),
     .table_name = PAYLOAD_MAP_TABLE_EAR_COLOR,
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
        case COMMON_EQ_MODE_SOUND_BY_BOSE:return "COMMON_EQ_MODE_SOUND_BY_BOSE";
        case COMMON_EQ_MODE_CUSTOM:      return "COMMON_EQ_MODE_CUSTOM";
        case COMMON_EQ_MODE_VOCAL_BOOST: return "COMMON_EQ_MODE_VOCAL_BOOST";
        case COMMON_EQ_MODE_INVAILD:     return "COMMON_EQ_MODE_INVAILD";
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
        case EQ_MODE_TREBLE_BOOST:   return "EQ_MODE_TREBLE_BOOST";
        case EQ_MODE_HIFI:           return "EQ_MODE_HIFI";
        case EQ_MODE_ORIGINAL:       return "EQ_MODE_ORIGINAL";
        case EQ_MODE_JAZZ:           return "EQ_MODE_JAZZ";
        case EQ_MODE_BASS_BOOST:     return "EQ_MODE_BASS_BOOST";
        case EQ_MODE_SOUND_BY_BOSE:  return "EQ_MODE_SOUND_BY_BOSE";
        case EQ_MODE_BASEUS_LDAC:    return "EQ_MODE_BASEUS_LDAC";
        case EQ_MODE_VOCAL_BOOST:    return "COMMON_EQ_MODE_VOCAL_BOOST";
        case EQ_MODE_INVAIL:         return "EQ_MODE_INVAIL";
        default:                     return "UNKNOWN_EQ_MODE";
    }
}

bool ux_app_parse_payload_get_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_battery_level invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_battery_level no need to parse payload \n");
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
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_eq_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_eq_mode no need to parse payload \n");
    }
    
    return true;
}

bool ux_app_parse_payload_set_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode payload_len < 1 \n");
        return false;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;
    eq_mode->eq_mode = (EQ_MODE_E)ux_app_parse_payload_convert_common_eq_mode_to_audio_eq_mode((common_eq_mode_e)payload[0]);

    // 如果是自定义EQ 则需要对EQ参数进行解析
    if (eq_mode->eq_mode == EQ_MODE_CUSTOM)
    {
        uint8_t band_num = (payload_len - 1) / 8; // 8个字节表示一个频段 payload[0]表示EQ模式 减掉

        if (band_num > MAX_EQ_BANDS)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode band_num > MAX_EQ_BANDS \n");
            return false;
        }

        eq_mode->eq_config.num = band_num;
        eq_mode->eq_config.gain = 0.0f; // 如果没有设置master_gain(total_gain)可以默认为0
        APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode custom_eq band_num:%d \n", band_num);

        // 开始逐段解析
        uint16_t index = 1; // 从 payload[1] 开始

        for (uint8_t i = 0; i < band_num; i++)
        {
            // freq(2B)
            int16_t freq_raw = (int16_t)((payload[index + 0]) | (payload[index + 1] << 8));
            // gain(2B)
            int16_t gain_raw = (int16_t)((payload[index + 2]) | (payload[index + 3] << 8));
            // Q(2B)
            int16_t q_raw = (int16_t)((payload[index + 4]) | (payload[index + 5] << 8));
            // filter(2B)
            int16_t filter_raw = (int16_t)((payload[index + 6]) | (payload[index + 7] << 8));
            APP_LOG_DBG(0, "befroe band[%d] freq_raw:%d gain_raw:%d q_raw:%d filter_raw:%d \n", i, freq_raw, gain_raw, q_raw, filter_raw);

            // 移动 index 到下一组 8 字节
            index += 8;

            float freq_val = (float)freq_raw;
            float gain_val = (float)(gain_raw - 120) / 10.0f; // 原始gain*10+120 = gain_raw 所以需要还原
            float q_val = (float)q_raw / 10.0f;               // 原始q值*10 = q_raw 所以需要还原
            uint8_t filter_val = (uint8_t)filter_raw;
            APP_LOG_DBG(0, "after band[%d] freq:%d gain:%d q:%d filter:%d \n", i, (uint32_t)freq_val, (int32_t)gain_val * 10, (int32_t)q_val * 10, (uint8_t)filter_val);

            // 写入 eq_mode
            eq_mode->eq_config.param[i].fc = freq_val;
            eq_mode->eq_config.param[i].gain = gain_val;
            eq_mode->eq_config.param[i].Q = q_val;
            eq_mode->eq_config.param[i].type = filter_val;
        }
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode common_eq_mode:%s \n", ux_app_parse_payload_convert_common_eq_mode_to_string((common_eq_mode_e)payload[0]));
    APP_LOG_DBG(0, "ux_app_parse_payload_set_eq_mode audio_eq_mode:%s \n", ux_app_parse_payload_convert_audio_eq_mode_to_string((EQ_MODE_E)eq_mode->eq_mode));

    return true;
}

bool ux_app_parse_payload_get_ldac_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
#ifdef A2DP_LDAC_ON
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
#else
    APP_LOG_DBG(0, "ux_app_parse_payload_get_ldac_switch ldac is not supported \n");
    return false;
#endif
}

bool ux_app_parse_payload_set_ldac_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
#ifdef A2DP_LDAC_ON
    APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch payload_len < 1 \n");
        return false;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)params;
    ldac_switch->is_ldac = payload[0];
    return true;
#else
    APP_LOG_DBG(0, "ux_app_parse_payload_set_ldac_switch ldac is not supported \n");
    return false;
#endif
}

bool ux_app_parse_payload_get_bass_boost_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_bass_boost_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_bass_boost_switch no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_bass_boost_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_bass_boost_switch \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_bass_boost_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_bass_boost_switch payload_len < 1 \n");
        return false;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)params;
    bass_boost_switch->is_bass_boost = payload[0];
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

    if (payload[0] == 0x00) // 正常模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_NORMAL;
    }
    else if (payload[0] == 0x01) // 音乐模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_MUSIC;
    }
    else if (payload[0] == 0x02) // 影院模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_CINEMA;
    }
    else if (payload[0] == 0x03) // 游戏模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_GAME;
    }
    else if (payload[0] == 0x04) // 固定模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_FIXED;
    }
    else if (payload[0] == 0x05) // 头部追踪模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_HEAD_TRACKING;
    }
    else if (payload[0] == 0x06) // 杜比音效模式
    {
        spatial_sound->spatial_sound_mode = COMMON_SPATIAL_SOUND_DOLBY;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_spatial_sound invalid payload[0] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_spatial_sound \n");
    APP_LOG_DUMP((uint8_t *)spatial_sound, sizeof(ux_app_spatial_sound_switch_t));
    return true;
}

bool ux_app_parse_payload_get_dynamic_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_dynamic_sound invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_dynamic_sound no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_set_dynamic_sound(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_sound invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_sound payload_len < 1 \n");
        return false;
    }

    ux_app_dynamic_sound_switch_t *dynamic_sound = (ux_app_dynamic_sound_switch_t *)params;

    if (payload[0] == 0x00)
    {
        dynamic_sound->dynamic_sound_mode = COMMON_DYNAMIC_SOUND_NORMAL;
    }
    else if (payload[0] == 0x01)
    {
        dynamic_sound->dynamic_sound_mode = COMMON_DYNAMIC_SOUND_BASS_BOOST;
    }
    else if (payload[0] == 0x02)
    {
        dynamic_sound->dynamic_sound_mode = COMMON_DYNAMIC_SOUND_DYNAMICEQ;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_sound invalid payload[0] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_dynamic_sound \n");
    APP_LOG_DUMP((uint8_t *)dynamic_sound, sizeof(ux_app_dynamic_sound_switch_t));
    return true;
}

bool ux_app_parse_payload_set_dolby_support(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_dolby_support \n");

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
    dolby_support->is_dolby_support = payload[0];
    APP_LOG_DBG(0, "ux_app_parse_payload_set_dolby_support is_dolby_support:%d \n", dolby_support->is_dolby_support);
    return true;
}

bool ux_app_parse_payload_get_hearing_protection(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_hearing_protection invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_hearing_protection no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_hearing_protection(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_hearing_protection \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_hearing_protection invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_hearing_protection payload_len < 1 \n");
        return false;
    }

    ux_app_hearing_protection_switch_t *hearing_protection = (ux_app_hearing_protection_switch_t *)params;
    hearing_protection->is_hearing_protection = payload[0];
    hearing_protection->level_state = payload[1];
    APP_LOG_DUMP((uint8_t *)hearing_protection, sizeof(ux_app_hearing_protection_switch_t));

    return true;
}

bool ux_app_parse_payload_get_adaptive_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_adaptive_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_adaptive_switch no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_adaptive_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_adaptive_switch \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_adaptive_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_adaptive_switch payload_len < 1 \n");
        return false;
    }

    ux_app_adaptive_switch_t *adaptive_switch = (ux_app_adaptive_switch_t *)params;
    adaptive_switch->is_open = payload[0];
    APP_LOG_DUMP((uint8_t *)adaptive_switch, sizeof(ux_app_adaptive_switch_t));

    return true;
}

bool ux_app_parse_payload_get_call_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_call_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_call_switch no need to parse payload \n");
    }
    return true;
}


bool ux_app_parse_payload_set_call_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_call_switch \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_call_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_call_switch payload_len < 1 \n");
        return false;
    }

    ux_app_call_switch_t *call_switch = (ux_app_call_switch_t *)params;
    call_switch->is_open = payload[0];
    APP_LOG_DUMP((uint8_t *)call_switch, sizeof(ux_app_call_switch_t));

    return true;
}

bool ux_app_parse_payload_get_anc_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_anc_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_anc_mode no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_anc_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode payload_len < 1 \n");
        return false;
    }

    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)params;

    if (payload[0] == 0x00) // 0x00l转换为关闭模式
    {
        anc_mode->noise_mode = UX_APP_NOISE_OFF;
    }
    else if (payload[0] == 0x01) // 0x01为降噪模式根据level再转换
    {
#if 0
        if (payload[1] == 104)
        {
            anc_mode->noise_mode = UX_APP_NOISE_ADAPT;
            anc_mode->noise_level = 0;
        }
        else if (payload[1] == 105)
        {
            anc_mode->noise_mode = UX_APP_NOISE_WEAK;
            anc_mode->noise_level = UX_APP_NOISE_WEAK;
        }
        else if (payload[1] == 106)
        {
            anc_mode->noise_mode = UX_APP_NOISE_STRONG;
            anc_mode->noise_level = UX_APP_NOISE_STRONG;
        }
        else if (payload[1] == 107)
        {
            anc_mode->noise_mode = UX_APP_NOISE_NORMAL;
            anc_mode->noise_level = UX_APP_NOISE_NORMAL;
        }
        else if (payload[1] == 101)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode commute no handler \n");
            return false;
        }
        else if (payload[1] == 102)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode indoor no handler \n");
            return false;
        }
        else if (payload[1] == 103)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode outdoor no handler \n");
            return false;
        }
        else if (payload[1] == 0xff)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode 0xff no handler \n");
            return false;
        }
        else if (payload[1] >= 1 && payload[1] <= 10)
        {
            APP_LOG_DBG(0, "ux_app_parse_payload_set_anc_mode custom no handler \n");
            return false;
        }
#else
        //Todo: 当前anc未调好，且没有对应的通勤、室内、户外、自定义等模式，暂时先不处理，统一为强降噪
        anc_mode->noise_mode = UX_APP_NOISE_STRONG;
        anc_mode->noise_level = UX_APP_NOISE_STRONG;
#endif
    }
    else if (payload[0] == 0x02) // 0x02转换为通透模式
    {
        anc_mode->noise_mode = UX_APP_NOISE_THROUGH;
    }

    return true;
}

bool ux_app_parse_payload_get_wind_noise_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_wind_noise_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_wind_noise_switch no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_wind_noise_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_wind_noise_switch \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_wind_noise_switch invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_wind_noise_switch payload_len < 1 \n");
        return false;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)params;
    wind_noise->is_wind_noise = payload[0];
    return true;
}

bool ux_app_parse_payload_get_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_button \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_button invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_button payload_len < 1 \n");
        return false;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;

    if (payload[0] == 0x00)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_DOUBLECLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_DOUBLECLICK_EVENT;
    }
    else if (payload[0] == 0x01)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_TRIPLECLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_TRIPLECLICK_EVENT;
    }
    else if (payload[0] == 0x02)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_LONGPRESS_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_LONGPRESS_EVENT;
    }
    else if (payload[0] == 0x03)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_CLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_CLICK_EVENT;
    }

    return true;
}

bool ux_app_parse_payload_set_button(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_button \n");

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

    if (payload[0] == COMMON_KEY_GESTURE_DOUBLE_CLICK)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_DOUBLECLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_DOUBLECLICK_EVENT;
    }
    else if (payload[0] == COMMON_KEY_GESTURE_TRIPLE_CLICK)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_TRIPLECLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_TRIPLECLICK_EVENT;
    }
    else if (payload[0] == COMMON_KEY_GESTURE_LONG_PRESS)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_LONGPRESS_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_LONGPRESS_EVENT;
    }
    else if (payload[0] == COMMON_KEY_GESTURE_SINGLE_CLICK)
    {
        custom_key->ear_configs[LEFT_KEY].gesture = KEY_CLICK_EVENT;
        custom_key->ear_configs[RIGHT_KEY].gesture = KEY_CLICK_EVENT;
    }

    // 对FF值的处理
    if (payload[1] == 0xFF)
    {
        custom_key->ear_configs[LEFT_KEY].operation = 0xFF; // 标记左耳保持不变
    }
    else
    {
        custom_key->ear_configs[LEFT_KEY].operation = ux_app_parse_payload_convert_key_operation_to_wear_operation((common_key_operation_e)payload[1]);
    }

    if (payload[2] == 0xFF)
    {
        custom_key->ear_configs[RIGHT_KEY].operation = 0xFF; // 标记右耳保持不变
    }
    else
    {
        custom_key->ear_configs[RIGHT_KEY].operation = ux_app_parse_payload_convert_key_operation_to_wear_operation((common_key_operation_e)payload[2]);
    }

    return true;
}

bool ux_app_parse_payload_get_factory_reset_support(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_factory_reset_support invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_factory_reset_support no need to parse payload \n");
    }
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
    APP_LOG_DBG(0, "ux_app_parse_payload_set_low_latency_switch \n");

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

    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)params;
    low_latency_switch->is_low_latency = payload[0];
    return true;
}

bool ux_app_parse_payload_set_find_earbuds(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_earbuds invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_earbuds payload_len < 1 \n");
        return false;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)params;
    if (payload[0] == 0x00)
    {
        find_earbuds->ear_side = UX_APP_EAR_SIDE_LEFT;
    }
    else if (payload[0] == 0x01)
    {
        find_earbuds->ear_side = UX_APP_EAR_SIDE_RIGHT;
    }
    else if (payload[0] == 0x02)
    {
        find_earbuds->ear_side = UX_APP_EAR_SIDE_BOTH;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_earbuds invalid payload[0] \n");
        return false;
    }

    if (payload[1] == 0x00)
    {
        find_earbuds->is_start = false;
    }
    else if (payload[1] == 0x01)
    {
        find_earbuds->is_start = true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_find_earbuds invalid payload[1] \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_parse_payload_set_find_earbuds \n");
    APP_LOG_DUMP((uint8_t *)find_earbuds, sizeof(ux_app_find_earbuds_t));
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
    APP_LOG_DBG(0, "ux_app_parse_payload_set_multipoint_switch \n");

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
    multipoint_switch->is_multipoint = payload[0];
    return true;
}

bool ux_app_parse_payload_get_device_connected_count(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_connected_count invalid parameters\n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_connected_count no need to parse payload\n");
    }

    return true;
}

bool ux_app_parse_payload_set_pairing_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_pairing_mode invalid parameters\n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_pairing_mode payload_len < 1\n");
        return false;
    }

    ux_app_set_pairing_mode_t *set_pairing_mode = (ux_app_set_pairing_mode_t *)params;
    set_pairing_mode->is_pairing_mode = (payload[0] == 0x01);
    return true;
}

bool ux_app_parse_payload_set_device_connect_state(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state invalid parameters\n");
        return false;
    }

    // 至少需要1个字节的操作类型 + 6个字节的MAC地址
    if (payload_len < 7)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state payload_len < 7\n");
        return false;
    }

    ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)params;
    device_connect_state->operation_type = (ux_app_device_connect_enum_e)payload[0];
    memcpy(device_connect_state->mac_addr, &payload[1], 6);

    APP_LOG_DBG(0, "ux_app_parse_payload_set_device_connect_state type=%d %02x:%02x:%02x:%02x:%02x:%02x\n",
                device_connect_state->operation_type,
                device_connect_state->mac_addr[0], device_connect_state->mac_addr[1], device_connect_state->mac_addr[2],
                device_connect_state->mac_addr[3], device_connect_state->mac_addr[4], device_connect_state->mac_addr[5]);

    return true;
}

bool ux_app_parse_payload_get_paired_list(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_paired_list invalid parameters\n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_paired_list no need to parse payload\n");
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

bool ux_app_parse_payload_get_battery_saver_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_battery_saver_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_battery_saver_mode no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_battery_saver_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_battery_saver_mode \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_battery_saver_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_battery_saver_mode payload_len < 1 \n");
        return false;
    }

    ux_app_battery_saver_mode_t *battery_saver_mode = (ux_app_battery_saver_mode_t *)params;
    battery_saver_mode->is_battery_saver_mode = payload[0];
    return true;
}

bool ux_app_parse_payload_get_sleep_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_sleep_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_sleep_mode no need to parse payload \n");
    }
    return true;
}

bool ux_app_parse_payload_set_sleep_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_set_sleep_mode \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_sleep_mode invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_set_sleep_mode payload_len < 1 \n");
        return false;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)params;
    sleep_mode->is_sleep_mode = payload[0];
    sleep_mode->music_index = payload[1];
    return true;
}

bool ux_app_parse_payload_send_firmware_size_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_send_firmware_size_version \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_send_firmware_size_version invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_send_firmware_size_version payload_len < 1 \n");
        return false;
    }

    ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)params;

    ota_info->version_h = payload[0];
    ota_info->version_l = payload[1];
    ota_info->file_total_size = (payload[2] << 24) | (payload[3] << 16) | (payload[4] << 8) | payload[5];
    ota_info->is_left_side = payload[6];

    APP_LOG_DBG(0, "ux_app_parse_payload_send_firmware_size_version version_h:%d version_l:%d \n", ota_info->version_h, ota_info->version_l);
    APP_LOG_DBG(0, "ux_app_parse_payload_send_firmware_size_version file_total_size:%d is_left_side:%d \n", ota_info->file_total_size, ota_info->is_left_side);
    return true;
}

bool ux_app_parse_payload_firmware_transfer_progress(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_progress \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_progress invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_progress payload_len < 1 \n");
        return false;
    }

    ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)params;
    ota_info->is_left_side = payload[0];
    ota_info->packet_num_h = payload[1];
    ota_info->packet_num_l = payload[2];

    uint16_t data_len = payload_len - 3;
    if (data_len > OTA_BUFFER_SIZE_MAX)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_progress data_len > OTA_BUFFER_SIZE_MAX \n");
        return false;
    }

    ota_info->ota_buffer.len = data_len;
    memcpy(ota_info->ota_buffer.data, payload + 3, data_len);

    return true;
}

bool ux_app_parse_payload_firmware_transfer_finish(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_finish invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_firmware_transfer_finish no need to parse payload \n");
    }

    return true;
}

bool ux_app_parse_payload_get_device_mac(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_mac invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_device_mac no need to parse payload \n");
    }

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
    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_all_features invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_get_all_features no need to parse payload \n");
    }
    return true;
}

//app下发数据轮询
ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_parse_payload_get_battery_level, GET_BATTERY_LEVEL_EVENT},         // 获取设备电量
    {ux_app_parse_payload_get_box_battery_level, GET_BOX_BATTERY_LEVEL_EVENT}, // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_parse_payload_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取当前EQ模式  0x30 ////入口
    {ux_app_parse_payload_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式  0x31  ////入口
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
    {ux_app_parse_payload_get_dynamic_sound, GET_DYNAMIC_SOUND_EVENT},         // 获取动态音效状态
    {ux_app_parse_payload_set_dynamic_sound, SET_DYNAMIC_SOUND_EVENT},         // 设置动态音效状态

    // 听力保护
    {ux_app_parse_payload_get_hearing_protection, GET_HEARING_PROTECTION_EVENT}, // 获取听力保护开关
    {ux_app_parse_payload_set_hearing_protection, SET_HEARING_PROTECTION_EVENT}, // 设置听力保护开关

    // 自适应开关
    {ux_app_parse_payload_get_adaptive_switch, GET_ADAPTIVE_SWITCH_EVENT}, // 获取自适应开关状态
    {ux_app_parse_payload_set_adaptive_switch, SET_ADAPTIVE_SWITCH_EVENT}, // 设置自适应开关状态

    // 通话人生增强
    {ux_app_parse_payload_get_call_switch, GET_CALL_SWITCH_EVENT}, // 获取通话人生增强
    {ux_app_parse_payload_set_call_switch, SET_CALL_SWITCH_EVENT}, // 设置通话人生增强


    //------------------- 降噪功能 -------------------
    {ux_app_parse_payload_get_anc_mode, GET_ANC_MODE_EVENT},                   // 获取ANC模式
    {ux_app_parse_payload_set_anc_mode, SET_ANC_MODE_EVENT},                   // 设置ANC模式
    {ux_app_parse_payload_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_parse_payload_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    {ux_app_parse_payload_get_button, GET_BUTTON_EVENT},                               // 获取按键事件
    {ux_app_parse_payload_set_button, SET_BUTTON_EVENT},                               // 设置按键事件
    {ux_app_parse_payload_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_parse_payload_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置
    {ux_app_parse_payload_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},       // 获取低延时开关状态
    {ux_app_parse_payload_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},       // 设置低延时开关状态
    {ux_app_parse_payload_set_find_earbuds, SET_FIND_EARBUDS_EVENT},                   // 设置查找耳机

    {ux_app_parse_payload_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},           // 获取双连接开关状态
    {ux_app_parse_payload_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},           // 设置双连接开关状态
    {ux_app_parse_payload_get_device_connected_count, GET_DEVICE_CONNECTED_COUNT_EVENT}, // 查询耳机已连接设备数量
    {ux_app_parse_payload_set_pairing_mode, SET_PAIRING_MODE_EVENT},                     // 设置耳机配对模式
    {ux_app_parse_payload_set_device_connect_state, SET_DEVICE_CONNECT_STATE_EVENT},     // 设置指定设备的连接状态
    {ux_app_parse_payload_get_paired_list, GET_PAIRED_LIST_EVENT},                       // 获取耳机连接列表

    {ux_app_parse_payload_get_wear_check_switch, GET_WEAR_CHECK_SWITCH_EVENT},   // 获取入耳检测开关状态
    {ux_app_parse_payload_set_wear_check_switch, SET_WEAR_CHECK_SWITCH_EVENT},   // 设置入耳检测开关
    {ux_app_parse_payload_get_battery_saver_mode, GET_BATTERY_SAVER_MODE_EVENT}, // 获取续航增强模式
    {ux_app_parse_payload_set_battery_saver_mode, SET_BATTERY_SAVER_MODE_EVENT}, // 设置续航增强模式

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