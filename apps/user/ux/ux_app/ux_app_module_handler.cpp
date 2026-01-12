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
/*file: ux_app_module_handler.cpp*/
/*brief: 功能层被业务层调用,业务层在此拿数据后返回业务层进行协议组包,不能直接被通信层调用*/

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
#include "ux_main.h"
#include "ux_bt.h"
#include "user_audio.h"
#include "system.h"
#include "audio_anc.h"
#include "ux_key.h"
#include "adapter_audio.h"
#include "stdlib.h"
#include "app_ibrt_customif_cmd.h"
#include "ux_tone.h"
#include "app_at_flash.h"
#include "bts_core_if.h"
#include "bts_tws_if.h"
#include "app_tota_general.h"
#include "example.h"
#include "user_audio.h"
#include "gsensor.h"
#include "hal_codec.h"
#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"
#include "app_hfp.h"

static ux_app_device_version_t g_device_version = {0};
static ux_app_device_mac_t g_device_mac = {0};
static ux_app_module_battery_level_t g_battery_level = {0};
static ux_app_factory_reset_t g_factory_reset = {0};
static ux_app_low_latency_switch_t g_low_latency_switch = {0};
static ux_app_bass_boost_switch_t g_bass_boost_switch = {0};
static ux_app_anc_mode_t g_anc_mode = {0};
static ux_app_ldac_switch_t g_ldac_switch = {0};
static ux_app_spatial_sound_switch_t g_spatial_sound_switch = {0};
static ux_app_wind_noise_switch_t g_wind_noise = {0};
static ux_app_sleep_mode_t g_sleep_mode = {0};
static ux_app_custom_key_t g_custom_key = {0};
static ux_app_eq_mode_t g_eq_mode = {0};
static ux_app_all_features_t g_all_features = {0};
static ux_app_hearing_protection_switch_t g_hearing_protection = {0};
static ux_app_dynamic_sound_switch_t g_dynamic_sound_switch = {0};
static ux_app_find_earbuds_t g_find_earbuds = {0};
static ux_app_device_color_id_t g_device_color_id = {0};
static ux_app_multipoint_switch_t g_multipoint_switch = {0};
static ux_app_set_pairing_mode_t g_set_pairing_mode = {0};
static ux_app_wear_check_switch_t g_wear_check_switch = {0};
static ux_app_pumpWater_switch_t g_pumpWater_switch = {0};
static ux_app_dolby_support_t g_dolby_support = {0};
static ux_app_battery_saver_mode_t g_battery_saver_mode = {0};
static ux_app_tone_language_t g_tone_language = {0};
static ux_app_tone_level_t g_tone_level = {0};
static ux_app_adaptive_switch_t g_adaptive_switch = {0};
static ux_app_call_switch_t g_call_switch = {0};
#if defined(__SOUNDPEATS_APP_PROTOCOL__)
static ux_app_dynamic_eq_switch_t g_dynamic_eq_switch = {0};
static ux_app_disable_touch_switch_t g_disable_touch_switch = {0};
ux_app_paired_list_t g_paired_list = {0};
#endif
ux_app_device_connect_state_t g_device_connect_state = {0};
ux_app_ota_info_t g_ota_info = {0};

const ux_app_module_table_value_t ux_app_spatial_sound_map[] = {
    {UX_APP_SPATIAL_SOUND_NORMAL, AUDIO_DOLBY_MODE_CLOSE},
    {UX_APP_SPATIAL_SOUND_MUSIC, AUDIO_DOLBY_MODE_MUSIC},
    {UX_APP_SPATIAL_SOUND_CINEMA, AUDIO_DOLBY_MODE_MOVIE},
};

const ux_app_module_table_value_t ux_app_ear_color_map[] = {
    {UX_APP_EAR_COLOR_INVALID,              ERA_COLOR_INVALID},
    {UX_APP_EAR_COLOR_BLACK,                EAR_COLOR_BLACK},
    {UX_APP_EAR_COLOR_WHITE,                EAR_COLOR_WHITE},
    {UX_APP_EAR_COLOR_GRAY,                 EAR_COLOR_GRAY},
    {UX_APP_EAR_COLOR_BLUE,                 EAR_COLOR_BLUE},
    {UX_APP_EAR_COLOR_PINK,                 EAR_COLOR_PINK},
    {UX_APP_EAR_COLOR_GREEN,                EAR_COLOR_GREEN},
    {UX_APP_EAR_COLOR_PURPLE,               EAR_COLOR_PURPLE},
    {UX_APP_EAR_COLOR_RED,                  EAR_COLOR_RED},
    {UX_APP_EAR_COLOR_GOLD,                 EAR_COLOR_GOLD},
    {UX_APP_EAR_COLOR_SILVER,               EAR_COLOR_SILVER},
    {UX_APP_EAR_COLOR_GRADIENT,             EAR_COLOR_GRADIENT},
    {UX_APP_EAR_COLOR_TRANSPARENT_GRAY,     EAR_COLOR_TRANSPARENT_GRAY},
    {UX_APP_EAR_COLOR_TRANSLUCENT_WHITE,    EAR_COLOR_TRANSLUCENT_WHITE},
};

const ux_app_module_table_value_t ux_app_operation_map[] = {
    {UX_APP_OPERATION_NONE,                WEARSDK_NONE},
    {UX_APP_OPERATION_PLAY_PAUSE,          WEARSDK_PLAY_PAUSE},
    {UX_APP_OPERATION_PREVIOUS_TRACK,      WEARSDK_BACK_SONG},
    {UX_APP_OPERATION_NEXT_TRACK,          WEARSDK_FORWARD_SONG},
    {UX_APP_OPERATION_VOICE_ASSISTANT,     WEARSDK_SIRI},
    {UX_APP_OPERATION_LOW_LATENCY,         WEARSDK_GAME_MODE},
    {UX_APP_OPERATION_AMBIENT_SOUND,       WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION},
    {UX_APP_OPERATION_SURROUND_SOUND,      WEARSDK_SYRROND_SWITCH},
    {UX_APP_OPERATION_VOLUME_UP,           WEARSDK_VOLUME_UP},     
    {UX_APP_OPERATION_VOLUME_DOWN,         WEARSDK_VOLUME_DOWN},
    {UX_APP_OPERATION_BASS_BOOST,          WEARSDK_BASS_ENHANCEMENT},
    {UX_APP_OPERATION_DYNAMIC_SOUND,       WEARSDK_DYNAMIC_SOUND},
    {UX_APP_OPERATION_WAKE_UP_AI,          WEARSDK_WAKE_UP_AI},
    {UX_APP_OPERATION_OFF_NOISE_REDUCTION, WEARSDK_OFF_NOISE_REDUCTION},
};

const ux_app_module_map_table_t g_module_map_table_groups[] = {
    {.map_table = ux_app_spatial_sound_map,
     .table_size = sizeof(ux_app_spatial_sound_map) / sizeof(ux_app_spatial_sound_map[0]),
     .table_name = MODULE_MAP_TABLE_SPATIAL_SOUND,
     .entry_size = sizeof(ux_app_module_table_value_t)},
     
     {.map_table = ux_app_ear_color_map,
     .table_size = sizeof(ux_app_ear_color_map) / sizeof(ux_app_ear_color_map[0]),
     .table_name = MODULE_MAP_TABLE_EAR_COLOR,
     .entry_size = sizeof(ux_app_module_table_value_t)},

     {.map_table = ux_app_operation_map,
     .table_size = sizeof(ux_app_operation_map) / sizeof(ux_app_operation_map[0]),
     .table_name = MODULE_MAP_TABLE_OPERATION,
     .entry_size = sizeof(ux_app_module_table_value_t)},

};

const size_t g_module_map_table_count = sizeof(g_module_map_table_groups) / sizeof(g_module_map_table_groups[0]);

int ux_app_module_convert_from_module_to_extern_by_table(int src_value, int default_value, const char *table_name)
{
    if (table_name == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_convert_from_module_to_extern_by_table table_name is NULL\n");
        return default_value;
    }

    for (size_t table_idx = 0; table_idx < g_module_map_table_count; table_idx++)
    {
        const ux_app_module_map_table_t *table = &g_module_map_table_groups[table_idx];

        if (strcmp(table->table_name, table_name) == 0)
        {
            const ux_app_module_table_value_t *map_entries = (const ux_app_module_table_value_t *)table->map_table;

            for (size_t i = 0; i < table->table_size; i++)
            {
                if (map_entries[i].src_value == src_value)
                {
                    APP_LOG_DBG(0, "ux_app_module_convert_from_module_to_extern_by_table found src=%d, dst=%d\n",
                                src_value, map_entries[i].dst_value);
                    return map_entries[i].dst_value;
                }
            }

            APP_LOG_DBG(0, "ux_app_module_convert_from_module_to_extern_by_table not found src=%d return default=%d\n",
                        src_value, default_value);
            return default_value;
        }
    }

    APP_LOG_DBG(0, "ux_app_module_convert_from_module_to_extern_by_table not found return default=%d\n", default_value);
    return default_value;
}

int ux_app_module_convert_from_extern_to_module_by_table(int dst_value, int default_value, const char *table_name)
{
    if (table_name == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_convert_from_extern_to_module_by_table table_name is NULL\n");
        return default_value;
    }

    for (size_t table_idx = 0; table_idx < g_module_map_table_count; table_idx++)
    {
        const ux_app_module_map_table_t *table = &g_module_map_table_groups[table_idx];

        if (strcmp(table->table_name, table_name) == 0)
        {
            const ux_app_module_table_value_t *map_entries =
                (const ux_app_module_table_value_t *)table->map_table;

            for (size_t i = 0; i < table->table_size; i++)
            {
                if (map_entries[i].dst_value == dst_value)
                {
                    APP_LOG_DBG(0, "ux_app_module_convert_from_extern_to_module_by_table found dst=%d, src=%d\n",
                                dst_value, map_entries[i].src_value);
                    return map_entries[i].src_value;
                }
            }

            APP_LOG_DBG(0, "ux_app_module_convert_from_extern_to_module_by_table not found dst=%d return default=%d\n",
                        dst_value, default_value);
            return default_value;
        }
    }

    APP_LOG_DBG(0, "ux_app_module_convert_from_extern_to_module_by_table not found, return default=%d\n", default_value);
    return default_value;
}

// 验证器 用于验证业务层的请求是否合法
static module_validate_result_e g_last_validate_result = VALIDATE_PASS;

ux_app_module_validator_t g_module_validator = {
    .validator = NULL,
    .context = NULL};

void ux_app_module_int_validator(module_validator_func_t validator, void *context)
{
    g_module_validator.validator = validator;
    g_module_validator.context = context;
}

void ux_app_module_deint_validator(void)
{
    g_module_validator.validator = NULL;
    g_module_validator.context = NULL;
}

bool ux_app_module_validate(ux_app_event_id_t event_id, const cmd_params *params)
{
    if (g_module_validator.validator)
    {
        g_last_validate_result = g_module_validator.validator(event_id, params);
        APP_LOG_DBG(0, "ux_app_module_validate has validator checker result: %d\n", g_last_validate_result);
        return (g_last_validate_result == VALIDATE_PASS);
    }
    g_last_validate_result = VALIDATE_PASS;
    APP_LOG_DBG(0, "ux_app_module_validate no validator checker, default to VALIDATE_PASS\n");
    return true;
}

module_validate_result_e ux_app_module_get_last_validate_result(void)
{
    return g_last_validate_result;
}

//------------------- 电量相关 ------------------
// app获取耳机电量 左/右耳/充电盒等电量
void ux_app_module_handle_get_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_module_battery_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memset(&g_battery_level, 0, sizeof(ux_app_module_battery_level_t));
    uint8_t local_battery = 0xff;
    uint8_t peer_battery = 0xff;
    uint8_t box_battery = 0xff;
    bool local_ear_charging = false;
    bool peer_ear_charging = false;
    bool box_charging = false;
    bool local_ear_in_box = false;
    bool peer_ear_in_box = false;

#ifndef USER_STEREO_CFG
#if defined(CYWEE_ALGO)
    uint8_t gside = gsensor_side_local_get();
#endif
    uint8_t ear_side = ux_get_ear_side();
#if defined(CYWEE_ALGO)
    if(CYWEE_SIDE_LEFT == gside)
    {
        ear_side  = UX_EAR_SIDE_LEFT;
        
    }else if(CYWEE_SIDE_RIGHT == gside)
    {
        ear_side  = UX_EAR_SIDE_RIGHT;
    }
#endif
    local_battery = ux_get_battery_level_local();
    peer_battery = ux_get_battery_level_peer();
    local_ear_charging = false;
    peer_ear_charging = false;
    local_ear_in_box = ux_get_ear_inbox_local_state();
    peer_ear_in_box = ux_get_ear_inbox_peer_state();

    if (ux_get_battery_level_box() == 0xFF)
    {
        box_battery = 0;      // 当充电盒电量无效时默认为0
        box_charging = false; // 当充电盒电量无效时默认为未充电
    }
    else
    {
        box_battery = ux_get_battery_level_box() & 0x7F;                   // 取充电盒电量的低7位
        box_charging = (ux_get_battery_level_box() & 0x80) ? true : false; // 当充电盒电量有效时最高位为充电状态
    }

    if (ear_side == UX_EAR_SIDE_LEFT)
    {
        g_battery_level.left_ear_battery = local_battery;
        g_battery_level.right_ear_battery = peer_battery;
        g_battery_level.left_ear_charging = local_ear_charging;
        g_battery_level.right_ear_charging = peer_ear_charging;
        g_battery_level.left_ear_in_box = local_ear_in_box;
        g_battery_level.right_ear_in_box = peer_ear_in_box;
    }
    else if (ear_side == UX_EAR_SIDE_RIGHT)
    {
        g_battery_level.left_ear_battery = peer_battery;
        g_battery_level.right_ear_battery = local_battery;
        g_battery_level.left_ear_charging = peer_ear_charging;
        g_battery_level.right_ear_charging = local_ear_charging;
        g_battery_level.left_ear_in_box = peer_ear_in_box;
        g_battery_level.right_ear_in_box = local_ear_in_box;
    }

    g_battery_level.box_charging = box_charging;
    g_battery_level.box_battery = box_battery;
#else
    local_battery = ux_get_battery_level_local();
    g_battery_level.left_ear_battery = local_battery;
    g_battery_level.right_ear_battery = peer_battery;
    g_battery_level.box_battery = box_battery;
    g_battery_level.left_ear_charging = local_ear_charging;
    g_battery_level.right_ear_charging = peer_ear_charging;
    g_battery_level.box_charging = box_charging;
    g_battery_level.left_ear_in_box = local_ear_in_box;
    g_battery_level.right_ear_in_box = peer_ear_in_box;
#endif

    memcpy(ux_app_module_data->module_data, &g_battery_level, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level L_level:%d R_level:%d \n", g_battery_level.left_ear_battery, g_battery_level.right_ear_battery);
    APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level box_level:%d box_charging:%d \n", g_battery_level.box_battery, g_battery_level.box_charging);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_left_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_left_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_module_battery_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_left_battery_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memset(&g_battery_level, 0, sizeof(ux_app_module_battery_level_t));
    ux_app_module_data_t tempData;

    ux_app_module_handle_get_battery_level(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_module_battery_level_t))
    {
        memcpy(&g_battery_level, tempData.module_data, sizeof(ux_app_module_battery_level_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_left_battery_level: Invalid data length (%d)\n", tempData.len);
    }

    memcpy(ux_app_module_data->module_data, &g_battery_level, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_left_battery_level left_ear_battery:%d\n", g_battery_level.left_ear_battery);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_right_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_right_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_module_battery_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_right_battery_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memset(&g_battery_level, 0, sizeof(ux_app_module_battery_level_t));
    ux_app_module_data_t tempData;

    ux_app_module_handle_get_battery_level(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_module_battery_level_t))
    {
        memcpy(&g_battery_level, tempData.module_data, sizeof(ux_app_module_battery_level_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_right_battery_level: Invalid data length (%d)\n", tempData.len);
    }

    memcpy(ux_app_module_data->module_data, &g_battery_level, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_right_battery_level right_ear_battery:%d\n", g_battery_level.right_ear_battery);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_box_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_box_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_module_battery_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_box_battery_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memset(&g_battery_level, 0, sizeof(ux_app_module_battery_level_t));
    uint8_t box_battery = 0xff;
    bool box_charging = false;

    if (ux_get_battery_level_box() == 0xFF)
    {
        box_battery = 0;      // 当充电盒电量无效时默认为0
        box_charging = false; // 当充电盒电量无效时默认为未充电
    }
    else
    {
        box_battery = ux_get_battery_level_box() & 0x7F;                   // 取充电盒电量的低7位
        box_charging = (ux_get_battery_level_box() & 0x80) ? true : false; // 当充电盒电量有效时最高位为充电状态
    }

    g_battery_level.box_battery = box_battery;
    g_battery_level.box_charging = box_charging;

    memcpy(ux_app_module_data->module_data, &g_battery_level, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_box_battery_level box_battery:%d box_charging:%d\n", g_battery_level.box_battery, g_battery_level.box_charging);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

//------------------- 音频功能相关 -------------------
// app获取当前eq模式 流行/DJ/古典/自定义等
void ux_app_module_handle_get_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data) ////
{
    POSSIBLY_UNUSED ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;
    memset(&g_eq_mode, 0, sizeof(ux_app_eq_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_eq_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_eq_mode.eq_mode = (EQ_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);
    APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode nv_eq_mode:%d\n", g_eq_mode.eq_mode);

#if defined(PRODUCT_PM136)
    if (g_eq_mode.eq_mode == EQ_MODE_DOLBY_MUSIC || g_eq_mode.eq_mode == EQ_MODE_DOLBY_MOVIE)
    {
        g_eq_mode.eq_mode = EQ_MODE_INVAIL;
    }
    else if (audio_get_app_battery_saver_mode())
    {
        g_eq_mode.eq_mode = EQ_MODE_INVAIL;
    }
#endif

    memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode cur_eq_mode:%d\n", g_eq_mode.eq_mode);
}

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
void ux_app_module_handle_set_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if(params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode params is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_eq_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_EQ_MODE_EVENT, params))
    {

        g_eq_mode.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode validation failed\n");
        return;
    }

    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) // 关闭杜比
    {
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
    ux_app_protocol_manager_notify_spatial_sound();

    uint8_t last_rev_num = g_eq_mode.last_rev_num;
    uint8_t rev_num = eq_mode->rev_num;
    uint8_t eq_num = eq_mode->eq_config.num;

    if (g_eq_mode.eq_config.num != eq_num || last_rev_num > rev_num) // 如果参数中的eq条数和g_eq_mode中的条数不一致，则清空g_eq_mode
    {
        memset(&g_eq_mode, 0, sizeof(ux_app_eq_mode_t));
        g_eq_mode.eq_config.num = eq_num;
        g_eq_mode.last_rev_num = 1;
        last_rev_num = 1;
    }

    g_eq_mode.rev_num = rev_num; // 填充这次接收到的频点数据
    g_eq_mode.eq_config.gain = eq_mode->eq_config.gain;
    g_eq_mode.eq_config.param[rev_num - 1].type = eq_mode->eq_config.param[0].type;
    g_eq_mode.eq_config.param[rev_num - 1].gain = eq_mode->eq_config.param[0].gain;
    g_eq_mode.eq_config.param[rev_num - 1].fc = eq_mode->eq_config.param[0].fc;
    g_eq_mode.eq_config.param[rev_num - 1].Q = eq_mode->eq_config.param[0].Q;

    if ((rev_num - last_rev_num) > 1) // 填充缺失的频点为不生效的值
    {
        for (uint8_t i = last_rev_num; i < (rev_num - 1); i++)
        {
            g_eq_mode.eq_config.param[i].type = 1; //除了第一条频点滤波器类型是HIGH_PASS，其余都是PEAK
            g_eq_mode.eq_config.param[i].gain = 0;
            g_eq_mode.eq_config.param[i].fc = 100;
            g_eq_mode.eq_config.param[i].Q = 1;
        }
    }

    if (eq_num == rev_num) // 当前接收频点为app发送最大频点数时
    {
        if (eq_num < MAX_CUSTOME_EQ)
        {
            for (uint8_t j = eq_num; j < MAX_CUSTOME_EQ; j++) // 填充默认不生效的值
            {
                g_eq_mode.eq_config.param[j].type = 1;
                g_eq_mode.eq_config.param[j].gain = 0;
                g_eq_mode.eq_config.param[j].fc = 100;
                g_eq_mode.eq_config.param[j].Q = 1;
                g_eq_mode.eq_config.num++;
            }
        }

        g_eq_mode.last_rev_num = MAX_CUSTOME_EQ;
        app_user_nv_set_audio_cfg(APP_AUDIO_CUSTOM_EQ, (uint8_t *)&g_eq_mode.eq_config, sizeof(APP_IIR_CFG_CUSTOM_T)); // 503-11项目的频点数据全部都是由app下发

        // 实际生效
        adapter_audio_update_eq_cfg();
        audio_set_eq_mode_change(true);
        g_eq_mode.is_switch_success = true;
        memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
        return;
    }

    g_eq_mode.last_rev_num = rev_num;
    g_eq_mode.is_switch_success = false;
    memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
}
#else

// app设置eq模式 下发EQ参数进行设置
void ux_app_module_handle_set_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;
    memset(&g_eq_mode, 0, sizeof(ux_app_eq_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_eq_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_EQ_MODE_EVENT, params))
    {

        g_eq_mode.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode validation failed\n");
        return;
    }

    //关闭杜比
    if (dolby_get_current_mode() != AUDIO_DOLBY_MODE_CLOSE) {
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
    ux_app_protocol_manager_notify_spatial_sound();

    //bose 用 AUDIO_DYNAMIC_MODE_BALANCE
    //其他eq模式用 AUDIO_DYNAMIC_MODE_BASS
#ifdef PRODUCT_PM136

    if(audio_get_app_battery_saver_mode() == true)
    {
        uint8 battery_saver_mode = 0;
        app_user_nv_set_audio_cfg(APP_AUDIO_LOW_POWER, &battery_saver_mode, 1);
        ux_app_common_notify_battery_saver_mode();
    }
    if (eq_mode->eq_mode != EQ_MODE_BASEUS_CLASSICAL) {
        audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BALANCE);
    } else {
        audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BASS);
    }
    
    if (audio_a2dp_get_is_ldac_mode()) {
        if (eq_mode->eq_mode == EQ_MODE_SOUND_BY_BOSE) {
            eq_mode->eq_mode = EQ_MODE_BASEUS_CLASSICAL;
        }
    }
#endif
    APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode:eq_mode:%d", eq_mode->eq_mode);

    if (eq_mode->eq_mode != EQ_MODE_CUSTOM)
    {
        // 非自定义EQ直接查询对应的EQ配置然后进行设置
        app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &eq_mode->eq_mode, 1);
    }
    else
    {
        app_user_nv_set_audio_cfg(APP_AUDIO_CUSTOM_EQ, (uint8_t *)&eq_mode->eq_config, sizeof(APP_IIR_CFG_CUSTOM_T));
    }

    // 实际生效
    ux_set_dynamic_audio_eq();
    g_eq_mode.is_switch_success = true;
    memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);
}
#endif

#if defined(PRODUCT_BO1165)
// 获取动态EQ开关状态
void ux_app_module_handle_get_dynamic_eq_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_dynamic_eq_switch, 0, sizeof(ux_app_dynamic_eq_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_eq_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_dynamic_eq_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_eq_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_dynamic_eq_switch.is_open = audio_get_dynamic_eq_switch();
    memcpy(ux_app_module_data->module_data, &g_dynamic_eq_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_eq_switch is_open:%d\n", g_dynamic_eq_switch.is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置动态EQ开关状态
void ux_app_module_handle_set_dynamic_eq_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_dynamic_eq_switch_t *dynamic_eq_switch = (ux_app_dynamic_eq_switch_t *)params;
    memset(&g_dynamic_eq_switch, 0, sizeof(ux_app_dynamic_eq_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_eq_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_dynamic_eq_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_eq_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t switch_state = audio_get_dynamic_eq_switch();
    if (dynamic_eq_switch->is_open != switch_state){
        audio_set_dynamic_eq_switch(dynamic_eq_switch->is_open);
        ux_app_protocol_manager_notify_dynamic_eq();//主动上报一次动态eq状态
    }

    switch_state = audio_get_dynamic_eq_switch();
    g_dynamic_eq_switch.is_success = true;

    memcpy(ux_app_module_data->module_data, &g_dynamic_eq_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_eq_switch set_state:%d switch_state:%d\n",dynamic_eq_switch->is_open,switch_state);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}
#endif

// 获取dirac_opteo_eq 类似于空间音频 特属于Nothing app
void ux_app_module_handle_get_dirac_opteo_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 设置dirac_opteo_eq 类似于空间音频 特属于Nothing app
void ux_app_module_handle_set_dirac_opteo_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取a2dp当前音频格式 包括AAC/LDAC/LHDC等
void ux_app_module_handle_get_hires_codec(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 设置a2dp当前音频格式 包括AAC/LDAC/LHDC等
void ux_app_module_handle_set_hires_codec(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取LDAC开关状态
void ux_app_module_handle_get_ldac_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)params;
    memset(&g_ldac_switch, 0, sizeof(ux_app_ldac_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_ldac_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    HIRSE_CODE_MODE_E hires_codec_mode = (HIRSE_CODE_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);

    if (hires_codec_mode == HIRSE_CODE_LDAC) // 0 AAC 1 LHDC 2 LDAC
    {
        g_ldac_switch.is_ldac = true;
    }
    else
    {
        g_ldac_switch.is_ldac = false;
    }

    memcpy(ux_app_module_data->module_data, &g_ldac_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch is_ldac:%d\n", g_ldac_switch.is_ldac);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

#ifdef A2DP_LDAC_ON
// 设置LDAC开关状态
void ux_app_module_handle_set_ldac_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)params;
    uint8_t hires_codec_mode = HIRSE_CODE_AAC;
    memset(&g_ldac_switch, 0, sizeof(ux_app_ldac_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_ldac_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_LDAC_SWITCH_EVENT, params))
    {
        g_ldac_switch.is_ldac_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_ldac_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch validation failed\n");
        return;
    }

    if (ldac_switch->is_ldac)
    {
#ifdef PRODUCT_BO1165
        bool is_switch = false;
        app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_EQ, (uint8_t *)&is_switch, sizeof(is_switch));
#endif
        hires_codec_mode = HIRSE_CODE_LDAC;
        app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        g_ldac_switch.is_ldac_switch_success = true;

#if defined(A2DP_LDAC_ON)
#if defined(__SOUNDPEATS_APP_PROTOCOL__) || defined(__BASEUS_APP_PROTOCOL_V2__)// 两个项目要求LDAC开启时，双连接状态必须是关闭

        uint8_t current_max_links = app_ui_support_max_links();
        bool is_currently_multipoint = (current_max_links > 1);

        if (is_currently_multipoint && (TWS_SLAVE_ROLE != bt_get_tws_role()))
        {
            bool change_success = false;

            change_success = app_ui_change_support_max_links_ext(SINGLE_POINT_MODE, &remote, 1);//关闭双连接
            current_max_links = app_ui_support_max_links();
            is_currently_multipoint = (current_max_links > 1);

            if (change_success && is_currently_multipoint == false)
            {
                nv_userdata_set_connect_type(is_currently_multipoint); // 保存设置到NV存储
                ux_user_sync_tws_data();                               // 同步设置到从耳
            }
        }
#endif
        audio_ldac_codec_switch(hires_codec_mode);
#endif
    }
    else
    {
        hires_codec_mode = HIRSE_CODE_AAC;// 关闭ldac暂时默认设置为AAC
        app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        g_ldac_switch.is_ldac_switch_success = true;

#if defined(A2DP_LDAC_ON)
        audio_ldac_codec_switch(hires_codec_mode);

#if defined(__SOUNDPEATS_APP_PROTOCOL__) // 503-11项目要求关闭ldac后要自动开启双连接

        uint8_t max_links = app_ui_support_max_links();
        bool is_multipoint = (max_links > 1);

        if (!is_multipoint && (TWS_SLAVE_ROLE != bt_get_tws_role()))
        {
            bool change_success = false;

            change_success = app_ui_change_support_max_links_ext(DOUBLE_POINT_MODE, &remote, 1); //开启双连接
            max_links = app_ui_support_max_links();
            is_multipoint = (max_links > 1);

            if (change_success && is_multipoint == true) //成功开启双连接
            {
                nv_userdata_set_connect_type(is_multipoint); // 保存设置到NV存储
                ux_user_sync_tws_data();                     // 同步设置到从耳
            }
        }
#endif

#endif
    }

    memcpy(ux_app_module_data->module_data, &g_ldac_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch is_ldac = %d \n", ldac_switch->is_ldac);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}
#endif

// 获取低音增强开关状态
void ux_app_module_handle_get_bass_boost_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)params;
    // memset(&g_bass_boost_switch, 0, sizeof(ux_app_bass_boost_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_bass_boost_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    //To do
    // g_bass_boost_switch.is_bass_boost = adapter_audio_bass_enhancer_get_switch();
    memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch is_bass_boost:%d bass_get_switch:%d \n", g_bass_boost_switch.is_bass_boost, adapter_audio_bass_enhancer_get_switch());
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置低音增强开关状态
void ux_app_module_handle_set_bass_boost_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_bass_boost_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_BASS_BOOST_SWITCH_EVENT, params))
    {
        g_bass_boost_switch.is_bass_boost_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch validation failed\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch need_set:%d cur_set:%d\n", bass_boost_switch->is_bass_boost, g_bass_boost_switch.is_bass_boost);
    if (bass_boost_switch->is_bass_boost == g_bass_boost_switch.is_bass_boost)
    {
        g_bass_boost_switch.is_bass_boost_switch_success = true;
        memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch is_bass_boost:%d is already set\n", bass_boost_switch->is_bass_boost);
        return;
    }

    if (bass_boost_switch->is_bass_boost)
    {
        // Todo 最新需求切换低音增强EQ模式
        // app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &eq_mode->eq_mode, 1);
        // adapter_audio_update_eq_cfg();
        // audio_set_eq_mode_change(true);

        g_bass_boost_switch.is_bass_boost = true;
        g_bass_boost_switch.is_bass_boost_switch_success = true;
    }
    else
    {
        // Todo 切换回正常EQ模式
        g_bass_boost_switch.is_bass_boost = false;
        g_bass_boost_switch.is_bass_boost_switch_success = true;
    }

    memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取空间音频开关状态
void ux_app_module_handle_get_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    memset(&g_spatial_sound_switch, 0, sizeof(ux_app_spatial_sound_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_spatial_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t audio_mode = (AUDIO_DOLBY_MODE_T)dolby_get_current_mode();
    uint8_t converted_mode = (uint8_t)ux_app_module_convert_from_extern_to_module_by_table(audio_mode, UX_APP_SPATIAL_SOUND_NORMAL, MODULE_MAP_TABLE_SPATIAL_SOUND);

    g_spatial_sound_switch.spatial_sound_mode = converted_mode;
    memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound audio_mode:%d converted_mode:%d\n", audio_mode, converted_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置空间音频开关状态
void ux_app_module_handle_set_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    memset(&g_spatial_sound_switch, 0, sizeof(ux_app_spatial_sound_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_spatial_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_SPATIAL_SOUND_EVENT, params))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound validation failed\n");
        g_spatial_sound_switch.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);
        return;
    }

    uint8_t module_mode = spatial_sound->spatial_sound_mode;
    uint8_t converted_mode = ux_app_module_convert_from_module_to_extern_by_table(module_mode, AUDIO_DOLBY_MODE_CLOSE, MODULE_MAP_TABLE_SPATIAL_SOUND);
    audio_set_dolby_mode((AUDIO_DOLBY_MODE_T)converted_mode);
#if defined(PRODUCT_PM136)
    //切换杜比，关掉续航增强模式
    if(audio_get_app_battery_saver_mode() == true)
    {
        uint8 battery_saver_mode = 0;
        app_user_nv_set_audio_cfg(APP_AUDIO_LOW_POWER, &battery_saver_mode, 1);
        ux_app_common_notify_battery_saver_mode();
    }
    //刷新杜比模式的eq
    ux_dolby_eq_mode();
    ux_set_dynamic_audio_eq();
    ux_app_protocol_manager_notify_eq_mode();
#endif

    g_spatial_sound_switch.is_switch_success = true;
    memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound module_mode:%d converted_mode:%d\n", module_mode, converted_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
    // app_user_flash_refresh();                        // for test
}

// 切换空间音效模式
void ux_app_module_handle_switch_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    memset(&g_spatial_sound_switch, 0, sizeof(ux_app_spatial_sound_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_switch_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_spatial_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_switch_spatial_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    app_user_set_dolby_switch(spatial_sound->is_enable);
    uint8_t audio_mode = (AUDIO_DOLBY_MODE_T)dolby_get_current_mode();
    uint8_t converted_mode = (uint8_t)ux_app_module_convert_from_extern_to_module_by_table(audio_mode, UX_APP_SPATIAL_SOUND_NORMAL, MODULE_MAP_TABLE_SPATIAL_SOUND);

#if defined(PRODUCT_BO1165)
    ux_app_protocol_manager_notify_dynamic_eq();//主动上报一次动态eq状态
#endif

    g_spatial_sound_switch.spatial_sound_mode = converted_mode;
    g_spatial_sound_switch.is_switch_success = true;
    memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);

    // app_user_flash_refresh(); // for test
    APP_LOG_DBG(0, "ux_app_module_handle_switch_spatial_sound spatial_sound_mode:%d\n", spatial_sound->spatial_sound_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取动态音效状态
void ux_app_module_handle_get_dynamic_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_dynamic_sound_switch_t *dynamic_sound = (ux_app_dynamic_sound_switch_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_sound module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_dynamic_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // TODO 需要audio提供动态音效接口
    g_dynamic_sound_switch.dynamic_sound_mode = audio_a2dp_get_dynamic_audio_mode();
    memcpy(ux_app_module_data->module_data, &g_dynamic_sound_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_dynamic_sound dynamic_sound_mode:%d\n", g_dynamic_sound_switch.dynamic_sound_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置动态音效状态
void ux_app_module_handle_set_dynamic_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_dynamic_sound_switch_t *dynamic_sound = (ux_app_dynamic_sound_switch_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_sound module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_dynamic_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_DYNAMIC_SOUND_EVENT, params))
    {
        g_dynamic_sound_switch.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_dynamic_sound_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_sound validation failed\n");
        return;
    }

    if (dynamic_sound->dynamic_sound_mode == 0x00)
    {
        // audio_set_ear_protection_switch(true);//TODO 需要audio提供切换接口
        g_dynamic_sound_switch.dynamic_sound_mode = dynamic_sound->dynamic_sound_mode;
        g_dynamic_sound_switch.is_switch_success = true;
        audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_CLOSE);
    }
    else if (dynamic_sound->dynamic_sound_mode == 0x01)
    {
        // audio_set_ear_protection_switch(true);//TODO 需要audio提供切换接口
        g_dynamic_sound_switch.dynamic_sound_mode = dynamic_sound->dynamic_sound_mode;
        g_dynamic_sound_switch.is_switch_success = true;
        audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BASS);
    }
    else if (dynamic_sound->dynamic_sound_mode == 0x02)
    {
        // audio_set_ear_protection_switch(true);//TODO 需要audio提供切换接口
        g_dynamic_sound_switch.dynamic_sound_mode = dynamic_sound->dynamic_sound_mode;
        g_dynamic_sound_switch.is_switch_success = true;
        if (audio_a2dp_get_is_ldac_mode()) {
            audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_CLOSE);
        } else {
            audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BALANCE);
        }
    }

    memcpy(ux_app_module_data->module_data, &g_dynamic_sound_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_dynamic_sound dynamic_sound_mode:%d\n", dynamic_sound->dynamic_sound_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_dolby_support(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_dolby_support_t *dolby_support = (ux_app_dolby_support_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dolby_support module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_dolby_support_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_dolby_support: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_dolby_support.is_dolby_support = dolby_support->is_dolby_support;
    g_dolby_support.is_success = true;

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    user_set_dolby_device(g_dolby_support.is_dolby_support);
#endif

    memcpy(ux_app_module_data->module_data, &g_dolby_support, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_dolby_support is_dolby_supported:%d\n", g_dolby_support.is_dolby_support);
}

// 获取听力保护状态
void ux_app_module_handle_get_hearing_protection(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_hearing_protection_switch_t *hearing_protection = (ux_app_hearing_protection_switch_t *)params;
    // memset(&g_hearing_protection, 0, sizeof(ux_app_hearing_protection_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_hearing_protection module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_hearing_protection_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_hearing_protection: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    #if 0//zhc todo 需要audio提供空间接口
    if (audio_get_ear_protection_switch()) // 听力保护处于开的状态 需要回复db值
    {
        g_hearing_protection.is_hearing_protection = true;
        g_hearing_protection.level_state = audio_get_ear_protection_level();
    }
    else
    {
        g_hearing_protection.is_hearing_protection = false;
    }
    #endif

    memcpy(ux_app_module_data->module_data, &g_hearing_protection, ux_app_module_data->len);
    // APP_LOG_DBG(0, "ux_app_module_handle_get_hearing_protection is_g_level_state:%d  nv_level_state:%d\n", g_hearing_protection.level_state, audio_get_ear_protection_level());//zhc todo 需要audio提供空间接口
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置听力保护状态
void ux_app_module_handle_set_hearing_protection(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_hearing_protection_switch_t *hearing_protection = (ux_app_hearing_protection_switch_t *)params;
    // memset(&g_hearing_protection, 0, sizeof(ux_app_hearing_protection_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_hearing_protection module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_hearing_protection_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_hearing_protection: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // APP_LOG_DBG(0, "ux_app_module_handle_set_hearing_protection need_set:%d cur_set:%d level_state:%d\n", hearing_protection->is_hearing_protection, audio_get_ear_protection_switch(), hearing_protection->level_state);//zhc todo 需要audio提供空间接口
    // if (hearing_protection->is_hearing_protection == audio_get_ear_protection_switch())//zhc todo 需要audio提供空间接口
    {
        g_hearing_protection.is_switch_success = true;
        memcpy(ux_app_module_data->module_data, &g_hearing_protection, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_hearing_protection is_hearing_protection:%d is already set\n", hearing_protection->is_hearing_protection);
        return;
    }

    if (hearing_protection->is_hearing_protection)
    {
        // audio_set_ear_protection_switch(true);//zhc todo 需要audio提供空间接口
        if (hearing_protection->level_state != 0xFF) // 如果level_state为0xFF则不设置等级 只是打开听力保护
        {
            // audio_set_ear_protection_level(hearing_protection->level_state);//zhc todo 需要audio提供空间接口
            g_hearing_protection.level_state = hearing_protection->level_state;
        }

        g_hearing_protection.is_switch_success = true;
    }
    else
    {
        // audio_set_ear_protection_switch(false);//zhc todo 需要audio提供空间接口
        g_hearing_protection.is_switch_success = true;
    }

    memcpy(ux_app_module_data->module_data, &g_hearing_protection, ux_app_module_data->len);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取左右耳声道自适应开关状态
void ux_app_module_handle_get_adaptive_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_adaptive_switch, 0, sizeof(ux_app_adaptive_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_adaptive_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_adaptive_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_adaptive_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_PM136
    g_adaptive_switch.is_open = audio_get_app_cywee_algo_check();
#endif

    memcpy(ux_app_module_data->module_data, &g_adaptive_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_adaptive_switch state:%d\n",g_adaptive_switch.is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置左右耳声道自适应开关状态
void ux_app_module_handle_set_adaptive_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_adaptive_switch module_data is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_adaptive_switch_t *adaptive_switch = (ux_app_adaptive_switch_t *)params;
    memset(&g_adaptive_switch, 0, sizeof(ux_app_adaptive_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_adaptive_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_adaptive_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_adaptive_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t is_open = adaptive_switch->is_open;
#ifdef PRODUCT_PM136
    app_user_nv_set_audio_cfg(APP_AUDIO_CYWEE_ALGO,&is_open,1);
    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_notify_adaptive_switch);
    user_timer_ctrl_start(500, (uint32_t)ux_app_protocol_manager_notify_adaptive_switch, 0, 0, 0);
#endif

    g_adaptive_switch.is_success = true;
    memcpy(ux_app_module_data->module_data, &g_adaptive_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_adaptive_switch set_state:%d\n",is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取通话人声增强
void ux_app_module_handle_get_call_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_call_switch, 0, sizeof(ux_app_call_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_call_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_call_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_call_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_PM136
    g_call_switch.is_open = audio_get_app_call_increase_check();
#endif

    memcpy(ux_app_module_data->module_data, &g_call_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_call_switch state:%d\n",g_call_switch.is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置通话人声增强
#define CALL_CANNOT_SET  (0x0d)
void ux_app_module_handle_set_call_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_call_switch module_data is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_call_switch_t *call_switch = (ux_app_call_switch_t *)params;
    memset(&g_call_switch, 0, sizeof(ux_app_call_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_call_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_call_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_call_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t is_open = 0;
    APP_LOG_DBG(0, "user call_active:%d, pc_call_acvive:%d\n", app_user_btapp_get_call_status(), btapp_hfp_is_pc_call_active());
    if (app_user_btapp_get_call_status() || btapp_hfp_is_pc_call_active()) {
        is_open = audio_get_app_call_increase_check();
        g_call_switch.is_success = CALL_CANNOT_SET;
    } else {
        is_open = call_switch->is_open;
        g_call_switch.is_success = 0x01;
    }

#ifdef PRODUCT_PM136
    app_user_nv_set_audio_cfg(APP_CALL_INCREASE,&is_open,1);
    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_notify_call_switch);
    user_timer_ctrl_start(500, (uint32_t)ux_app_protocol_manager_notify_call_switch, 0, 0, 0);
#endif
    memcpy(ux_app_module_data->module_data, &g_call_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_call_switch set_state:%d\n",is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取AudioDo开关状态 AudioDo特属于Nothing app
void ux_app_module_handle_get_audiodo_sound_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 设置AudioDo开关状态 AudioDo特属于Nothing app
void ux_app_module_handle_set_audiodo_sound_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取AudioDo连接状态 AudioDo特属于Nothing app
void ux_app_module_handle_get_audiodo_sound_connected(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 设置AudioDo连接状态 AudioDo特属于Nothing app
void ux_app_module_handle_set_audiodo_sound_connected(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

//------------------- 降噪功能 -------------------
// 获取当前anc模式:降噪模式/透传模式  降噪等级：低/中/高/自适应/通勤/室内/户外等
void ux_app_module_handle_get_anc_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)params;
    memset(&g_anc_mode, 0, sizeof(ux_app_anc_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_anc_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // g_anc_mode.noise_mode = audio_anc_get_mode_to_app();//zhc todo 找不到原型暂时屏蔽
    g_anc_mode.noise_level = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, NULL, 0);
    memcpy(ux_app_module_data->module_data, &g_anc_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode noise_mode:%d noise_level:%d\n", (ux_app_noise_type_e)g_anc_mode.noise_mode, g_anc_mode.noise_level);
}

// 设置当前anc模式:降噪模式/透传模式  降噪等级：低/中/高/自适应/通勤/室内/户外等
void ux_app_module_handle_set_anc_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)params;
    memset(&g_anc_mode, 0, sizeof(ux_app_anc_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_anc_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_ANC_MODE_EVENT, params))
    {
        g_anc_mode.is_anc_mode_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_anc_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode validation failed\n");
        return;
    }

    // audio_anc_app_set_process((ux_app_noise_type_e)anc_mode->noise_mode);//zhc todo 找不到原型暂时屏蔽
    g_anc_mode.is_anc_mode_switch_success = true;
    memcpy(ux_app_module_data->module_data, &g_anc_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode noise_mode:%d noise_level:%d \n", (ux_app_noise_type_e)anc_mode->noise_mode, anc_mode->noise_level);
}

// 获取抗风噪开关状态
void ux_app_module_handle_get_wind_noise_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)params;
    memset(&g_wind_noise, 0, sizeof(ux_app_wind_noise_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_wind_noise_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // g_wind_noise.is_wind_noise = adapter_audio_wind_get_status();//zhc todo 需要audio提供空间接口
    memcpy(ux_app_module_data->module_data, &g_wind_noise, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch is_wind_noise:%d\n", g_wind_noise.is_wind_noise);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置抗风噪开关状态
void ux_app_module_handle_set_wind_noise_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)params;
    memset(&g_wind_noise, 0, sizeof(ux_app_wind_noise_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_wind_noise_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch need_set:%d cur_set:%d\n", wind_noise->is_wind_noise, adapter_audio_wind_get_status());//zhc todo 需要audio提供接口
    // if (wind_noise->is_wind_noise == adapter_audio_wind_get_status())//zhc todo 需要audio提供接口
    {
        g_wind_noise.is_switch_success = true;
        APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch is_wind_noise:%d is already set\n", wind_noise->is_wind_noise);
        return;
    }

    if (wind_noise->is_wind_noise)
    {
        // adapter_audio_wind_switch(true);//zhc todo 需要audio提供空间接口
        g_wind_noise.is_wind_noise = true;
        g_wind_noise.is_switch_success = true;
    }
    else
    {
        // adapter_audio_wind_switch(false);
        g_wind_noise.is_wind_noise = false;//zhc todo 需要audio提供空间接口
        g_wind_noise.is_switch_success = true;
    }

    memcpy(ux_app_module_data->module_data, &g_wind_noise, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch is_wind_noise:%d\n", wind_noise->is_wind_noise);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

//------------------- 连接相关 -------------------
// 获取耳机所有配对设备信息
void ux_app_module_handle_get_paired_device_list(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取双连接开关状态
void ux_app_module_handle_get_multipoint_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)params;
    memset(&g_multipoint_switch, 0, sizeof(ux_app_multipoint_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_multipoint_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_multipoint_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t current_max_links = app_ui_support_max_links();
    bool nv_is_multipoint = nv_userdata_get_connect_type();
    bool sdk_is_multipoint = (current_max_links > 1);

    g_multipoint_switch.is_multipoint = sdk_is_multipoint;
    memcpy(ux_app_module_data->module_data, &g_multipoint_switch, ux_app_module_data->len);

    if (nv_is_multipoint != sdk_is_multipoint)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_multipoint_switch sdk and nv not same \n");
    }

    APP_LOG_DBG(0, "ux_app_module_handle_get_multipoint_switch current_max_links:%d\n", current_max_links);
    APP_LOG_DBG(0, "ux_app_module_handle_get_multipoint_switch nv_is_multi:%d sdk_is_multi:%d\n", nv_is_multipoint, sdk_is_multipoint);
}

// 设置双连接开关状态
void ux_app_module_handle_set_multipoint_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)params;
    memset(&g_multipoint_switch, 0, sizeof(ux_app_multipoint_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_multipoint_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_MULTIPOINT_SWITCH_EVENT, params))
    {
        g_multipoint_switch.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_multipoint_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch validation failed\n");
        return;
    }

    // 获取当前支持的最大连接数
    uint8_t current_max_links = app_ui_support_max_links();
    bool is_currently_multipoint = (current_max_links > 1);

    APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch max_links:%d requested_mode:%d\n", current_max_links, multipoint_switch->is_multipoint);

    // 检查当前状态是否已经与请求状态相同
    if (is_currently_multipoint == multipoint_switch->is_multipoint)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch already in requested state\n");
        g_multipoint_switch.is_switch_success = true;
        g_multipoint_switch.is_multipoint = multipoint_switch->is_multipoint;
        memcpy(ux_app_module_data->module_data, &g_multipoint_switch, ux_app_module_data->len);
        return;
    }

    if (TWS_SLAVE_ROLE == bt_get_tws_role())
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch is slave role, do nothing\n");
    }
    else if (TWS_MASTER_ROLE == bt_get_tws_role() || TWS_UNKNOW_ROLE == bt_get_tws_role())
    {
        bool change_success = false;

        if (multipoint_switch->is_multipoint)
        {

#if defined(__SOUNDPEATS_APP_PROTOCOL__) // 打开双连接前要确保LDAC关闭
#ifdef A2DP_LDAC_ON

            uint8_t hires_codec_mode = HIRSE_CODE_AAC;
            hires_codec_mode = app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);

            if (hires_codec_mode == HIRSE_CODE_LDAC)
            {
                hires_codec_mode = HIRSE_CODE_AAC;
                app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
                audio_ldac_codec_switch(hires_codec_mode);
            }
#endif
#endif

            APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch master/unknown turn on\n");
            change_success = app_ui_change_support_max_links_ext(DOUBLE_POINT_MODE, &remote, 1); // 打开双连接，传入当前连接的设备地址作为保留设备
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch master/unknown turn off\n");
            change_success = app_ui_change_support_max_links_ext(SINGLE_POINT_MODE, &remote, 1); // 关闭双连接，传入当前连接的设备地址作为保留设备
        }

        APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch after max_links:%d change_success:%d\n", app_ui_support_max_links(), change_success);

        current_max_links = app_ui_support_max_links(); // 获取切换后的状态
        bool is_now_multipoint = (current_max_links > 1);

        if (is_now_multipoint == multipoint_switch->is_multipoint && change_success) // 检查状态是否真的改变
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch multipoint switch success\n");
            g_multipoint_switch.is_switch_success = true;
            g_multipoint_switch.is_multipoint = multipoint_switch->is_multipoint;

#if defined(__SOUNDPEATS_APP_PROTOCOL__) // 503-11项目关闭双连接后需要开启LDAC
#ifdef A2DP_LDAC_ON

            if (is_now_multipoint == false)
            {
                bool is_switch = false;
                app_user_nv_set_audio_cfg(APP_AUDIO_DYNAMIC_EQ, (uint8_t *)&is_switch, sizeof(is_switch));
                uint8_t hires_codec_mode = HIRSE_CODE_LDAC;
                app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
                audio_ldac_codec_switch(hires_codec_mode);
            }

#endif
#endif

            nv_userdata_set_connect_type(is_now_multipoint); // 保存设置到NV存储
            ux_user_sync_tws_data();                         // 同步设置到从耳
            // app_user_flash_refresh();                        // for test
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_multipoint_switch multipoint switch failed\n");
            g_multipoint_switch.is_switch_success = false;
        }
    }

    memcpy(ux_app_module_data->module_data, &g_multipoint_switch, ux_app_module_data->len);
}

// 获取当前连接的设备数量
void ux_app_module_handle_get_device_connected_count(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_connected_count module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_connection_state_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_connected_count: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_device_connection_state_t connection_state = {0};

    uint8_t connected_count = app_bt_count_connected_device(); // 获取当前已连接的设备数量
    uint8_t current_max_links = app_ui_support_max_links();    // 获取当前支持的最大连接数

    bool is_full = (connected_count >= current_max_links);
    connection_state.is_connected_full = is_full;
    connection_state.connected_count = connected_count;

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_connected_count max=%d connected=%d,is_full=%d\n", current_max_links, connected_count, is_full);
    memcpy(ux_app_module_data->module_data, &connection_state, ux_app_module_data->len);
}

// 设置耳机配对模式
void ux_app_module_handle_set_pairing_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_pairing_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_set_pairing_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_pairing_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_set_pairing_mode_t *set_pairing_mode = (ux_app_set_pairing_mode_t *)params;
    if (set_pairing_mode->is_pairing_mode)
    {
        if (bt_enter_bt_pair_is_allowed())
        {
            ux_bt_enter_bt_pair_event();
            g_set_pairing_mode.is_set_success = true;
            APP_LOG_DBG(0, "ux_app_module_handle_set_pairing_mode enter success\n");
        }
        else
        {
            if (bt_is_in_pairing_mode())//已处于配对状态再设置也返回true
            {
                g_set_pairing_mode.is_set_success = true;
                APP_LOG_DBG(0, "ux_app_module_handle_set_pairing_mode already in pairing mode\n");
            }
            else
            {
                g_set_pairing_mode.is_set_success = false;
                APP_LOG_DBG(0, "ux_app_module_handle_set_pairing_mode enter failed \n");
            }
        }
    }

    memcpy(ux_app_module_data->module_data, &g_set_pairing_mode, ux_app_module_data->len);
}

// 设置指定设备的连接状态
void ux_app_module_handle_set_device_connect_state(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state module_data is NULL\n");
        return;
    }

    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state params is NULL\n");
        return;
    }

    if (bt_get_tws_role() == TWS_SLAVE_ROLE)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state is slave role, do nothing\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_connect_state_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)params;
    g_device_connect_state.operation_type = device_connect_state->operation_type;
    memcpy(g_device_connect_state.mac_addr, device_connect_state->mac_addr, sizeof(g_device_connect_state.mac_addr));

    char device_name[32] = {0};
    uint8_t nameLen = 0;    
    bool is_all_zero_mac = true;
    g_device_connect_state.need_reply = false;

    for (int i = 0; i < 6; i++)
    {
        if (device_connect_state->mac_addr[i] != 0)
        {
            is_all_zero_mac = false;
            break;
        }
    }

    if (is_all_zero_mac)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state: Invalid MAC address (all zeros)\n");
        g_device_connect_state.is_operation_success = false;
        g_device_connect_state.state_type = UX_APP_STATETYPE_FAILED;
    }
    else
    {
        bt_bdaddr_t target_addr;
        memcpy(target_addr.address, device_connect_state->mac_addr, 6);
        app_ui_get_remote_name(&target_addr, device_name, &nameLen);
        bool ret = false;

        switch (device_connect_state->operation_type)
        {
            case UX_APP_DEVICE_CONNECT: // 连接蓝牙
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state connecting %02x:%02x:%02x:%02x:%02x:%02x\n",
                            target_addr.address[0], target_addr.address[1], target_addr.address[2],
                            target_addr.address[3], target_addr.address[4], target_addr.address[5]);

                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state connecting %s\n", device_name);

                g_device_connect_state.state_type = UX_APP_STATETYPE_IN_PROGRESS; // 即使设置也不会立即返回
                g_device_connect_state.need_reply = false;                        // 连接操作不立即回复

                // bes回连接口不允许在配对中发起 所以先停止配对
                if (bt_is_in_pairing_mode())
                {
                    app_ui_exit_pairing_mode(true);
                }

                ret = ux_app_protocol_manager_connect_mobile(&target_addr, 5);

                // 连接发起成功才启动12秒定时器
                if (ret)
                {
                    ux_app_protocol_manager_start_device_connect_timer(&target_addr, true);
                }
                break;

            case UX_APP_DEVICE_DISCONNECT: // 断开蓝牙
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state disconnecting %02x:%02x:%02x:%02x:%02x:%02x\n",
                            target_addr.address[0], target_addr.address[1], target_addr.address[2],
                            target_addr.address[3], target_addr.address[4], target_addr.address[5]);

                // 打印device_name
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state disconnecting %s\n", device_name);

                g_device_connect_state.state_type = UX_APP_STATETYPE_IN_PROGRESS;
                g_device_connect_state.need_reply = false; // 断连操作不立即回复
                ret = ux_app_protocol_manager_disconnect_mobile(&target_addr);

                // 断连发起成功才启动12秒定时器
                if (ret)
                {
                    ux_app_protocol_manager_start_device_connect_timer(&target_addr, false);
                }
                break;

            case UX_APP_DEVICE_DELETE: // 删除单个蓝牙设备
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state delete %02x:%02x:%02x:%02x:%02x:%02x\n",
                            target_addr.address[0], target_addr.address[1], target_addr.address[2],
                            target_addr.address[3], target_addr.address[4], target_addr.address[5]);

                // 打印device_name
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state delete %s\n", device_name);

                ux_app_protocol_manager_delete_device_record_by_mac(&target_addr.address[0]);
                g_device_connect_state.state_type = UX_APP_STATETYPE_SUCCESS;
                g_device_connect_state.need_reply = true; // 删除操作需要立即回复
                ret = true;
                break;

            case UX_APP_DEVICE_DELETE_ALL: // 删除全部蓝牙设备
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state delete all devices \n");
                ux_bt_clear_mobile_device_record();
                g_device_connect_state.state_type = UX_APP_STATETYPE_SUCCESS;
                g_device_connect_state.need_reply = true; // 删除全部操作需要立即回复
                ret = true;
                break;

            default:
                APP_LOG_DBG(0, "ux_app_module_handle_set_device_connect_state Unknown operation type: %d\n",
                            device_connect_state->operation_type);
                g_device_connect_state.state_type = UX_APP_STATETYPE_SUCCESS;
                g_device_connect_state.need_reply = true; // 未知操作需要立即回复
                ret = true;
                break;
        }

        g_device_connect_state.is_operation_success = ret;
    }

    memcpy(ux_app_module_data->module_data, &g_device_connect_state, ux_app_module_data->len);
}

// 获取耳机连接列表
void ux_app_module_handle_get_paired_list(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_paired_list_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_paired_list_t paired_list = {0};
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record();
    paired_list.total_count = (paired_dev_count > 8) ? 8 : paired_dev_count; // 根据协议最多返回8个设备

    APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: Found %d paired devices in nvrecord\n", paired_dev_count);

    int mobile_record_cnt = 0;
    uint8_t connected = 0;
    uint8_t nameLen = 0;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    char paired_device_name[32] = {0};
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;

    for (int i = 0; i < 8 && mobile_record_cnt < paired_list.total_count; i++) // nv record 最多8个设备
    {
        nv_record_enum_dev_records(i, &record);
        link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);

        if (link_type == MOBILE_LINK)
        {
            app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
            connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);
            curr_device = bt_adapter_get_connected_device_byaddr(&record.bdAddr);

            paired_list.device_list[mobile_record_cnt].index = mobile_record_cnt;
            paired_list.device_list[mobile_record_cnt].is_connected = connected;
            memcpy(paired_list.device_list[mobile_record_cnt].mac_addr, record.bdAddr.address, 6);
            paired_list.device_list[mobile_record_cnt].device_type = UX_APP_DEVICE_TYPE_DEFAULT; // 默认类型

            if (nameLen > 0)
            {
                uint8_t copy_len = (nameLen < sizeof(paired_list.device_list[mobile_record_cnt].device_name) - 1) ? nameLen : sizeof(paired_list.device_list[mobile_record_cnt].device_name) - 1;

                memcpy(paired_list.device_list[mobile_record_cnt].device_name, paired_device_name, copy_len);
                paired_list.device_list[mobile_record_cnt].device_name[copy_len] = '\0';
            }
            else
            {
                // 没有名称的设备，使用默认名称
                snprintf(paired_list.device_list[mobile_record_cnt].device_name,
                         sizeof(paired_list.device_list[mobile_record_cnt].device_name),
                         "Device_%02X%02X%02X",
                         record.bdAddr.address[3], record.bdAddr.address[4], record.bdAddr.address[5]);
            }

            APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: dev[%d] connected=%d %02x:%02x:%02x:%02x:%02x:%02x \n",
                        mobile_record_cnt, connected,
                        record.bdAddr.address[0], record.bdAddr.address[1], record.bdAddr.address[2],
                        record.bdAddr.address[3], record.bdAddr.address[4], record.bdAddr.address[5]);

            APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: dev[%d] name=%s\n", mobile_record_cnt, paired_device_name);

            if (curr_device != NULL)
            {
                APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: dev[%d] id=%d, acl_hdl=0x%04x\n",
                            mobile_record_cnt, curr_device->device_id, curr_device->acl_conn_hdl);
            }

            mobile_record_cnt++;
        }
    }

    paired_list.total_count = mobile_record_cnt;
#if defined(__SOUNDPEATS_APP_PROTOCOL__)
    //每次查询，就把当前发送的索引值清空
    paired_list.send_index = 0;
    memcpy(&g_paired_list, &paired_list, sizeof(ux_app_paired_list_t));
#endif
    APP_LOG_DBG(0, "ux_app_module_handle_get_paired_list: Total %d devices found\n", mobile_record_cnt);
    memcpy(ux_app_module_data->module_data, &paired_list, ux_app_module_data->len);
}

// 设置设备重启
void ux_app_module_handle_set_restart(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_restart module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_mac_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_restart: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    //重启
    ux_power_reset(APP_RESET);

    APP_LOG_DBG(0, "ux_app_module_handle_set_restart reset_success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

#if defined(__SOUNDPEATS_APP_PROTOCOL__) || defined(__NOTHING_APP_PROTOCOL__) 
// 获取禁用全部触摸开关状态
void ux_app_module_handle_get_disable_touch_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_disable_touch_switch, 0, sizeof(ux_app_disable_touch_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_disable_touch_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_disable_touch_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_disable_touch_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_protocol_manager_printf_user_key_info();

    const key_event gesture_types[] = {
        KEY_CLICK_EVENT,       // 单击
        KEY_DOUBLECLICK_EVENT, // 双击
        KEY_TRIPLECLICK_EVENT, //三击
        KEY_LONGPRESS_EVENT,   // 长按
    };

    uint8_t ear = LEFT_KEY;
    const uint8_t gesture_type_count = sizeof(gesture_types) / sizeof(gesture_types[0]);
    g_disable_touch_switch.is_disable_touch = true;
    //只要有按键都能响应，则禁用触摸没有开启
    for(uint8_t i = 0; i < gesture_type_count; i++){
        //左耳
        uint8_t rsp = NOT_RESPONDED;
        ear = LEFT_KEY;
        rsp = nv_userdata_get_key_rsp(ear, gesture_types[i]);
        if(rsp == RESPONDED){
            g_disable_touch_switch.is_disable_touch = false;
            break;
        }

        //右耳
        ear = RIGHT_KEY;
        rsp = nv_userdata_get_key_rsp(ear, gesture_types[i]);
        if(rsp == RESPONDED){
            g_disable_touch_switch.is_disable_touch = false;
            break;
        }
    }

    memcpy(ux_app_module_data->module_data, &g_disable_touch_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_disable_touch_switch is_disable_touch:%d\n", g_disable_touch_switch.is_disable_touch);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置禁用全部触摸开关状态
void ux_app_module_handle_set_disable_touch_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_disable_touch_switch_t *disable_touch_switch = (ux_app_disable_touch_switch_t *)params;
    memset(&g_disable_touch_switch, 0, sizeof(ux_app_disable_touch_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_disable_touch_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_disable_touch_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_disable_touch_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    //禁用触摸
    if (disable_touch_switch->is_disable_touch == true)
    {
        // 禁用
        user_key_set_key_rsp(LEFT_KEY,  KEY_CLICK_EVENT,        NOT_RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_DOUBLECLICK_EVENT,  NOT_RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_TRIPLECLICK_EVENT,  NOT_RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_LONGPRESS_EVENT,    NOT_RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_CLICK_EVENT,        NOT_RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_DOUBLECLICK_EVENT,  NOT_RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_TRIPLECLICK_EVENT,  NOT_RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_LONGPRESS_EVENT,    NOT_RESPONDED);
    }
    else if (disable_touch_switch->is_disable_touch == false)// 取消禁用
    {
        // 取消禁用
        user_key_set_key_rsp(LEFT_KEY,  KEY_CLICK_EVENT,        RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_DOUBLECLICK_EVENT,  RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_TRIPLECLICK_EVENT,  RESPONDED);
        user_key_set_key_rsp(LEFT_KEY,  KEY_LONGPRESS_EVENT,    RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_CLICK_EVENT,        RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_DOUBLECLICK_EVENT,  RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_TRIPLECLICK_EVENT,  RESPONDED);
        user_key_set_key_rsp(RIGHT_KEY, KEY_LONGPRESS_EVENT,    RESPONDED);
    }

    //同步数据到对耳
    ux_user_sync_tws_data();

    ux_app_protocol_manager_printf_user_key_info();

    g_disable_touch_switch.is_disable_touch_success = true;
    memcpy(ux_app_module_data->module_data, &g_disable_touch_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_disable_touch_switch is_disable_touch%d \n", disable_touch_switch->is_disable_touch);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}
#endif

// 查询入耳检测开关状态
void ux_app_module_handle_get_wear_check_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_wear_check_switch, 0, sizeof(ux_app_wear_check_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_wear_check_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wear_check_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_wear_check_switch.is_open = audio_get_app_wear_check();
    memcpy(ux_app_module_data->module_data, &g_wear_check_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_wear_check_switch is_open:%d\n", g_wear_check_switch.is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置入耳检测开关状态
void ux_app_module_handle_set_wear_check_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)params;
    memset(&g_wear_check_switch, 0, sizeof(ux_app_wear_check_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_wear_check_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wear_check_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // 增加防呆
    APP_LOG_DBG(0, "ux_app_module_handle_set_wear_check_switch need_set:%d cur_set:%d\n", wear_check_switch->is_open, audio_get_app_wear_check());
    if (wear_check_switch->is_open == audio_get_app_wear_check())
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wear_check_switch already set to %d\n", wear_check_switch->is_open);
        g_wear_check_switch.is_success = true;
        memcpy(ux_app_module_data->module_data, &g_wear_check_switch, ux_app_module_data->len);
        return;
    }

    uint8_t is_open = wear_check_switch->is_open;
    app_user_nv_set_audio_cfg(APP_AUDIO_CHECK_EAR, &is_open, 1);
    g_wear_check_switch.is_success = true;
    memcpy(ux_app_module_data->module_data, &g_wear_check_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_wear_check_switch is_open:%d\n", wear_check_switch->is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取排水提示音开关状态
void ux_app_module_handle_get_pumpwater_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_pumpWater_switch, 0, sizeof(ux_app_pumpWater_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_pumpwater_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_pumpWater_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_pumpwater_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#if defined(__SOUNDPEATS_APP_PROTOCOL__) // 503-11项目排水提示音开关查询
    g_pumpWater_switch.is_open = ux_tone_pumpWater_get();
#endif
    
    memcpy(ux_app_module_data->module_data, &g_pumpWater_switch, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_pumpwater_switch success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置排水提示音开关状态
void ux_app_module_handle_set_pumpwater_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_pumpWater_switch_t *pumpWater_switch = (ux_app_pumpWater_switch_t *)params;
    memset(&g_pumpWater_switch, 0, sizeof(ux_app_pumpWater_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_pumpwater_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_pumpWater_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_pumpwater_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#if defined(__SOUNDPEATS_APP_PROTOCOL__) // 503-11项目排水提示音开关设置
    ux_tone_pumpWater_ctrl(pumpWater_switch->is_open);
#endif

    g_wear_check_switch.is_success = true;
    memcpy(ux_app_module_data->module_data, &g_wear_check_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_pumpwater_switch is_open:%d\n", pumpWater_switch->is_open);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_tone_language(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_tone_language, 0, sizeof(ux_app_tone_language_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_tone_language module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_tone_language_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_tone_language: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_BO1165
     g_tone_language.type = app_user_nv_get_audio_cfg(APP_TONE_LANGUAGE,NULL,0);
#endif

    memcpy(ux_app_module_data->module_data, &g_tone_language, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_tone_language success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_tone_language(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_language params is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_tone_language_t *tone_language = (ux_app_tone_language_t *)params;
    memset(&g_tone_language, 0, sizeof(ux_app_tone_language_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_language module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_tone_language_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_language: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_BO1165
    uint8_t type = app_user_nv_get_audio_cfg(APP_TONE_LANGUAGE, NULL, 0);

    if (type != tone_language->type)
    {
        app_user_nv_set_audio_cfg(APP_TONE_LANGUAGE, &tone_language->type, 1);
    }
#endif

    g_tone_language.is_success = true;
    memcpy(ux_app_module_data->module_data, &g_tone_language, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_tone_language success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_tone_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_tone_level, 0, sizeof(ux_app_tone_level_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_tone_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_tone_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_tone_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_BO1165
    g_tone_level.level = app_user_nv_get_audio_cfg(APP_TONE_VOL, NULL, 0);
#endif

    memcpy(ux_app_module_data->module_data, &g_tone_level, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_tone_level success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_tone_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_level params is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_tone_level_t *tone_level = (ux_app_tone_level_t *)params;
    memset(&g_tone_level, 0, sizeof(ux_app_tone_level_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_level module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_tone_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_tone_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#ifdef PRODUCT_BO1165
    uint8_t level = app_user_nv_get_audio_cfg(APP_TONE_VOL, NULL, 0);

    if (level != tone_level->level)
    {
        app_user_nv_set_audio_cfg(APP_TONE_VOL, &tone_level->level, 1);
    }
#endif

    g_tone_level.is_success = true;
    memcpy(ux_app_module_data->module_data, &g_tone_level, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_tone_level success\n");
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_battery_saver_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_battery_saver_mode_t *battery_saver_mode = (ux_app_battery_saver_mode_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_saver_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_battery_saver_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_saver_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // todo:提供获取续航增强模式的接口
#ifdef PRODUCT_PM136
    g_battery_saver_mode.is_battery_saver_mode = audio_get_app_battery_saver_mode();
#endif
    memcpy(ux_app_module_data->module_data, &g_battery_saver_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_battery_saver_mode battery_saver_mode:%d\n", g_battery_saver_mode.is_battery_saver_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_battery_saver_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_battery_saver_mode_t *battery_saver_mode = (ux_app_battery_saver_mode_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_battery_saver_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_BATTERY_SAVER_MODE_EVENT, params))
    {
        g_battery_saver_mode.is_success = false;
        memcpy(ux_app_module_data->module_data, &g_battery_saver_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode validate failed\n");
        return;
    }

#if 0
    APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode need_set:%d cur_set:%d\n", battery_saver_mode->is_battery_saver_mode, audio_get_app_battery_saver_mode());
    if (battery_saver_mode->is_battery_saver_mode == audio_get_app_battery_saver_mode())
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode already set to %d\n", battery_saver_mode->is_battery_saver_mode);
        g_battery_saver_mode.is_success = true;
        memcpy(ux_app_module_data->module_data, &g_battery_saver_mode, ux_app_module_data->len);
        return;
    }
#endif

    if (battery_saver_mode->is_battery_saver_mode)
    {
        // todo:提供续航增强模式的接口
#ifdef PRODUCT_PM136
        audio_set_app_battery_saver_mode(true);
#endif
    }
    else
    {
        if (audio_a2dp_get_is_ldac_mode()) {
            return;
        }

        // todo:提供续航增强模式的接口
#ifdef PRODUCT_PM136
        audio_set_app_battery_saver_mode(false);
#endif
    }

    g_battery_saver_mode.is_battery_saver_mode = battery_saver_mode->is_battery_saver_mode;
    g_battery_saver_mode.is_success = true;

    memcpy(ux_app_module_data->module_data, &g_battery_saver_mode, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_battery_saver_mode battery_saver_mode:%d\n", battery_saver_mode->is_battery_saver_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置指定设备连接
void ux_app_module_handle_set_device_connect(bt_bdaddr_t remote, cmd_params * params, ux_app_module_data_t * ux_app_module_data)
{
}

// 获取经典蓝牙连接状态
void ux_app_module_handle_get_bt_state(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bt_state module_data is NULL\n");
        return;
    }

    ux_app_module_data_t tempData;

    memset(&tempData, 0, sizeof(tempData));
    // 复用模块
    ux_app_module_handle_get_device_mac(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_device_mac_t))
    {
        ux_app_module_data->len = sizeof(ux_app_device_mac_t);
        if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
        {
            APP_LOG_DBG(0, "ux_app_module_handle_get_bt_state: Data length (%d) exceeds module_data buffer size (%zu)\n",
                        ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
            return;
        }
        memcpy(ux_app_module_data->module_data, tempData.module_data, ux_app_module_data->len);
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bt_state: Get device mac failed\n");
    }
}

//------------------- 设备功能配置 -------------------
// 用于获取耳机特殊功能（可以被Disable的功能）的状态
void ux_app_module_handle_get_extra_feature_status(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 使能或者取消设备的特殊功能（可以被Disable的功能）
void ux_app_module_handle_set_extra_feature_status(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
// 获取指定按键当前对应的功能配置 单击/双击/三击/长按
void ux_app_module_handle_get_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    
    POSSIBLY_UNUSED ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    ux_app_protocol_manager_printf_user_key_info();

    uint8_t Operation = UX_APP_OPERATION_NONE;
    //有参数的条件下，根据请求参数获取单个按键对应的功能配置，否则查询所有按键的功能配置
    if (params != NULL && (custom_key->ear_configs[LEFT_KEY].gesture_count > 0 || custom_key->ear_configs[RIGHT_KEY].gesture_count > 0))
    {
        uint8_t gesture_temp = KEY_CLICK_EVENT;
        if (custom_key->ear_configs[LEFT_KEY].gesture_count > 0)
        {
            // 根据下发的单击/双击/三击/长按的值，获取当前左耳对应的功能
            gesture_temp = custom_key->ear_configs[LEFT_KEY].gesture_configs[0].gesture;
            Operation = nv_userdata_get_key_val(LEFT_KEY, (key_event)gesture_temp);
            g_custom_key.ear_configs[LEFT_KEY].gesture_configs[0].operation = ux_app_module_convert_from_extern_to_module_by_table(Operation,UX_APP_OPERATION_NONE,MODULE_MAP_TABLE_OPERATION);
            g_custom_key.ear_configs[LEFT_KEY].gesture_configs[0].gesture = (key_event)gesture_temp;
            g_custom_key.ear_configs[LEFT_KEY].gesture_count = 1;
        }

        if (custom_key->ear_configs[RIGHT_KEY].gesture_count > 0)
        {
            // 根据下发的单击/双击/三击/长按的值，获取当前右耳对应的功能
            gesture_temp = custom_key->ear_configs[RIGHT_KEY].gesture_configs[0].gesture;
            Operation = nv_userdata_get_key_val(RIGHT_KEY, (key_event)gesture_temp);
            g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[0].operation = ux_app_module_convert_from_extern_to_module_by_table(Operation,UX_APP_OPERATION_NONE,MODULE_MAP_TABLE_OPERATION);
            g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[0].gesture = (key_event)gesture_temp;
            g_custom_key.ear_configs[RIGHT_KEY].gesture_count = 1;
        }
        memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_get_button left_gesture:%d left_operation:%d\n", g_custom_key.ear_configs[LEFT_KEY].gesture_configs[0].gesture, g_custom_key.ear_configs[LEFT_KEY].gesture_configs[0].operation);
        APP_LOG_DBG(0, "ux_app_module_handle_get_button right_gesture:%d right_operation:%d\n", g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[0].gesture, g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[0].operation);
        APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
        return;
    }

    //下面是没有参数时默认查询所有按键的功能配置
    const key_event gesture_types[] = {
        KEY_DOUBLECLICK_EVENT, // 双击
        KEY_TRIPLECLICK_EVENT, //三击
    };

    const uint8_t gesture_types_size = sizeof(gesture_types) / sizeof(gesture_types[0]);

    //获取左耳按键对应的功能配置
    g_custom_key.ear_configs[LEFT_KEY].gesture_count = 0;
    for(int i = 0; i < gesture_types_size; i++){
        Operation = nv_userdata_get_key_val(LEFT_KEY,  gesture_types[i]);
        Operation = ux_app_module_convert_from_extern_to_module_by_table(Operation,UX_APP_OPERATION_NONE,MODULE_MAP_TABLE_OPERATION);
        g_custom_key.ear_configs[LEFT_KEY].gesture_configs[i].operation = Operation;
        g_custom_key.ear_configs[LEFT_KEY].gesture_configs[i].gesture = gesture_types[i];
        g_custom_key.ear_configs[LEFT_KEY].gesture_count++;
    }

    //获取右耳按键对应的功能配置
    g_custom_key.ear_configs[RIGHT_KEY].gesture_count = 0;
    for(int j = 0; j < gesture_types_size; j++){
        Operation = nv_userdata_get_key_val(RIGHT_KEY,  gesture_types[j]);
        Operation = ux_app_module_convert_from_extern_to_module_by_table(Operation,UX_APP_OPERATION_NONE,MODULE_MAP_TABLE_OPERATION);
        g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[j].operation = Operation;
        g_custom_key.ear_configs[RIGHT_KEY].gesture_configs[j].gesture = gesture_types[j];
        g_custom_key.ear_configs[RIGHT_KEY].gesture_count++;
    }

    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_button left_gesture_count:%d right_gesture_count:%d \n", 
        g_custom_key.ear_configs[LEFT_KEY].gesture_count, g_custom_key.ear_configs[RIGHT_KEY].gesture_count);
    
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}
#else

// 获取指定按键当前对应的功能配置 单击/双击/三击/长按
void ux_app_module_handle_get_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button_config module_data is NULL\n");
        return;
    }

    // 获取按键需要下发参数（单击/双击/三击/长按）
    if (params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button_config params is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // 根据下发的单击/双击/三击/长按的值，获取当前左耳对应的功能
    g_custom_key.ear_configs[LEFT_KEY].operation = (WearSdkKeyOperation)nv_userdata_get_key_val(LEFT_KEY, (key_event)custom_key->ear_configs[LEFT_KEY].gesture);
    g_custom_key.ear_configs[LEFT_KEY].gesture = (key_event)custom_key->ear_configs[LEFT_KEY].gesture;

    // 根据下发的单击/双击/三击/长按的值，获取当前右耳对应的功能
    g_custom_key.ear_configs[RIGHT_KEY].operation = (WearSdkKeyOperation)nv_userdata_get_key_val(RIGHT_KEY, (key_event)custom_key->ear_configs[RIGHT_KEY].gesture);
    g_custom_key.ear_configs[RIGHT_KEY].gesture = (key_event)custom_key->ear_configs[RIGHT_KEY].gesture;

    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_button left_gesture:%d left_operation:%d \n", g_custom_key.ear_configs[LEFT_KEY].gesture, g_custom_key.ear_configs[LEFT_KEY].operation);
    APP_LOG_DBG(0, "ux_app_module_handle_get_button right_gesture:%d right_operation:%d\n", g_custom_key.ear_configs[RIGHT_KEY].gesture, g_custom_key.ear_configs[RIGHT_KEY].operation);

    if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_CLICK_EVENT || custom_key->ear_configs[RIGHT_KEY].gesture == KEY_CLICK_EVENT)
    {
        ux_app_protocol_manager_printf_user_key_info();
    }

    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}
#endif

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
// 设置指定按键的功能配置 单击/双击/三击/长按
void ux_app_module_handle_set_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_BUTTON_EVENT, params))
    {
        g_custom_key.is_set_success = false;
        memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_button validate failed\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_module_handle_set_button before setting left_gesture_count=%d right_gesture_count=%d\n",
                custom_key->ear_configs[LEFT_KEY].gesture_count, custom_key->ear_configs[RIGHT_KEY].gesture_count);

    for (uint8_t i = 0; i < 2; i++) // i=0: 左耳, i=1: 右耳
    {
        uint8_t gesture_count = custom_key->ear_configs[i].gesture_count;
        if (gesture_count == 0)
            continue; // 没有按键设置跳过
        for (uint8_t j = 0; j < gesture_count; j++)
        {
            user_key_ear_type ear = (user_key_ear_type)i;
            key_event gesture = (key_event)custom_key->ear_configs[i].gesture_configs[j].gesture;
            uint8_t operation = custom_key->ear_configs[i].gesture_configs[j].operation;
            if (custom_key->is_reset == false)//重置按键不需要再走一次双向转换表
            {
                operation = ux_app_module_convert_from_module_to_extern_by_table(operation, WEARSDK_NONE, MODULE_MAP_TABLE_OPERATION);
            }

            // 检查operation是否为0xFF（255），如果是则保持该耳机的设置不变
            if (operation == 0xFF)
            {
                APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=0xFF keep setting", ear, gesture);
                continue;
            }

            if (gesture == KEY_CLICK_EVENT || gesture == KEY_DOUBLECLICK_EVENT || gesture == KEY_TRIPLECLICK_EVENT)
            {
                APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d click mode", ear, gesture, operation);
                user_key_set_click_mode(ear, gesture, operation);
            }
            else if (gesture == KEY_LONGPRESS_EVENT)
            {
                APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d long press mode", ear, gesture, operation);
                user_key_set_long_mode(ear, gesture, operation);
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d special mode", ear, gesture, operation);
                // user_key_set_special_mode(ear, gesture, operation);
            }
        }
    }

    g_custom_key.is_set_success = true;
    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);

    ux_app_protocol_manager_printf_user_key_info();
    // app_user_flash_refresh();//for test
}
#else

// 设置指定按键的功能配置 单击/双击/三击/长按
void ux_app_module_handle_set_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_BUTTON_EVENT, params))
    {
        g_custom_key.is_set_success = false;
        memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_button validate failed\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_module_handle_set_button before setting left_gesture=%d right_gesture=%d left_operation=%d right_operation=%d\n",
                custom_key->ear_configs[LEFT_KEY].gesture, custom_key->ear_configs[RIGHT_KEY].gesture,
                custom_key->ear_configs[LEFT_KEY].operation, custom_key->ear_configs[RIGHT_KEY].operation);

    for (uint8_t i = 0; i < 2; i++) // i=0: 左耳, i=1: 右耳
    {
        user_key_ear_type ear = (user_key_ear_type)i;
        key_event gesture = (key_event)custom_key->ear_configs[i].gesture;
        uint8_t operation = custom_key->ear_configs[i].operation;

        // 检查operation是否为0xFF（255），如果是则保持该耳机的设置不变
        if (operation == 0xFF)
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=0xFF keep setting", ear, gesture);
            continue;
        }

        if (gesture == KEY_CLICK_EVENT || gesture == KEY_DOUBLECLICK_EVENT || gesture == KEY_TRIPLECLICK_EVENT)
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d click mode", ear, gesture, operation);
            user_key_set_click_mode(ear, gesture, operation);
        }
        else if (gesture == KEY_LONGPRESS_EVENT)
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d long press mode", ear, gesture, operation);
            user_key_set_long_mode(ear, gesture, operation);
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_module_handle_set_button ear=%d gesture=%d operation=%d special mode", ear, gesture, operation);
            // user_key_set_special_mode(ear, gesture, operation);
        }
    }

    g_custom_key.ear_configs[LEFT_KEY].gesture = custom_key->ear_configs[LEFT_KEY].gesture;
    g_custom_key.ear_configs[RIGHT_KEY].gesture = custom_key->ear_configs[RIGHT_KEY].gesture;
    g_custom_key.is_set_success = true;
    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);

    ux_app_protocol_manager_printf_user_key_info();
    // app_user_flash_refresh();//for test
}
#endif

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
void ux_app_module_handle_set_reset_buttons(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    memset(custom_key, 0, sizeof(ux_app_custom_key_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_reset_buttons module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_reset_buttons: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    //按键默认值
    const uint8_t gesture_Operation_types[][2] = {
        {KEY_CLICK_EVENT,       WEARSDK_NONE},                  // 左单击,当前项目无功能
        {KEY_DOUBLECLICK_EVENT, WEARSDK_PLAY_PAUSE},            // 左双击  
        {KEY_TRIPLECLICK_EVENT, WEARSDK_BACK_SONG},             // 左三击 
        {KEY_LONGPRESS_EVENT,   WEARSDK_NONE},                  // 左长按,当前项目无功能
        {KEY_CLICK_EVENT,       WEARSDK_NONE},                  // 右单击,当前项目无功能
        {KEY_DOUBLECLICK_EVENT, WEARSDK_PLAY_PAUSE},            // 右双击
        {KEY_TRIPLECLICK_EVENT, WEARSDK_FORWARD_SONG},          // 右三击
        {KEY_LONGPRESS_EVENT,   WEARSDK_NONE},                  // 右长按,当前项目无功能
    };

    const uint8_t types_size = sizeof(gesture_Operation_types) / sizeof(gesture_Operation_types[0]);
    const uint8_t left_types_size = types_size / 2;//左耳按键默认设置个数
    custom_key->is_reset = true;

    APP_LOG_DBG(0, "ux_app_module_handle_set_reset_buttons type_size=:%d,left_type_size=:%d\n",types_size,left_types_size);

    //重置按键
    //获取左耳按键对应的功能配置
    custom_key->ear_configs[LEFT_KEY].gesture_count = 0;
    for(uint8_t i = 0; i < left_types_size; i++){
        custom_key->ear_configs[LEFT_KEY].gesture_configs[i].gesture = gesture_Operation_types[i][0];
        custom_key->ear_configs[LEFT_KEY].gesture_configs[i].operation = (WearSdkKeyOperation)gesture_Operation_types[i][1];
        custom_key->ear_configs[LEFT_KEY].gesture_count++;
    }

    //获取右耳按键对应的功能配置
    custom_key->ear_configs[RIGHT_KEY].gesture_count = 0;
    for(uint8_t j = left_types_size; j < types_size; j++){
        //操作和功能是按二维数组对应的，但每只耳朵配置的结构体数组索引是从0开始的
        custom_key->ear_configs[RIGHT_KEY].gesture_configs[j-left_types_size].gesture = gesture_Operation_types[j][0];
        custom_key->ear_configs[RIGHT_KEY].gesture_configs[j-left_types_size].operation = (WearSdkKeyOperation)gesture_Operation_types[j][1];
        custom_key->ear_configs[RIGHT_KEY].gesture_count++;
    }

    // 取消触摸禁用
    user_key_set_key_rsp(LEFT_KEY,  KEY_CLICK_EVENT,        RESPONDED);
    user_key_set_key_rsp(LEFT_KEY,  KEY_DOUBLECLICK_EVENT,  RESPONDED);
    user_key_set_key_rsp(LEFT_KEY,  KEY_TRIPLECLICK_EVENT,  RESPONDED);
    user_key_set_key_rsp(LEFT_KEY,  KEY_LONGPRESS_EVENT,    RESPONDED);
    user_key_set_key_rsp(RIGHT_KEY, KEY_CLICK_EVENT,        RESPONDED);
    user_key_set_key_rsp(RIGHT_KEY, KEY_DOUBLECLICK_EVENT,  RESPONDED);
    user_key_set_key_rsp(RIGHT_KEY, KEY_TRIPLECLICK_EVENT,  RESPONDED);
    user_key_set_key_rsp(RIGHT_KEY, KEY_LONGPRESS_EVENT,    RESPONDED);
    //同步数据到对耳
    ux_user_sync_tws_data();

    //把默认功能设置到按键中
    ux_app_module_handle_set_button(remote,params,ux_app_module_data);
    //获取按键设置结果,因为是返回查询所有按键值，params得清空
    memset(custom_key, 0, sizeof(ux_app_custom_key_t));
    ux_app_module_handle_get_button(remote,params, ux_app_module_data);
}
#endif

// 获取低延迟开关状态
void ux_app_module_handle_get_low_latency_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)params;
    memset(&g_low_latency_switch, 0, sizeof(ux_app_low_latency_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_low_latency_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_low_latency_switch.is_low_latency = audio_get_latency_mode();
    memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch is_low_latency:%d\n", g_low_latency_switch.is_low_latency);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置低延迟开关状态
void ux_app_module_handle_set_low_latency_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)params;
    memset(&g_low_latency_switch, 0, sizeof(ux_app_low_latency_switch_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_low_latency_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_LOW_LATENCY_SWITCH_EVENT, params))
    {
        g_low_latency_switch.is_low_latency_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch validate failed\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch need_set:%d cur_set:%d\n", low_latency_switch->is_low_latency, audio_get_latency_mode());
    if (low_latency_switch->is_low_latency == audio_get_latency_mode())
    {
        g_low_latency_switch.is_low_latency_switch_success = true;
        memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch is_low_latency:%d is already set\n", low_latency_switch->is_low_latency);
        return;
    }

    if (low_latency_switch->is_low_latency)
    {
        audio_set_app_latency_mode(true);
        g_low_latency_switch.is_low_latency = true;
        g_low_latency_switch.is_low_latency_switch_success = true;
    }
    else
    {
        audio_set_app_latency_mode(false);
        g_low_latency_switch.is_low_latency = false;
        g_low_latency_switch.is_low_latency_switch_success = true;
    }

    memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch is_low_latency = %d \n", low_latency_switch->is_low_latency);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

//------------------- 其他功能 -------------------
// 耳机查找功能 通过耳机播放响铃提示音查找
void ux_app_module_handle_set_find_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)params;
    memset(&g_find_earbuds, 0, sizeof(ux_app_find_earbuds_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_find_earbuds module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_find_earbuds_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_find_earbuds: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
    uint8_t ear_side = gsensor_side_local_get();

    if (find_earbuds->ear_side == UX_APP_EAR_SIDE_LEFT)
    {
        if (ear_side == CYWEE_SIDE_LEFT)
        {
            // 调用耳机查找功能接口
            ux_tone_sound_where_play(find_earbuds->is_start);
            ux_tone_update_find_ear_state(); // 更新状态
        }
        else if (ear_side == CYWEE_SIDE_RIGHT)
        {
            // 右耳对接收到左耳指令不作处理
        }
    }
    else if (find_earbuds->ear_side == UX_APP_EAR_SIDE_RIGHT)
    {
        if (ear_side == CYWEE_SIDE_LEFT)
        {
            // 左耳对接收到右耳指令不作处理
        }
        else if (ear_side == CYWEE_SIDE_RIGHT)
        {
            // 调用耳机查找功能接口
            ux_tone_sound_where_play(find_earbuds->is_start);
            ux_tone_update_find_ear_state(); // 更新状态
        }
    }
    else if (find_earbuds->ear_side == UX_APP_EAR_SIDE_BOTH)
    {
        // 调用耳机查找功能接口
        ux_tone_sound_where_play(find_earbuds->is_start);
        ux_tone_update_find_ear_state(); // 更新状态
    }

#else
    uint8_t ear_side = ux_get_ear_side();

    if (find_earbuds->ear_side == UX_APP_EAR_SIDE_LEFT)
    {
        if (ear_side == UX_EAR_SIDE_LEFT)
        {
            // 调用耳机查找功能接口
            ux_tone_sound_where_play(find_earbuds->is_start);
        }
        else if (ear_side == UX_EAR_SIDE_RIGHT)
        {
            // 右耳对接收到左耳指令不作处理
        }
    }
    else if (find_earbuds->ear_side == UX_APP_EAR_SIDE_RIGHT)
    {
        if (ear_side == UX_EAR_SIDE_LEFT)
        {
            // 左耳对接收到右耳指令不作处理
        }
        else if (ear_side == UX_EAR_SIDE_RIGHT)
        {
            // 调用耳机查找功能接口
            ux_tone_sound_where_play(find_earbuds->is_start);
        }
    }
    else if (find_earbuds->ear_side == UX_APP_EAR_SIDE_BOTH)
    {
        // 调用耳机查找功能接口
        ux_tone_sound_where_play(find_earbuds->is_start);
    }

#endif

    g_find_earbuds.is_set_success = true;
    memcpy(ux_app_module_data->module_data, &g_find_earbuds, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_set_find_earbuds ear_side:%d is_start:%d\n", find_earbuds->ear_side, find_earbuds->is_start);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
// 读取左耳响铃状态
void ux_app_module_handle_get_find_left_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_find_earbuds, 0, sizeof(ux_app_find_earbuds_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_find_left_earbuds module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_find_earbuds_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_find_left_earbuds: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if(TWS_MASTER_ROLE == bt_get_tws_role()) //主耳才在查询时更新状态
    {
        ux_tone_update_find_ear_state();//更新状态
        g_find_earbuds.is_left_start = app_user_get_find_left_status();
    }

    memcpy(ux_app_module_data->module_data, &g_find_earbuds, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_find_left_earbuds is_left_start:%d\n", g_find_earbuds.is_left_start);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置左耳响铃开关
void ux_app_module_handle_set_find_left_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    ux_app_module_handle_set_find_earbuds(remote,params,ux_app_module_data);
}

// 读取右耳响铃状态
void ux_app_module_handle_get_find_right_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    memset(&g_find_earbuds, 0, sizeof(ux_app_find_earbuds_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_find_right_earbuds module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_find_earbuds_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_find_right_earbuds: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if(TWS_MASTER_ROLE == bt_get_tws_role()) //主耳才在查询时更新状态
    {
        ux_tone_update_find_ear_state();//更新状态
        g_find_earbuds.is_right_start = app_user_get_find_right_status();
    }

    memcpy(ux_app_module_data->module_data, &g_find_earbuds, ux_app_module_data->len);
    APP_LOG_DBG(0, "ux_app_module_handle_get_find_right_earbuds is_right_start:%d\n", g_find_earbuds.is_right_start);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置右耳响铃开关
void ux_app_module_handle_set_find_right_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    ux_app_module_handle_set_find_earbuds(remote,params,ux_app_module_data);
}
#endif

// 设置耳道泄漏检测功能开关 开始/停止
void ux_app_module_handle_set_ear_leak_detect(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取睡眠模式开关状态
void ux_app_module_handle_get_sleep_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)params;
    // memset(&g_sleep_mode, 0, sizeof(ux_app_sleep_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_sleep_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_sleep_mode.music_index = 0x01; // 暂时写固定
    memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode is_sleep_mode:%d\n", g_sleep_mode.is_sleep_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 设置睡眠模式开关状态 倍思特定需求 app下发命令后耳机端切换到助模EQ
void ux_app_module_handle_set_sleep_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)params;
    // memset(&g_sleep_mode, 0, sizeof(ux_app_sleep_mode_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_sleep_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_SLEEP_MODE_EVENT, params))
    {
        g_sleep_mode.is_switch_success = false;
        memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode validate failed\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode need_set:%d cur_set:%d\n", sleep_mode->is_sleep_mode, g_sleep_mode.is_sleep_mode);
    if (sleep_mode->is_sleep_mode == g_sleep_mode.is_sleep_mode)
    {
        g_sleep_mode.is_switch_success = true;
        memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode is_sleep_mode:%d is already set\n", sleep_mode->is_sleep_mode);
        return;
    }

    if (sleep_mode->is_sleep_mode)
    {
        // 打开睡眠模式 todo 加载助眠EQ
        // app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &eq_mode->eq_mode, 1);
        // adapter_audio_update_eq_cfg();
        // audio_set_eq_mode_change(true);

        g_sleep_mode.is_sleep_mode = true;
        g_sleep_mode.is_switch_success = true;
    }
    else
    {
        // 关闭睡眠模式  Todo 切换回正常EQ模式
        g_sleep_mode.is_sleep_mode = false;
        g_sleep_mode.is_switch_success = true;
    }

    memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode is_sleep_mode:%d\n", sleep_mode->is_sleep_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 查询耳机是否支持恢复出厂功能
void ux_app_module_handle_get_factory_reset_support(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)params;
    memset(&g_factory_reset, 0, sizeof(ux_app_factory_reset_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_factory_reset_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    g_factory_reset.is_support = true;
    memcpy(ux_app_module_data->module_data, &g_factory_reset, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support is_support = %d \n", g_factory_reset.is_support);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 恢复出厂设置
void ux_app_module_handle_set_factory_reset(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)params;
    memset(&g_factory_reset, 0, sizeof(ux_app_factory_reset_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_factory_reset_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    if (!ux_app_module_validate(SET_FACTORY_RESET_EVENT, params))
    {
        g_factory_reset.is_reset_success = false;
        memcpy(ux_app_module_data->module_data, &g_factory_reset, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset validate failed\n");
        return;
    }

    g_factory_reset.is_reset_success = true;
    user_app_clear_reset();

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
    cmd_params button_params ={0};
    ux_app_module_data_t button_data = {0};
    ux_app_module_handle_set_reset_buttons(remote,&button_params,&button_data);//重置按钮

    if (false == audio_get_app_wear_check())//开启入耳检测
    {
        uint8_t is_open = true;
        app_user_nv_set_audio_cfg(APP_AUDIO_CHECK_EAR, &is_open, 1);
    }

    ux_tone_pumpWater_ctrl(false);//关闭排水提示音
    ux_tone_sound_where_play(false);//关闭查找耳机提示音

    uint8_t type = app_user_nv_get_audio_cfg(APP_TONE_LANGUAGE, NULL, 0);//初始化默认提示音类型

    if (type != UX_APP_TONE_TYPE_ENGLISH)
    {
        type = UX_APP_TONE_TYPE_ENGLISH;
        app_user_nv_set_audio_cfg(APP_TONE_LANGUAGE, &type, 1);
        ux_app_protocol_manager_notify_tone_language();//主动上报状态
    }
#endif

    memcpy(ux_app_module_data->module_data, &g_factory_reset, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset is_reset_success = %d \n", g_factory_reset.is_reset_success);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

//------------------- OTA升级相关 -------------------
// app下发固件 -> spp/gatt通道接收-> 协议解析 -> 调用BES ota升级流程
// 发送固件大小和版本号
void ux_app_module_handle_send_firmware_size_version(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version module_data is NULL\n");
        return;
    }

    // TWS是否连接 单耳不允许ota升级
    APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version is_tws_connected:%d \n", bts_tws_if_is_tws_link_connected());
    if (!bts_tws_if_is_tws_link_connected())
    {
        g_last_validate_result = VALIDATE_FAIL_TWS_NOT_CONNECTED;
        g_ota_info.is_success = false;
        g_ota_info.need_reply_app = true;
        g_ota_info.is_left_side = ota_info->is_left_side;
        size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
        ux_app_module_data->len = size_without_buffer;
        memcpy(ux_app_module_data->module_data, &g_ota_info, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version TWS not connected, need reply APP \n");
        return;
    }
#if 0
    // 检测到某只耳机电量低于20%时 停止发起ota升级
    APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version local battery level:%d \n", ux_get_battery_level_local());
    APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version peer battery level:%d \n", ux_get_battery_level_peer());

    if (ux_get_battery_level_local() <= 20 || ux_get_battery_level_peer() <= 20)
    {
        g_ota_info.is_success = false;
        memcpy(ux_app_module_data->module_data, &g_ota_info, ux_app_module_data->len);
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version battery low, can't start ota\n");

        g_ota_info.ota_status = OTA_STATUS_LOW_BATTERY;
        if (bt_get_tws_role() == TWS_MASTER_ROLE)
        {
            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
            APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version master notify slave low battery \n");
        }

        g_last_validate_result = VALIDATE_FAIL_LOW_BATTERY;
        return;
    }
#endif

    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_ota_timeout_handler);

    // 开始升级初始化ota相关环境
    memset(&g_ota_info, 0, sizeof(ux_app_ota_info_t));
    ux_app_protocol_manager_ota_reset_env();
    ux_app_common_queue_clear();
    // 启动ota升级流程
    if (ux_app_protocol_manager_ota_start(ota_info->file_total_size))
    {
        // ota_info->file_total_size 保存到全局变量
        g_ota_info.file_total_size = ota_info->file_total_size;
        g_ota_info.is_success = true;

        // 初始化OTA包队列和相关变量
        g_ota_info.last_processed_packet_h = 0;
        g_ota_info.last_processed_packet_l = 0;
        g_ota_info.is_ota_transfer = false;
        g_ota_info.ota_status = OTA_STATUS_START_SUCCESS;
        g_ota_info.need_reply_app = false; // OTA启动成功时 不立刻回复app改成延时回复 解决杂音问题

        if (bt_get_tws_role() == TWS_MASTER_ROLE)
        {
            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
            APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version master notify slave start success \n");
        }
#if defined(PRODUCT_PM136)
        user_timer_ctrl_stop((uint32_t)app_user_ota_pre_operation);
        user_timer_ctrl_start(800, (uint32_t)app_user_ota_pre_operation, 0, 0, 0);
#endif
        user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_notify_send_firmware_size_version);
        user_timer_ctrl_start(1800, (uint32_t)ux_app_protocol_manager_notify_send_firmware_size_version, 0, 0, 0);
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version ota start error\n");
        g_ota_info.is_success = false;
        g_ota_info.ota_status = OTA_STATUS_START_FAILED;
        g_ota_info.need_reply_app = true;

        if (bt_get_tws_role() == TWS_MASTER_ROLE)
        {
            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
            APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version master notify slave start failed \n");
        }
    }

    g_ota_info.is_left_side = ota_info->is_left_side;

    // 计算不包含ota_buffer的结构体大小
    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
    ux_app_module_data->len = size_without_buffer;

    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memcpy(ux_app_module_data->module_data, &g_ota_info, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version is_left_side:%d is_success:%d\n", g_ota_info.is_left_side, g_ota_info.is_success);
}

// 分包传输ota数据包
void ux_app_module_handle_firmware_transfer_progress(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress module_data is NULL\n");
        return;
    }

    POSSIBLY_UNUSED ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)params;
    static uint32_t total_received_bytes = 0;
    uint16_t current_packet_num = (ota_info->packet_num_h << 8) | ota_info->packet_num_l;
    uint16_t last_processed_num = (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l;

    // 检查当前包序号是否正确 对第一包的特殊处理 首包时 current_packet_num 应该为 0
    bool is_first_packet = (last_processed_num == 0 && !g_ota_info.is_ota_transfer);
    bool is_next_expected_packet = is_first_packet ? (current_packet_num == 0) : (current_packet_num == last_processed_num + 1);

    APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress current=%d last_processed=%d ", current_packet_num, last_processed_num);
    APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress is_first=%d is_next_expected=%d", is_first_packet, is_next_expected_packet);

    // 收到数据包时停止并重置OTA超时计时器
    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_ota_timeout_handler);

    if (g_ota_info.is_need_resend) // 检查是否需要重传
    {
        // 使用最后一个成功处理的包号请求重传
        g_ota_info.is_left_side = g_ota_info.last_is_left_side;
        g_ota_info.packet_num_h = g_ota_info.last_processed_packet_h;
        g_ota_info.packet_num_l = g_ota_info.last_processed_packet_l;

        g_ota_info.is_ota_transfer = true; // 请求重传 此变量要求置true is_transfer_success根据重传还是超时设定不同值
        g_ota_info.need_reply_app = true;
    }
    else if (!is_next_expected_packet) // 如果当前包不是期望的下一个包，也直接结束ota升级
    {
        if (is_first_packet)
        {
            APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress out-of-order current=%d, expected=0 (first packet)",
                        current_packet_num);
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress out-of-order current=%d, expected=%d", current_packet_num, last_processed_num + 1);
        }

        // 收到乱序包 结束ota升级
        g_ota_info.is_left_side = g_ota_info.last_is_left_side;
        g_ota_info.packet_num_h = g_ota_info.last_processed_packet_h;
        g_ota_info.packet_num_l = g_ota_info.last_processed_packet_l;

        g_ota_info.is_ota_transfer = false;
        g_ota_info.is_transfer_success = false; // 结束ota升级
        g_ota_info.need_reply_app = true;
        g_ota_info.ota_status = OTA_STATUS_PACKET_DISORDER; // 主耳入盒因为重置了ota环境 last_processed_num被重置为0 所以这里以乱序状态结束

        if (bt_get_tws_role() == TWS_MASTER_ROLE)
        {
            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
            APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress master notify slave packet disorder \n");
        }
    }
    else
    {
#if 0 // 调试使用
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress received data (%d bytes):", ota_info->ota_buffer.len);
        for (uint32_t offset = 0; offset < ota_info->ota_buffer.len; offset += 16)
        {
            uint32_t line_size = ((offset + 16) <= ota_info->ota_buffer.len) ? 16 : (ota_info->ota_buffer.len - offset);
            APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
            APP_LOG_DUMP(&ota_info->ota_buffer.data[offset], line_size);
        }
#endif

        if (ux_app_protocol_manager_ota_data(ota_info->ota_buffer.data, ota_info->ota_buffer.len))
        {
            // 保存最后一次成功的标识 更新最后处理的包序号
            g_ota_info.last_is_left_side = ota_info->is_left_side;
            g_ota_info.last_processed_packet_h = ota_info->packet_num_h;
            g_ota_info.last_processed_packet_l = ota_info->packet_num_l;

            // 更新其他信息
            g_ota_info.is_left_side = ota_info->is_left_side;
            g_ota_info.packet_num_h = ota_info->packet_num_h;
            g_ota_info.packet_num_l = ota_info->packet_num_l;

            g_ota_info.is_ota_transfer = true;
            g_ota_info.is_transfer_success = true;
            g_ota_info.need_reply_app = false; // 正常处理包不需要回复

            // 更新已接收数据大小
            total_received_bytes += ota_info->ota_buffer.len;
            APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress success packet:%d total received:%d/%d", current_packet_num, total_received_bytes, g_ota_info.file_total_size);

            // 全部数据接收完成
            if (total_received_bytes >= g_ota_info.file_total_size)
            {
                APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress finish All received (%d bytes)", total_received_bytes);
                g_ota_info.is_ota_transfer = false;
                total_received_bytes = 0;
            }

            // 主耳数据处理成功，则同步给从耳
            memcpy(g_ota_info.ota_buffer.data, ota_info->ota_buffer.data, ota_info->ota_buffer.len);
            g_ota_info.ota_buffer.len = ota_info->ota_buffer.len;
            g_ota_info.ota_status = OTA_STATUS_DATA_PROCESS_SUCCESS;

            if (bt_get_tws_role() == TWS_MASTER_ROLE)
            {
                app_ibrt_ota_data_send((uint8_t *)&g_ota_info, sizeof(ux_app_ota_info_t));
                APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress master notify slave process success \n");
            }
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress process failed for packet:%d", current_packet_num);

            // ota处理失败 返回失败值 终止升级
            g_ota_info.is_left_side = g_ota_info.last_is_left_side;
            g_ota_info.packet_num_h = g_ota_info.last_processed_packet_h;
            g_ota_info.packet_num_l = g_ota_info.last_processed_packet_l;

            g_ota_info.is_ota_transfer = false;
            g_ota_info.is_transfer_success = false; // 结束ota升级
            g_ota_info.need_reply_app = true;
            g_ota_info.ota_status = OTA_STATUS_DATA_PROCESS_FAILED;

            if (bt_get_tws_role() == TWS_MASTER_ROLE)
            {
                size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
                APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress master notify slave process failed \n");
            }
        }
    }

    // 只有在OTA传输状态为true且尚未完成传输时，才启动超时定时器
    if (g_ota_info.is_ota_transfer && total_received_bytes < g_ota_info.file_total_size)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress Starting OTA timeout timer (%d ms)", OTA_TRANSMIT_TIMEOUT);
        user_timer_ctrl_start((uint32_t)OTA_TRANSMIT_TIMEOUT, (uint32_t)ux_app_protocol_manager_ota_timeout_handler, 0, 0, 0);
    }

    // 计算不包含ota_buffer的结构体大小
    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
    ux_app_module_data->len = size_without_buffer;

    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_progress Data length exceeds buffer size: %d > %zu", ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memcpy(ux_app_module_data->module_data, &g_ota_info, ux_app_module_data->len);
}

// ota数据包传输完成
void ux_app_module_handle_firmware_transfer_finish(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)params;

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_finish module_data is NULL\n");
        return;
    }

    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_ota_timeout_handler);
    bool is_master = (bt_get_tws_role() == TWS_MASTER_ROLE);

    if (!is_master)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_finish Slave should not receive this event\n");
        return;
    }

    g_ota_info.ota_status = OTA_STATUS_WAITING_SLAVE_VERIFY;
    g_ota_info.is_success = false;
    g_ota_info.need_reply_app = false; // 不需要立即回复APP

    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
    memcpy(ux_app_module_data->module_data, &g_ota_info, size_without_buffer);
    ux_app_module_data->len = size_without_buffer;

    APP_LOG_DBG(0, "ux_app_module_handle_firmware_transfer_finish Master waiting for slave verify \n");
}

//------------------- 基础设备信息 -------------------
// 获取当前协议版本
void ux_app_module_handle_get_protocol_version(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取耳机软件版本号
void ux_app_module_handle_get_device_version(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_device_version_t *device_version = (ux_app_device_version_t *)params;
    memset(&g_device_version, 0, sizeof(ux_app_device_version_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_version module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_version_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_version: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    uint8_t fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3;
    bt_get_system_info(&fw_rev_0, &fw_rev_1, &fw_rev_2, &fw_rev_3);

    g_device_version.version[0] = fw_rev_0;
    g_device_version.version[1] = fw_rev_1;
    g_device_version.version[2] = fw_rev_2;
    g_device_version.version[3] = fw_rev_3;

    // +'0'转换成字符 后续打印
    fw_rev_0 = fw_rev_0 + '0';
    fw_rev_1 = fw_rev_1 + '0';
    fw_rev_2 = fw_rev_2 + '0';
    fw_rev_3 = fw_rev_3 + '0';

    int ret = ux_app_protocol_manager_get_build_date(g_device_version.build_date, sizeof(g_device_version.build_date));
    if (ret != 0)
    {
        // 获取失败时设置为空字符串
        g_device_version.build_date[0] = '\0';
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_version failed to get build date\n");
    }

    memcpy(ux_app_module_data->module_data, &g_device_version, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_version version:%c%c%c%c\n", fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
    APP_LOG_DBG(0, "ux_app_module_handle_get_device_version build_date: %s\n", g_device_version.build_date);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 读取设备的配置信息
void ux_app_module_handle_get_device_config(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取设备状态
void ux_app_module_handle_get_device_status(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取设备名称
void ux_app_module_handle_get_device_name(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取蓝牙设备的Model id
void ux_app_module_handle_get_device_model_id(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
}

// 获取蓝牙设备的颜色id
void ux_app_module_handle_get_device_color_id(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    POSSIBLY_UNUSED ux_app_device_color_id_t *device_color_id = (ux_app_device_color_id_t *)params;
    memset(&g_device_color_id, 0, sizeof(ux_app_device_color_id_t));

    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_color_id module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_color_id_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_color_id: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    // 读取颜色ID
    uint8_t color_id = EAR_COLOR_BLACK; // 默认黑色
    uint8_t nv_color_id = at_ear_color_read_to_flash();

    if (nv_color_id != ERA_COLOR_INVALID && nv_color_id != 0xFF)
    {
        color_id = nv_color_id;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_color_id new falsh has not write \n");
    }

    g_device_color_id.color_id = ux_app_module_convert_from_extern_to_module_by_table(color_id,UX_APP_EAR_COLOR_BLACK,MODULE_MAP_TABLE_EAR_COLOR);
    memcpy(ux_app_module_data->module_data, &g_device_color_id, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_color_id color_id:%d nv_color_id:%d\n", g_device_color_id.color_id, nv_color_id);
}

// 获取耳机mac地址
void ux_app_module_handle_get_device_mac(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac module_data is NULL\n");
        return;
    }

    ux_app_module_data->len = sizeof(ux_app_device_mac_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }

    memset(&g_device_mac, 0, sizeof(ux_app_device_mac_t));
    uint8_t local_ear_mac[6] = {0};
    uint8_t peer_ear_mac[6] = {0};

#ifndef USER_STEREO_CFG
    uint8_t ear_side = ux_get_ear_side();
    ux_bt_get_bt_mac_addr(local_ear_mac);
    // ux_bt_get_peer_mac_address(peer_ear_mac);//该接口拿到的对耳地址错误
    memcpy(peer_ear_mac, nv_record_get_ibrt_peer_addr(), sizeof(peer_ear_mac));

    if (ear_side == UX_EAR_SIDE_LEFT)
    {
        memcpy(g_device_mac.left_ear_mac, local_ear_mac, sizeof(local_ear_mac));
        memcpy(g_device_mac.right_ear_mac, peer_ear_mac, sizeof(peer_ear_mac));
        g_device_mac.is_right_side = false;
    }
    else if (ear_side == UX_EAR_SIDE_RIGHT)
    {
        memcpy(g_device_mac.left_ear_mac, peer_ear_mac, sizeof(peer_ear_mac));
        memcpy(g_device_mac.right_ear_mac, local_ear_mac, sizeof(local_ear_mac));
        g_device_mac.is_right_side = true;
    }
#else
    ux_bt_get_bt_mac_addr(local_ear_mac);
    memcpy(g_device_mac.left_ear_mac, local_ear_mac, sizeof(local_ear_mac));
    memcpy(g_device_mac.right_ear_mac, peer_ear_mac, sizeof(peer_ear_mac));
    g_device_mac.is_right_side = false;
#endif

    if (bt_get_bt_connect_status())
    {
        g_device_mac.is_bt_connected = true;
    }
    else
    {
        g_device_mac.is_bt_connected = false;
    }

    memcpy(ux_app_module_data->module_data, &g_device_mac, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac L_mac:%02x:%02x:%02x:%02x:%02x:%02x",
                g_device_mac.left_ear_mac[0], g_device_mac.left_ear_mac[1], g_device_mac.left_ear_mac[2],
                g_device_mac.left_ear_mac[3], g_device_mac.left_ear_mac[4], g_device_mac.left_ear_mac[5]);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac R_mac:%02x:%02x:%02x:%02x:%02x:%02x\n",
                g_device_mac.right_ear_mac[0], g_device_mac.right_ear_mac[1], g_device_mac.right_ear_mac[2],
                g_device_mac.right_ear_mac[3], g_device_mac.right_ear_mac[4], g_device_mac.right_ear_mac[5]);

    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 获取耳机支持的所有功能
void ux_app_module_handle_get_all_features(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features module_data is NULL\n");
        return;
    }

    memset(&g_all_features, 0, sizeof(g_all_features));
    ux_app_module_data_t tempData;

    // 注意按键获取需要传入params为非NULL block数量不要超过MAX_BLOCK_COUNT
    // block 0 电量
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_battery_level(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_module_battery_level_t))
    {
        memcpy(&g_all_features.battery_level, tempData.module_data, sizeof(ux_app_module_battery_level_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get battery level data length error\n");
    }

    // block 1 空间音频
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_spatial_sound(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_spatial_sound_switch_t))
    {
        memcpy(&g_all_features.spatial_sound, tempData.module_data, sizeof(ux_app_spatial_sound_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get spatial sound data length error\n");
    }

    // block 2 EQ模式
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_eq_mode(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_eq_mode_t))
    {
        memcpy(&g_all_features.eq_mode, tempData.module_data, sizeof(ux_app_eq_mode_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get EQ mode data length error\n");
    }

    // block 3 低延时开关
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_low_latency_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_low_latency_switch_t))
    {
        memcpy(&g_all_features.low_latency_switch, tempData.module_data, sizeof(ux_app_low_latency_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get low latency switch data length error\n");
    }

    // block 4 耳机版本号
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_device_version(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_device_version_t))
    {
        memcpy(&g_all_features.device_version, tempData.module_data, sizeof(ux_app_device_version_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get device version data length error\n");
    }

    // block 5 是否支持恢复出厂
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_factory_reset_support(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_factory_reset_t))
    {
        memcpy(&g_all_features.factory_reset, tempData.module_data, sizeof(ux_app_factory_reset_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get factory reset support data length error\n");
    }

    // block 6 LDAC开关状态
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_ldac_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_ldac_switch_t))
    {
        memcpy(&g_all_features.ldac_switch, tempData.module_data, sizeof(ux_app_ldac_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get LDAC switch data length error\n");
    }

    // block 7 动态音效状态
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_dynamic_sound(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_dynamic_sound_switch_t))
    {
        memcpy(&g_all_features.dynamic_sound, tempData.module_data, sizeof(ux_app_dynamic_sound_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get dynamic sound data length error\n");
    }

    // block 8 耳机颜色 
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_device_color_id(remote, NULL, &tempData);
    
    if (tempData.len == sizeof(ux_app_device_color_id_t))
    {
        memcpy(&g_all_features.device_color_id, tempData.module_data, sizeof(ux_app_device_color_id_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get device color id data length error\n");
    }

    // block 9 获取双连接开关状态
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_multipoint_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_multipoint_switch_t))
    {
        memcpy(&g_all_features.multipoint_switch, tempData.module_data, sizeof(ux_app_multipoint_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get multipoint switch data length error\n");
    }

    // block 10 入耳检测开关
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_wear_check_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_wear_check_switch_t))
    {
        memcpy(&g_all_features.wear_check_switch, tempData.module_data, sizeof(ux_app_wear_check_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get wear check switch data length error\n");
    }

    // block 11 续航增强模式
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_battery_saver_mode(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_battery_saver_mode_t))
    {
        memcpy(&g_all_features.battery_saver_mode, tempData.module_data, sizeof(ux_app_battery_saver_mode_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get battery saver mode data length error\n");
    }

    // block 12 通话人声增强模式
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_call_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_call_switch_t))
    {
        memcpy(&g_all_features.call_switch, tempData.module_data, sizeof(ux_app_call_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get call switch mode data length error\n");
    }

    ux_app_module_data->len = sizeof(g_all_features);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_all_features, ux_app_module_data->len);
}

ux_app_module_func_handle_t ux_app_module_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_module_handle_get_battery_level, GET_BATTERY_LEVEL_EVENT},             // 获取设备电量
    {ux_app_module_handle_get_left_battery_level, GET_LEFT_BATTERY_LEVEL_EVENT},   // 获取左耳电量
    {ux_app_module_handle_get_right_battery_level, GET_RIGHT_BATTERY_LEVEL_EVENT}, // 获取右耳电量
    {ux_app_module_handle_get_box_battery_level, GET_BOX_BATTERY_LEVEL_EVENT},     // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_module_handle_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取当前EQ模式
    {ux_app_module_handle_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式
#if defined(PRODUCT_BO1165)
    {ux_app_module_handle_get_dynamic_eq_switch, GET_DYNAMIC_EQ_SWITCH_EVENT}, // 获取动态EQ开关状态
    {ux_app_module_handle_set_dynamic_eq_switch, SET_DYNAMIC_EQ_SWITCH_EVENT}, // 设置动态EQ开关状态
#endif
#ifdef A2DP_LDAC_ON
    // 音频编码
    {ux_app_module_handle_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_module_handle_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态
#endif
    // 音效增强
    {ux_app_module_handle_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_module_handle_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
    {ux_app_module_handle_get_spatial_sound, GET_SPATIAL_SOUND_EVENT},         // 获取空间音效
    {ux_app_module_handle_set_spatial_sound, SET_SPATIAL_SOUND_EVENT},         // 设置空间音效
    {ux_app_module_handle_set_dolby_support, SET_DOLBY_SUPPORT_EVENT},         // 手机是否支持 Dolby音效
    {ux_app_module_handle_switch_spatial_sound, SWITCH_SPATIAL_SOUND_EVENT},   // 切换空间音效模式
#if !defined(PRODUCT_PM136)
    {ux_app_module_handle_get_dynamic_sound, GET_DYNAMIC_SOUND_EVENT}, // 获取动态音效状态
    {ux_app_module_handle_set_dynamic_sound, SET_DYNAMIC_SOUND_EVENT}, // 设置动态音效状态
#endif
    // 听力保护
    // {ux_app_module_handle_get_hearing_protection, GET_HEARING_PROTECTION_EVENT}, // 获取听力保护状态
    // {ux_app_module_handle_set_hearing_protection, SET_HEARING_PROTECTION_EVENT}, // 设置听力保护状态

    // 自适应开关
    {ux_app_module_handle_get_adaptive_switch, GET_ADAPTIVE_SWITCH_EVENT}, // 获取自适应开关状态 1
    {ux_app_module_handle_set_adaptive_switch, SET_ADAPTIVE_SWITCH_EVENT}, // 设置自适应开关状态

    // 通话人声增强
    {ux_app_module_handle_get_call_switch, GET_CALL_SWITCH_EVENT}, // 获取通话人声增强
    {ux_app_module_handle_set_call_switch, SET_CALL_SWITCH_EVENT}, // 设置通话人声增强

    //------------------- 降噪功能 -------------------
    // {ux_app_module_handle_get_anc_mode, GET_ANC_MODE_EVENT},                   // 获取ANC模式
    // {ux_app_module_handle_set_anc_mode, SET_ANC_MODE_EVENT},                   // 设置ANC模式
    // {ux_app_module_handle_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    // {ux_app_module_handle_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    {ux_app_module_handle_get_button, GET_BUTTON_EVENT}, // 获取按键事件
    {ux_app_module_handle_set_button, SET_BUTTON_EVENT}, // 设置按键事件
#if defined(__SOUNDPEATS_APP_PROTOCOL__)
    {ux_app_module_handle_set_reset_buttons, SET_RESET_BUTTONS_EVENT},               // 重置按键事件
    {ux_app_module_handle_get_disable_touch_switch, GET_DISABLE_TOUCH_SWITCH_EVENT}, // 获取[禁用全部触摸功能]开关状态
    {ux_app_module_handle_set_disable_touch_switch, SET_DISABLE_TOUCH_SWITCH_EVENT}, // 设置[禁用全部触摸功能]开关状态
#endif
    {ux_app_module_handle_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_module_handle_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置
    {ux_app_module_handle_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},       // 获取低延时开关状态
    {ux_app_module_handle_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},       // 设置低延时开关状态
    {ux_app_module_handle_set_find_earbuds, SET_FIND_EARBUDS_EVENT},                   // 设置查找耳机

#if defined(__SOUNDPEATS_APP_PROTOCOL__)
    {ux_app_module_handle_get_find_left_earbuds, GET_FIND_LEFT_EARBUDS_EVENT},   // 获取左耳机响铃状态
    {ux_app_module_handle_set_find_left_earbuds, SET_FIND_LEFT_EARBUDS_EVENT},   // 设置左耳机响铃开关
    {ux_app_module_handle_get_find_right_earbuds, GET_FIND_RIGHT_EARBUDS_EVENT}, // 获取右耳机响铃状态
    {ux_app_module_handle_set_find_right_earbuds, SET_FIND_RIGHT_EARBUDS_EVENT}, // 设置右耳机响铃开关
#endif

    {ux_app_module_handle_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},           // 获取双连接开关状态
    {ux_app_module_handle_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},           // 设置双连接开关状态
    {ux_app_module_handle_get_device_connected_count, GET_DEVICE_CONNECTED_COUNT_EVENT}, // 查询耳机已连接设备数量
    {ux_app_module_handle_set_pairing_mode, SET_PAIRING_MODE_EVENT},                     // 设置耳机配对模式
    {ux_app_module_handle_set_device_connect_state, SET_DEVICE_CONNECT_STATE_EVENT},     // 设置指定设备的连接状态
    {ux_app_module_handle_get_paired_list, GET_PAIRED_LIST_EVENT},                       // 获取耳机连接列表

    {ux_app_module_handle_set_restart, SET_RESTART_EVENT},                     // 设置重启
    {ux_app_module_handle_get_wear_check_switch, GET_WEAR_CHECK_SWITCH_EVENT}, // 获取入耳检测开关状态
    {ux_app_module_handle_set_wear_check_switch, SET_WEAR_CHECK_SWITCH_EVENT}, // 设置入耳检测开关
    {ux_app_module_handle_get_pumpwater_switch, GET_PUMPWATER_SWITCH_EVENT},   // 获取排水提示音开关状态
    {ux_app_module_handle_set_pumpwater_switch, SET_PUMPWATER_SWITCH_EVENT},   // 设置排水提示音开关状态
    {ux_app_module_handle_get_tone_language, GET_TONE_LANGUAGE_EVENT},         // 获取提示音语言 
    {ux_app_module_handle_set_tone_language, SET_TONE_LANGUAGE_EVENT},         // 设置提示音语言 
    {ux_app_module_handle_get_tone_level, GET_TONE_LEVEL_EVENT},               // 获取提示音音量大小 
    {ux_app_module_handle_set_tone_level, SET_TONE_LEVEL_EVENT},               // 设置提示音音量大小 

    {ux_app_module_handle_get_battery_saver_mode, GET_BATTERY_SAVER_MODE_EVENT}, // 获取续航增强模式
    {ux_app_module_handle_set_battery_saver_mode, SET_BATTERY_SAVER_MODE_EVENT}, // 设置续航增强模式

    //------------------- 助眠功能 -------------------
    // {ux_app_module_handle_get_sleep_mode, GET_SLEEP_MODE_EVENT}, // 获取助眠模式
    // {ux_app_module_handle_set_sleep_mode, SET_SLEEP_MODE_EVENT}, // 设置助眠模式

    //------------------- OTA升级 -------------------
    {ux_app_module_handle_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_module_handle_firmware_transfer_progress, FIRMWARE_TRANSFER_PROGRESS_EVENT}, // 固件数据传输
    {ux_app_module_handle_firmware_transfer_finish, FIRMWARE_TRANSFER_FINISH_EVENT},     // 固件传输完成

    //------------------- 基础设备信息 -------------------
    {ux_app_module_handle_get_device_mac, GET_DEVICE_MAC_EVENT},           // 获取耳机地址
    {ux_app_module_handle_get_device_version, GET_DEVICE_VERSION_EVENT},   // 获取耳机版本号
    {ux_app_module_handle_get_bt_state, GET_BT_STATE_EVENT},               // 获取经典蓝牙状态
    {ux_app_module_handle_get_all_features, GET_ALL_FEATURES_EVENT},       // 查询耳机支持的所有功能
    {ux_app_module_handle_get_device_color_id, GET_DEVICE_COLOR_ID_EVENT}, // 获取耳机颜色
};

const size_t ux_app_module_func_handle_size = sizeof(ux_app_module_func_handle) / sizeof(ux_app_module_func_handle_t);