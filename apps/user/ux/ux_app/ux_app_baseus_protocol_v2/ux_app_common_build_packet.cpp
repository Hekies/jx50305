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
#include "ux_main.h"
#include "bts_tws_if.h"
#include "app_at_flash.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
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
    return COMMON_EQ_MODE_DEFAULT;
}

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BATTERY_LEVEL_EVENT)
        {

            is_in_blocks = true;
            int index = 0;

            // 设置左耳电量
            if (battery_level->left_ear_battery == 0xFF)
            {
                pkt->blocks[i].value[index++] = 0x00;
            }
            else
            {
                pkt->blocks[i].value[index++] = battery_level->left_ear_battery;
            }
            pkt->blocks[i].value[index++] = 0x00; // 左耳标识

            // 设置右耳电量
            if (battery_level->right_ear_battery == 0xFF)
            {
                pkt->blocks[i].value[index++] = 0x00;
            }
            else
            {
                pkt->blocks[i].value[index++] = battery_level->right_ear_battery;
            }
            pkt->blocks[i].value[index++] = 0x01; // 右耳标识

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_battery_level block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_BATTERY_LEVEL_EVENT;

        if (battery_level->left_ear_battery == 0xFF)
        {
            pkt->blocks[0].value[index++] = 0x00;
        }
        else
        {
            pkt->blocks[0].value[index++] = battery_level->left_ear_battery;
        }
        pkt->blocks[0].value[index++] = 0x00; // 左耳标识

        if (battery_level->right_ear_battery == 0xFF)
        {
            pkt->blocks[0].value[index++] = 0x00;
        }
        else
        {
            pkt->blocks[0].value[index++] = battery_level->right_ear_battery;
        }
        pkt->blocks[0].value[index++] = 0x01; // 右耳标识

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_battery_level \n");
        // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_box_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_box_battery_level module_data is NULL\n");
        return;
    }

    ux_app_module_battery_level_t *battery_level = (ux_app_module_battery_level_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BOX_BATTERY_LEVEL_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = battery_level->box_battery;
            pkt->blocks[i].value[index++] = battery_level->box_charging;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_box_battery_level block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_BOX_BATTERY_LEVEL_EVENT;
        pkt->blocks[0].value[index++] = battery_level->box_battery;
        pkt->blocks[0].value[index++] = battery_level->box_charging;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_box_battery_level \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_EQ_MODE_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = (common_eq_mode_e)ux_app_common_build_convert_eq_mode_to_common_eq_mode((EQ_MODE_E)eq_mode->eq_mode);
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode common_eq_mode:%s \n", ux_app_parse_payload_convert_common_eq_mode_to_string((common_eq_mode_e)pkt->blocks[i].value[0]));
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_EQ_MODE_EVENT;
        pkt->blocks[0].value[index++] = (common_eq_mode_e)ux_app_common_build_convert_eq_mode_to_common_eq_mode((EQ_MODE_E)eq_mode->eq_mode);
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
        APP_LOG_DBG(0, "ux_app_common_build_get_eq_mode common_eq_mode:%s \n", ux_app_parse_payload_convert_common_eq_mode_to_string((common_eq_mode_e)pkt->blocks[0].value[0]));
    }
}

void ux_app_common_build_set_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode module_data is NULL\n");
        return;
    }

    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_EQ_MODE_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_LDAC_IS_ON:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_LDAC_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (eq_mode->is_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_eq_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    ux_app_protocol_manager_notify_eq_mode();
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
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_LDAC_SWITCH_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = ldac_switch->is_ldac;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_LDAC_SWITCH_EVENT;
        pkt->blocks[0].value[index++] = ldac_switch->is_ldac;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_ldac_switch \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_LDAC_SWITCH_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_TWS_NOT_CONNECTED:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_MONO_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (ldac_switch->is_ldac_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_ldac_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    // ux_app_protocol_manager_notify_ldac_switch();
}
#endif
void ux_app_common_build_get_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BASS_BOOST_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = bass_boost_switch->is_bass_boost;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_bass_boost_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_bass_boost_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_BASS_BOOST_SWITCH_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (bass_boost_switch->is_bass_boost_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_bass_boost_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包
    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_SPATIAL_SOUND_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = spatial_sound->spatial_sound_mode;
            pkt->blocks[i].value[index++] = app_user_get_last_dolby_mode();
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_SPATIAL_SOUND_EVENT;
        pkt->blocks[0].value[index++] = spatial_sound->spatial_sound_mode;
        pkt->blocks[0].value[index++] = app_user_get_last_dolby_mode();
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_spatial_sound \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_SPATIAL_SOUND_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_LDAC_IS_ON:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_LDAC_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (spatial_sound->is_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_spatial_sound block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    ux_app_protocol_manager_notify_spatial_sound();
}

void ux_app_common_build_get_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_dynamic_sound module_data is NULL\n");
        return;
    }

    ux_app_dynamic_sound_switch_t *dynamic_sound = (ux_app_dynamic_sound_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_DYNAMIC_SOUND_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            if (dynamic_sound->dynamic_sound_mode == 0x00)
            {
                pkt->blocks[i].value[index++] = COMMON_DYNAMIC_SOUND_NORMAL; // 正常模式
            }
            else if (dynamic_sound->dynamic_sound_mode == 0x01)
            {
                pkt->blocks[i].value[index++] = COMMON_DYNAMIC_SOUND_BASS_BOOST; // 低音增强
            }
            else if (dynamic_sound->dynamic_sound_mode == 0x02)
            {
                pkt->blocks[i].value[index++] = COMMON_DYNAMIC_SOUND_DYNAMICEQ; // 动态均衡
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_dynamic_sound block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_DYNAMIC_SOUND_EVENT;

        if (dynamic_sound->dynamic_sound_mode == 0x00)
        {
            pkt->blocks[0].value[index++] = COMMON_DYNAMIC_SOUND_NORMAL; // 正常模式
        }
        else if (dynamic_sound->dynamic_sound_mode == 0x01)
        {
            pkt->blocks[0].value[index++] = COMMON_DYNAMIC_SOUND_BASS_BOOST; // 低音增强
        }
        else if (dynamic_sound->dynamic_sound_mode == 0x02)
        {
            pkt->blocks[0].value[index++] = COMMON_DYNAMIC_SOUND_DYNAMICEQ; // 动态均衡
        }

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_dynamic_sound \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_dynamic_sound module_data is NULL\n");
        return;
    }

    ux_app_dynamic_sound_switch_t *dynamic_sound = (ux_app_dynamic_sound_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_DYNAMIC_SOUND_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (dynamic_sound->is_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_dynamic_sound block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    ux_app_protocol_manager_notify_dynamic_sound();
}

void ux_app_common_build_set_dolby_support(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_dolby_support module_data is NULL\n");
        return;
    }

    ux_app_dolby_support_t *dolby_support = (ux_app_dolby_support_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_DOLBY_SUPPORT_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = dolby_support->is_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_dolby_support block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_hearing_protection(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_hearing_protection module_data is NULL\n");
        return;
    }

    ux_app_hearing_protection_switch_t *hearing_protection = (ux_app_hearing_protection_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_HEARING_PROTECTION_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = hearing_protection->is_hearing_protection;

            if (hearing_protection->is_hearing_protection)
            {
                pkt->blocks[i].value[index++] = hearing_protection->level_state;
            }
            else
            {
                pkt->blocks[i].value[index++] = 0xFF; // 关闭状态level为0xFF
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_hearing_protection block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_hearing_protection(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_hearing_protection module_data is NULL\n");
        return;
    }

    ux_app_hearing_protection_switch_t *hearing_protection = (ux_app_hearing_protection_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_HEARING_PROTECTION_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = hearing_protection->is_switch_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_hearing_protection block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_adaptive_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_adaptive_switch module_data is NULL\n");
        return;
    }

    ux_app_adaptive_switch_t *adaptive_switch = (ux_app_adaptive_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_ADAPTIVE_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = adaptive_switch->is_open;
            is_in_blocks = true;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_adaptive_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_ADAPTIVE_SWITCH_EVENT;

        pkt->blocks[0].value[index++] = adaptive_switch->is_open;

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_adaptive_switch\n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_adaptive_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_adaptive_switch module_data is NULL\n");
        return;
    }

    ux_app_adaptive_switch_t *adaptive_switch = (ux_app_adaptive_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_ADAPTIVE_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = adaptive_switch->is_success;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_adaptive_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_call_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_call_switch module_data is NULL\n");
        return;
    }

    ux_app_call_switch_t *call_switch = (ux_app_call_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_CALL_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = call_switch->is_open;
            is_in_blocks = true;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_call_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_CALL_SWITCH_EVENT;

        pkt->blocks[0].value[index++] = call_switch->is_open;

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_CALL_switch\n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_call_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_call_switch module_data is NULL\n");
        return;
    }

    ux_app_call_switch_t *call_switch = (ux_app_call_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_CALL_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = call_switch->is_success;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_call_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_anc_switch module_data is NULL\n");
        return;
    }

    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_ANC_MODE_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            // noise mode
            if (anc_mode->noise_mode == UX_APP_NOISE_OFF)
            {
                pkt->blocks[i].value[index++] = 0x00;
            }
            else if (anc_mode->noise_mode >= UX_APP_NOISE_STRONG && anc_mode->noise_mode <= UX_APP_NOISE_ADAPT)
            {
                pkt->blocks[i].value[index++] = 0x01;
            }
            else if (anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
            {
                pkt->blocks[i].value[index++] = 0x02;
            }

            // noise_level
            if (anc_mode->noise_mode == UX_APP_NOISE_OFF || anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
            {
                pkt->blocks[i].value[index++] = 0xff; // 关闭模式和通透模式的降噪level为0xff
            }
            else
            {
                if (anc_mode->noise_mode == UX_APP_NOISE_STRONG)
                {
                    pkt->blocks[i].value[index++] = 106; // 深度 0x6a
                }
                else if (anc_mode->noise_mode == UX_APP_NOISE_NORMAL)
                {
                    pkt->blocks[i].value[index++] = 107; // 普通 0x6b
                }
                else if (anc_mode->noise_mode == UX_APP_NOISE_WEAK)
                {
                    pkt->blocks[i].value[index++] = 105; // 轻度 0x69
                }
                else if (anc_mode->noise_mode == UX_APP_NOISE_ADAPT)
                {
                    pkt->blocks[i].value[index++] = 104; // 自适应 0x68
                }
                // 目前anc level没有通勤、室内、户外、自定义
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_anc_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_ANC_MODE_EVENT;

        // noise mode
        if (anc_mode->noise_mode == UX_APP_NOISE_OFF)
        {
            pkt->blocks[0].value[index++] = 0x00;
        }
        else if (anc_mode->noise_mode >= UX_APP_NOISE_STRONG && anc_mode->noise_mode <= UX_APP_NOISE_ADAPT)
        {
            pkt->blocks[0].value[index++] = 0x01;
        }
        else if (anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
        {
            pkt->blocks[0].value[index++] = 0x02;
        }

        // noise_level
        if (anc_mode->noise_mode == UX_APP_NOISE_OFF || anc_mode->noise_mode == UX_APP_NOISE_THROUGH)
        {
            pkt->blocks[0].value[index++] = 0xff; // 关闭模式和通透模式的降噪level为0xff
        }
        else
        {
            if (anc_mode->noise_mode == UX_APP_NOISE_STRONG)
            {
                pkt->blocks[0].value[index++] = 106; // 深度 0x6a
            }
            else if (anc_mode->noise_mode == UX_APP_NOISE_NORMAL)
            {
                pkt->blocks[0].value[index++] = 107; // 普通 0x6b
            }
            else if (anc_mode->noise_mode == UX_APP_NOISE_WEAK)
            {
                pkt->blocks[0].value[index++] = 105; // 轻度 0x69
            }
            else if (anc_mode->noise_mode == UX_APP_NOISE_ADAPT)
            {
                pkt->blocks[0].value[index++] = 104; // 自适应 0x68
            }
        }

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_anc_switch \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_anc_switch module_data is NULL\n");
        return;
    }

    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_ANC_MODE_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (anc_mode->is_anc_mode_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_anc_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_WIND_NOISE_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = wind_noise->is_wind_noise;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_wind_noise_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_wind_noise_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_WIND_NOISE_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = wind_noise->is_switch_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_wind_noise_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BUTTON_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            // 获取按键 左右耳下发都是相同的event 所以直接取左耳或者右耳即可 返回payload 格式 1字节Event + 1字节左耳func + 1字节右耳func
            if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_DOUBLECLICK_EVENT)
            {
                pkt->blocks[i].value[index++] = COMMON_KEY_GESTURE_DOUBLE_CLICK;
            }
            else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_TRIPLECLICK_EVENT)
            {
                pkt->blocks[i].value[index++] = COMMON_KEY_GESTURE_TRIPLE_CLICK;
            }
            else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_LONGPRESS_EVENT)
            {
                pkt->blocks[i].value[index++] = COMMON_KEY_GESTURE_LONG_PRESS;
            }
            else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_CLICK_EVENT)
            {
                pkt->blocks[i].value[index++] = COMMON_KEY_GESTURE_SINGLE_CLICK;
            }

            pkt->blocks[i].value[index++] = ux_app_common_build_convert_wear_operation_to_key_operation((WearSdkKeyOperation)custom_key->ear_configs[LEFT_KEY].operation);
            pkt->blocks[i].value[index++] = ux_app_common_build_convert_wear_operation_to_key_operation((WearSdkKeyOperation)custom_key->ear_configs[RIGHT_KEY].operation);
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_button block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_BUTTON_EVENT;

        // 获取按键 左右耳下发都是相同的event 所以直接取左耳或者右耳即可 返回payload 格式 1字节Event + 1字节左耳func + 1字节右耳func
        if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_DOUBLECLICK_EVENT)
        {
            pkt->blocks[0].value[index++] = COMMON_KEY_GESTURE_DOUBLE_CLICK;
        }
        else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_TRIPLECLICK_EVENT)
        {
            pkt->blocks[0].value[index++] = COMMON_KEY_GESTURE_TRIPLE_CLICK;
        }
        else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_LONGPRESS_EVENT)
        {
            pkt->blocks[0].value[index++] = COMMON_KEY_GESTURE_LONG_PRESS;
        }
        else if (custom_key->ear_configs[LEFT_KEY].gesture == KEY_CLICK_EVENT)
        {
            pkt->blocks[0].value[index++] = COMMON_KEY_GESTURE_SINGLE_CLICK;
        }

        pkt->blocks[0].value[index++] = ux_app_common_build_convert_wear_operation_to_key_operation((WearSdkKeyOperation)custom_key->ear_configs[LEFT_KEY].operation);
        pkt->blocks[0].value[index++] = ux_app_common_build_convert_wear_operation_to_key_operation((WearSdkKeyOperation)custom_key->ear_configs[RIGHT_KEY].operation);
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_button \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_button module_data is NULL\n");
        return;
    }

    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_BUTTON_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (custom_key->is_set_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_button block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    key_event gesture = (key_event)custom_key->ear_configs[LEFT_KEY].gesture;
    APP_LOG_DBG(0, "ux_app_common_build_set_button notify button for gesture:%d\n", gesture);
    ux_app_protocol_manager_notify_button(gesture);
}

void ux_app_common_build_get_factory_reset_support(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_factory_reset_support module_data is NULL\n");
        return;
    }

    ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_FACTORY_RESET_SUPPORT_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = factory_reset->is_support;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_factory_reset_support block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_factory_reset(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset module_data is NULL\n");
        return;
    }

    ux_app_factory_reset_t *factory_reset = (ux_app_factory_reset_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_FACTORY_RESET_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_TWS_NOT_CONNECTED:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_MONO_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (factory_reset->is_reset_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = SET_FACTORY_RESET_EVENT;
        
        // 主动上报时直接使用成功值
        if (factory_reset->is_reset_success)
        {
            pkt->blocks[0].value[index++] = COMMON_RET_CODE_SUCCESS;
        }
        else
        {
            pkt->blocks[0].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
        }
        
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_SET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_set_factory_reset active notify\n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_LOW_LATENCY_SWITCH_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = low_latency_switch->is_low_latency;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_LOW_LATENCY_SWITCH_EVENT;

        pkt->blocks[0].value[index++] = low_latency_switch->is_low_latency;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_low_latency_switch \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch module_data is NULL\n");
        return;
    }

    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_LOW_LATENCY_SWITCH_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_LDAC_IS_ON:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_LDAC_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (low_latency_switch->is_low_latency_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_low_latency_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    // ux_app_protocol_manager_notify_low_latency_switch();
}

void ux_app_common_build_set_find_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_find_earbuds module_data is NULL\n");
        return;
    }

    ux_app_find_earbuds_t *find_earbuds = (ux_app_find_earbuds_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_FIND_EARBUDS_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = find_earbuds->is_set_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_find_earbuds block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_MULTIPOINT_SWITCH_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = multipoint_switch->is_multipoint;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_multipoint_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_MULTIPOINT_SWITCH_EVENT;

        pkt->blocks[0].value[index++] = multipoint_switch->is_multipoint;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_multipoint_switch \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_multipoint_switch module_data is NULL\n");
        return;
    }

    ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_MULTIPOINT_SWITCH_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_FAIL_TWS_NOT_CONNECTED:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_MONO_FAIL;
                    break;
                case VALIDATE_FAIL_LDAC_IS_ON:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_LDAC_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (multipoint_switch->is_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_multipoint_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    ux_app_protocol_manager_notify_multipoint_switch();
}

void ux_app_common_build_get_device_connected_count(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_connected_count module_data is NULL\n");
        return;
    }

    ux_app_device_connection_state_t *connection_state = (ux_app_device_connection_state_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_DEVICE_CONNECTED_COUNT_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = connection_state->is_connected_full ? 0x01 : 0x00; // 是否连接满了
            pkt->blocks[i].value[index++] = connection_state->connected_count;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_device_connected_count block_len=%d value_len=%d\n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_pairing_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_pairing_mode module_data is NULL\n");
        return;
    }

    ux_app_set_pairing_mode_t *pairing_mode = (ux_app_set_pairing_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_PAIRING_MODE_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = pairing_mode->is_set_success ? COMMON_RET_CODE_SUCCESS : COMMON_RET_CODE_NORMAL_FAIL;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_pairing_mode block_len=%d value_len=%d\n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_device_connect_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_device_connect_state module_data is NULL\n");
        return;
    }

    ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_DEVICE_CONNECT_STATE_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = device_connect_state->operation_type;

            for (int j = 0; j < 6; j++)
            {
                pkt->blocks[i].value[index++] = device_connect_state->mac_addr[j];
            }

            pkt->blocks[i].value[index++] = device_connect_state->state_type;
            pkt->blocks[i].value[index++] = device_connect_state->is_operation_success ? COMMON_RET_CODE_SUCCESS : COMMON_RET_CODE_NORMAL_FAIL;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_device_connect_state block_len=%d value_len=%d\n",
                        pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_paired_list(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_paired_list module_data is NULL\n");
        return;
    }

    ux_app_paired_list_t *paired_list = (ux_app_paired_list_t *)ux_app_module_data->module_data;
    pkt->block_count = 0;
    pkt->feature = FEATURE_VALUE;
    pkt->func_code = FUNC_CODE_GET;

    // 配地列表为空
    if (paired_list->total_count == 0)
    {
        pkt->block_count = 1;
        pkt->blocks[0].target = GET_PAIRED_LIST_EVENT;

        pkt->blocks[0].value_len = 0;
        pkt->blocks[0].block_len = 1; // 只包含target字段

        APP_LOG_DBG(0, "ux_app_common_build_get_paired_list: Empty list, block_len=%d\n", pkt->blocks[0].block_len);
        return;
    }

    // 为每个设备创建单独的数据块
    for (uint8_t i = 0; i < paired_list->total_count && i < MAX_BLOCK_COUNT; i++)
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_PAIRED_LIST_EVENT;

        int index = 0;
        uint8_t name_len = strlen(paired_list->device_list[i].device_name);
        uint8_t data_total_len = 12 + name_len; // 6字节基本数据 + 6字节MAC + name_len字节名称
        pkt->blocks[block_index].value[index++] = data_total_len;
        pkt->blocks[block_index].value[index++] = paired_list->total_count;                               // 连接列表总个数
        pkt->blocks[block_index].value[index++] = paired_list->device_list[i].index + 1;                  // 设备序号 从01开始计算
        pkt->blocks[block_index].value[index++] = paired_list->device_list[i].is_connected ? 0x01 : 0x00; // 连接状态
        pkt->blocks[block_index].value[index++] = paired_list->device_list[i].device_type;                // 主机类型

        for (int j = 0; j < 6; j++)
        {
            pkt->blocks[block_index].value[index++] = paired_list->device_list[i].mac_addr[j];
        }

        pkt->blocks[block_index].value[index++] = name_len;
        if (name_len > 0)
        {
            memcpy(&pkt->blocks[block_index].value[index], paired_list->device_list[i].device_name, name_len);
            index += name_len;
        }

        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_paired_list: Block[%d] block_len=%d, value_len=%d \n",
                    i, pkt->blocks[block_index].block_len, pkt->blocks[block_index].value_len);
    }

    APP_LOG_DBG(0, "ux_app_common_build_get_paired_list: Total %d blocks created\n", pkt->block_count);
}

void ux_app_common_build_get_wear_check_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_WEAR_CHECK_SWITCH_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = wear_check_switch->is_open ? 0x01 : 0x00; // 是否开启佩戴检测开关
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_wear_check_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_WEAR_CHECK_SWITCH_EVENT;

        pkt->blocks[0].value[index++] = wear_check_switch->is_open ? 0x01 : 0x00; // 是否开启佩戴检测开关
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_wear_check_switch \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_wear_check_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_wear_check_switch module_data is NULL\n");
        return;
    }

    ux_app_wear_check_switch_t *wear_check_switch = (ux_app_wear_check_switch_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_WEAR_CHECK_SWITCH_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = wear_check_switch->is_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_wear_check_switch block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    // ux_app_protocol_manager_notify_wear_check_switch();
}

void ux_app_common_build_get_battery_saver_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_battery_saver_mode module_data is NULL\n");
        return;
    }

    ux_app_battery_saver_mode_t *battery_saver_mode = (ux_app_battery_saver_mode_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BATTERY_SAVER_MODE_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = battery_saver_mode->is_battery_saver_mode;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_battery_saver_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_BATTERY_SAVER_MODE_EVENT;

        pkt->blocks[0].value[index++] = battery_saver_mode->is_battery_saver_mode;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_battery_saver_mode \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_set_battery_saver_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_battery_saver_mode module_data is NULL\n");
        return;
    }

    ux_app_battery_saver_mode_t *battery_saver_mode = (ux_app_battery_saver_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_BATTERY_SAVER_MODE_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
            case VALIDATE_FAIL_IN_MUSIC:
                pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                break;
            case VALIDATE_FAIL_IN_CALL:
                pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                break;
            case VALIDATE_PASS:
                if (battery_saver_mode->is_success)
                {
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                }
                else
                {
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                }
                break;
            default:
                pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_battery_saver_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_SLEEP_MODE_EVENT)
        {
            int index = 0;
            pkt->blocks[i].value[index++] = sleep_mode->is_sleep_mode;
            pkt->blocks[i].value[index++] = sleep_mode->music_index;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_sleep_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_set_sleep_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_set_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SET_SLEEP_MODE_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (sleep_mode->is_switch_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_set_sleep_mode block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_send_firmware_size_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_send_firmware_size_version module_data is NULL\n");
        return;
    }

    ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == SEND_FIRMWARE_SIZE_VERSION_EVENT)
        {
            int index = 0;
            module_validate_result_e validate_result = ux_app_module_get_last_validate_result();

            switch (validate_result)
            {
                case VALIDATE_FAIL_IN_MUSIC:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
                case VALIDATE_FAIL_IN_CALL:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_CALL_FAIL;
                    break;
                case VALIDATE_PASS:
                    if (ota_info->is_success)
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_SUCCESS;
                    }
                    else
                    {
                        pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    }
                    break;
                default:
                    pkt->blocks[i].value[index++] = COMMON_RET_CODE_NORMAL_FAIL;
                    break;
            }

            pkt->blocks[i].value[index++] = ota_info->is_left_side;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_send_firmware_size_version block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_firmware_transfer_progress(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_progress module_data is NULL\n");
        return;
    }

    ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == FIRMWARE_TRANSFER_PROGRESS_EVENT)
        {
            is_in_blocks = true;
            int index = 0;
            pkt->blocks[i].value[index++] = ota_info->is_left_side;
            pkt->blocks[i].value[index++] = ota_info->is_transfer_success;
            pkt->blocks[i].value[index++] = ota_info->packet_num_h;
            pkt->blocks[i].value[index++] = ota_info->packet_num_l;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_progress block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = FIRMWARE_TRANSFER_PROGRESS_EVENT;

        pkt->blocks[0].value[index++] = ota_info->is_left_side;
        pkt->blocks[0].value[index++] = ota_info->is_transfer_success;
        pkt->blocks[0].value[index++] = ota_info->packet_num_h;
        pkt->blocks[0].value[index++] = ota_info->packet_num_l;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_OTA;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_progress \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_firmware_transfer_finish(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_finish module_data is NULL\n");
        return;
    }

    ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == FIRMWARE_TRANSFER_FINISH_EVENT)
        {
            int index = 0;
            is_in_blocks = true;

            pkt->blocks[i].value[index++] = ota_info->is_success;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_finish block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = FIRMWARE_TRANSFER_FINISH_EVENT;

        pkt->blocks[0].value[index++] = ota_info->is_success;
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_firmware_transfer_finish \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_device_mac(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_mac module_data is NULL\n");
        return;
    }

    ux_app_device_mac_t *device_mac = (ux_app_device_mac_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包
    bool is_tws_connected = bts_tws_if_is_tws_link_connected();
    uint8_t ear_side = ux_get_ear_side();

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_DEVICE_MAC_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            if (is_tws_connected)
            {
#if 1
                // 大端格式 ios app 没有实时  andriod app 有实时
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[0];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[1];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[2];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[3];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[4];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[5];

                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[0];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[1];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[2];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[3];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[4];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[5];

#else
                // 小端格式
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[5];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[4];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[3];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[2];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[1];
                pkt->blocks[i].value[index++] = device_mac->left_ear_mac[0];

                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[5];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[4];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[3];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[2];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[1];
                pkt->blocks[i].value[index++] = device_mac->right_ear_mac[0];
#endif
            }
            else
            {
                if (ear_side == UX_EAR_SIDE_LEFT)
                {
#if 1
                    // 大端格式
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[0];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[1];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[2];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[3];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[4];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[5];
#else
                    // 小端格式
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[5];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[4];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[3];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[2];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[1];
                    pkt->blocks[i].value[index++] = device_mac->left_ear_mac[0];
#endif

                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                }
                else if (ear_side == UX_EAR_SIDE_RIGHT)
                {
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;
                    pkt->blocks[i].value[index++] = 0x00;

#if 1
                    // 大端格式
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[0];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[1];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[2];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[3];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[4];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[5];
#else
                    // 小端格式
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[5];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[4];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[3];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[2];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[1];
                    pkt->blocks[i].value[index++] = device_mac->right_ear_mac[0];
#endif
                }
            }

            pkt->blocks[i].value[index++] = (ear_side == UX_EAR_SIDE_LEFT) ? 0x00 : 0x01; // 本机左耳传00 本机右耳传01
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_device_mac block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_DEVICE_MAC_EVENT;

        if (is_tws_connected)
        {
#if 1
            // 大端格式 ios app 没有实时  andriod app 有实时
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[0];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[1];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[2];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[3];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[4];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[5];

            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[0];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[1];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[2];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[3];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[4];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[5];
#else
            // 小端格式
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[5];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[4];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[3];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[2];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[1];
            pkt->blocks[0].value[index++] = device_mac->left_ear_mac[0];

            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[5];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[4];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[3];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[2];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[1];
            pkt->blocks[0].value[index++] = device_mac->right_ear_mac[0];
#endif
        }
        else
        {
            if (ear_side == UX_EAR_SIDE_LEFT)
            {
#if 1
                // 大端格式
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[0];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[1];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[2];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[3];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[4];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[5];
#else
                // 小端格式
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[5];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[4];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[3];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[2];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[1];
                pkt->blocks[0].value[index++] = device_mac->left_ear_mac[0];
#endif

                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
            }
            else if (ear_side == UX_EAR_SIDE_RIGHT)
            {
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
                pkt->blocks[0].value[index++] = 0x00;
#if 1
                // 大端格式
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[0];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[1];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[2];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[3];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[4];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[5];

#else
                // 小端格式
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[5];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[4];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[3];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[2];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[1];
                pkt->blocks[0].value[index++] = device_mac->right_ear_mac[0];
#endif
            }
        }

        pkt->blocks[0].value[index++] = (ear_side == UX_EAR_SIDE_LEFT) ? 0x00 : 0x01; // 本机左耳传00 本机右耳传01
        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;
        APP_LOG_DBG(0, "ux_app_common_build_get_device_mac \n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_device_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_version module_data is NULL\n");
        return;
    }

    ux_app_device_version_t *device_version = (ux_app_device_version_t *)ux_app_module_data->module_data;

    uint8_t a = device_version->version[0];
    uint8_t b = device_version->version[1];
    uint8_t c = device_version->version[2];
    uint8_t d = device_version->version[3];

    // 1) 按协议，Byte0 = (a<<4 | b)，其中 a,b 取值 0x00~0x0F
    uint8_t byte0 = ((a & 0x0F) << 4) | (b & 0x0F);

    // 2) Byte1 = (c*10 + d)，范围 0x00~0xFF
    //   => 0.0.1.2 => c=1, d=2 => 1*10+2=12
    //      1.0.1.3 => c=1, d=3 => 1*10+3=13
    uint8_t byte1 = (uint8_t)((c * 10) + d);

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_DEVICE_VERSION_EVENT)
        {
            int index = 0;
            bool is_tws_connected = bts_tws_if_is_tws_link_connected();
            uint8_t ear_side = ux_get_ear_side();

            if (is_tws_connected)
            {
                pkt->blocks[i].value[index++] = (ear_side == UX_EAR_SIDE_LEFT) ? 0x00 : 0x01; // 双耳连接取决于当前master是左耳还是右耳
            }
            else
            {
                pkt->blocks[i].value[index++] = 0x02; // 单耳连接传0x02
            }

            pkt->blocks[i].value[index++] = byte0;
            pkt->blocks[i].value[index++] = byte1;
            pkt->blocks[i].value[index++] = byte0;
            pkt->blocks[i].value[index++] = byte1;

            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_device_version block_len=%d value_len=%d\n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_bt_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_bt_state module_data is NULL\n");
        return;
    }

    ux_app_device_mac_t *device_mac = (ux_app_device_mac_t *)ux_app_module_data->module_data;
    bool is_in_blocks = false; // app下发查询则包含在blocks中，否则需要自己组包

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_BT_STATE_EVENT)
        {
            is_in_blocks = true;
            int index = 0;

            pkt->blocks[i].value[index++] = device_mac->is_bt_connected;
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[0];
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[1];
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[2];
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[3];
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[4];
            pkt->blocks[i].value[index++] = device_mac->left_ear_mac[5];
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_bt_state block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }

    if (!is_in_blocks)
    {
        int index = 0;
        pkt->blocks[0].target = GET_BT_STATE_EVENT;

        pkt->blocks[0].value[index++] = device_mac->is_bt_connected;
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[0];
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[1];
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[2];
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[3];
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[4];
        pkt->blocks[0].value[index++] = device_mac->left_ear_mac[5];

        pkt->blocks[0].value_len = index;
        pkt->blocks[0].block_len = index + 1;

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_GET;
        pkt->block_count = 1;

        APP_LOG_DBG(0, "ux_app_common_build_get_bt_state active notify\n");
        APP_LOG_DUMP((uint8_t *)&pkt->blocks[0], pkt->blocks[0].block_len + 1);
    }
}

void ux_app_common_build_get_device_color_id(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_device_color_id module_data is NULL\n");
        return;
    }

    //ux_app_device_color_id_t *device_color_id = (ux_app_device_color_id_t *)ux_app_module_data->module_data;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (pkt->blocks[i].target == GET_DEVICE_COLOR_ID_EVENT)
        {
            int index = 0;
            //uint8_t ear_color_id = ux_app_parse_payload_convert_from_module_to_payload_by_table(device_color_id->color_id,COMMON_EAR_COLOR_BLACK,PAYLOAD_MAP_TABLE_EAR_COLOR);
            uint8_t color_id = EAR_COLOR_BLACK; // 默认黑色
            uint8_t nv_color_id = at_ear_color_read_to_flash();
            if (nv_color_id != ERA_COLOR_INVALID && nv_color_id != 0xFF)
            {
                color_id = nv_color_id;
            }
            pkt->blocks[i].value[index++] = color_id;
            pkt->blocks[i].value_len = index;
            pkt->blocks[i].block_len = index + 1;

            APP_LOG_DBG(0, "ux_app_common_build_get_device_color_id block_len:%d value_len:%d \n", pkt->blocks[i].block_len, pkt->blocks[i].value_len);
            // 完整块数据 = 1字节block_len + 1字节value_len + block_len字节(value + target)
            APP_LOG_DUMP((uint8_t *)&pkt->blocks[i], pkt->blocks[i].block_len + 1);
            break;
        }
    }
}

void ux_app_common_build_get_all_features(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_all_features module_data is NULL\n");
        return;
    }

    ux_app_all_features_t *all_features = (ux_app_all_features_t *)ux_app_module_data->module_data;
    pkt->block_count = 0;
    pkt->feature = FEATURE_VALUE;
    pkt->func_code = FUNC_CODE_GET;

    // block 0 电量
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_BATTERY_LEVEL_EVENT;

        int index = 0;
        if (all_features->battery_level.left_ear_battery == 0xFF)
        {
            pkt->blocks[block_index].value[index++] = 0x00;
        }
        else
        {
            pkt->blocks[block_index].value[index++] = all_features->battery_level.left_ear_battery;
        }
        pkt->blocks[block_index].value[index++] = 0x00;

        if (all_features->battery_level.right_ear_battery == 0xFF)
        {
            pkt->blocks[block_index].value[index++] = 0x00;
        }
        else
        {
            pkt->blocks[block_index].value[index++] = all_features->battery_level.right_ear_battery;
        }
        pkt->blocks[block_index].value[index++] = 0x01;

        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 1 空间音频
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_SPATIAL_SOUND_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->spatial_sound.spatial_sound_mode;
        pkt->blocks[block_index].value[index++] = app_user_get_last_dolby_mode();
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 2 EQ模式
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_EQ_MODE_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = (common_eq_mode_e)ux_app_common_build_convert_eq_mode_to_common_eq_mode((EQ_MODE_E)all_features->eq_mode.eq_mode);
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }    

    // block 3 低延时开关
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_LOW_LATENCY_SWITCH_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->low_latency_switch.is_low_latency;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 4 耳机版本号
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_DEVICE_VERSION_EVENT;

        uint8_t a = all_features->device_version.version[0];
        uint8_t b = all_features->device_version.version[1];
        uint8_t c = all_features->device_version.version[2];
        uint8_t d = all_features->device_version.version[3];

        uint8_t byte0 = ((a & 0x0F) << 4) | (b & 0x0F);
        uint8_t byte1 = (uint8_t)((c * 10) + d);

        int index = 0;
        bool is_tws_connected = bts_tws_if_is_tws_link_connected();
        uint8_t ear_side = ux_get_ear_side();

        if (is_tws_connected)
        {
            pkt->blocks[block_index].value[index++] = (ear_side == UX_EAR_SIDE_LEFT) ? 0x00 : 0x01; // 双耳连接取决于当前master是左耳还是右耳
        }
        else
        {
            pkt->blocks[block_index].value[index++] = 0x02; // 单耳连接传0x02
        }

        pkt->blocks[block_index].value[index++] = byte0;
        pkt->blocks[block_index].value[index++] = byte1;
        pkt->blocks[block_index].value[index++] = byte0;
        pkt->blocks[block_index].value[index++] = byte1;

        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 5 是否支持恢复出厂设置
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_FACTORY_RESET_SUPPORT_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->factory_reset.is_support;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }
#ifdef A2DP_LDAC_ON
    // block 6 LDAC开关状态
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_LDAC_SWITCH_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->ldac_switch.is_ldac;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }
#endif
#if !defined(PRODUCT_PM136)
    // block 7 动态音效状态
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_DYNAMIC_SOUND_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->dynamic_sound.dynamic_sound_mode;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }
#endif
    // block 8 耳机颜色
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_DEVICE_COLOR_ID_EVENT;
        uint8_t color_id = EAR_COLOR_BLACK; // 默认黑色
        uint8_t nv_color_id = at_ear_color_read_to_flash();
        if (nv_color_id != ERA_COLOR_INVALID && nv_color_id != 0xFF)
        {
            color_id = nv_color_id;
        }
        int index = 0;

        pkt->blocks[block_index].value[index++] = color_id;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 9 获取双连接开关状态
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_MULTIPOINT_SWITCH_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->multipoint_switch.is_multipoint;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 10 获取充电盒电量
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_BOX_BATTERY_LEVEL_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->battery_level.box_battery;
        pkt->blocks[block_index].value[index++] = all_features->battery_level.box_charging;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 11 入耳检测开关
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_WEAR_CHECK_SWITCH_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->wear_check_switch.is_open;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    // block 12 续航增强模式
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_BATTERY_SAVER_MODE_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->battery_saver_mode.is_battery_saver_mode;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }
    // block 13 通话增强模式
    {
        uint8_t block_index = pkt->block_count++;
        pkt->blocks[block_index].target = GET_CALL_SWITCH_EVENT;

        int index = 0;
        pkt->blocks[block_index].value[index++] = all_features->call_switch.is_open;
        pkt->blocks[block_index].value_len = index;
        pkt->blocks[block_index].block_len = index + 1;
    }

    if (pkt->block_count > MAX_BLOCK_COUNT)
    {
        APP_LOG_DBG(0, "ux_app_common_build_get_all_features block_count:%d > MAX_BLOCK_COUNT:%d \n", pkt->block_count, MAX_BLOCK_COUNT);
        return;
    }
    APP_LOG_DBG(0, "ux_app_common_build_get_all_features block_count:%d\n", pkt->block_count);
}

const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[] = {
    //------------------- 电量相关 -------------------
    {ux_app_common_build_get_battery_level, GET_BATTERY_LEVEL_EVENT},         // 获取设备电量
    {ux_app_common_build_get_box_battery_level, GET_BOX_BATTERY_LEVEL_EVENT}, // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    {ux_app_common_build_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取当前EQ模式
    {ux_app_common_build_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式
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
    {ux_app_common_build_get_dynamic_sound, GET_DYNAMIC_SOUND_EVENT},         // 获取动态音效状态
    {ux_app_common_build_set_dynamic_sound, SET_DYNAMIC_SOUND_EVENT},         // 设置动态音效状态

    // 听力保护
    {ux_app_common_build_get_hearing_protection, GET_HEARING_PROTECTION_EVENT}, // 获取听力保护开关
    {ux_app_common_build_set_hearing_protection, SET_HEARING_PROTECTION_EVENT}, // 设置听力保护开关

    // 自适应开关
    {ux_app_common_build_get_adaptive_switch, GET_ADAPTIVE_SWITCH_EVENT}, // 获取自适应开关状态
    {ux_app_common_build_set_adaptive_switch, SET_ADAPTIVE_SWITCH_EVENT}, // 设置自适应开关状态

    // 通话人声增强
    {ux_app_common_build_get_call_switch, GET_CALL_SWITCH_EVENT}, // 获取通话人声增强
    {ux_app_common_build_set_call_switch, SET_CALL_SWITCH_EVENT}, // 设置通话人声增强

    //------------------- 降噪功能 -------------------
    {ux_app_common_build_get_anc_mode, GET_ANC_MODE_EVENT},                   // 获取ANC模式
    {ux_app_common_build_set_anc_mode, SET_ANC_MODE_EVENT},                   // 设置ANC模式
    {ux_app_common_build_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_common_build_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    {ux_app_common_build_get_button, GET_BUTTON_EVENT},                               // 获取按键事件
    {ux_app_common_build_set_button, SET_BUTTON_EVENT},                               // 设置按键事件
    {ux_app_common_build_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_common_build_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置
    {ux_app_common_build_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT},       // 获取低延时开关状态
    {ux_app_common_build_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT},       // 设置低延时开关状态
    {ux_app_common_build_set_find_earbuds, SET_FIND_EARBUDS_EVENT},                   // 设置查找耳机

    {ux_app_common_build_get_multipoint_switch, GET_MULTIPOINT_SWITCH_EVENT},           // 获取双连接开关状态
    {ux_app_common_build_set_multipoint_switch, SET_MULTIPOINT_SWITCH_EVENT},           // 设置双连接开关状态
    {ux_app_common_build_get_device_connected_count, GET_DEVICE_CONNECTED_COUNT_EVENT}, // 查询耳机已连接设备数量
    {ux_app_common_build_set_pairing_mode, SET_PAIRING_MODE_EVENT},                     // 设置耳机配对模式
    {ux_app_common_build_set_device_connect_state, SET_DEVICE_CONNECT_STATE_EVENT},     // 设置指定设备的连接状态
    {ux_app_common_build_get_paired_list, GET_PAIRED_LIST_EVENT},                       // 获取耳机连接列表

    {ux_app_common_build_get_wear_check_switch, GET_WEAR_CHECK_SWITCH_EVENT},   // 获取入耳检测开关状态
    {ux_app_common_build_set_wear_check_switch, SET_WEAR_CHECK_SWITCH_EVENT},   // 设置入耳检测开关
    {ux_app_common_build_get_battery_saver_mode, GET_BATTERY_SAVER_MODE_EVENT}, // 获取续航增强模式
    {ux_app_common_build_set_battery_saver_mode, SET_BATTERY_SAVER_MODE_EVENT}, // 设置续航增强模式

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