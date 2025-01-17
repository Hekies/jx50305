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

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_public.h"
#include "ux_app_common_init.h"

bool ux_app_parse_payload_get_battery_level(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_battery_level \n");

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

bool ux_app_parse_payload_get_eq_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_eq_mode \n");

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
        APP_LOG_DBG(0, "ux_app_parse_payload_get_button no need to parse payload \n");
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

    return true;
}

bool ux_app_parse_payload_get_factory_reset_support(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_factory_reset_support \n");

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
    APP_LOG_DBG(0, "ux_app_parse_payload_set_factory_reset \n");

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
    APP_LOG_DBG(0, "ux_app_parse_payload_get_low_latency_switch \n");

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

bool ux_app_parse_payload_get_anc_mode(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_anc_mode \n");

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

    return true;
}

bool ux_app_parse_payload_get_wind_noise_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_wind_noise_switch \n");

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

    return true;
}

bool ux_app_parse_payload_get_device_version(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_device_version \n");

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

    return true;
}

bool ux_app_parse_payload_confirm_firmware_transfer(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_confirm_firmware_transfer \n");

    if (payload == NULL || params == NULL)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_confirm_firmware_transfer invalid parameters \n");
        return false;
    }

    if (payload_len < 1)
    {
        APP_LOG_DBG(0, "ux_app_parse_payload_confirm_firmware_transfer payload_len < 1 \n");
        return false;
    }

    return true;
}

bool ux_app_parse_payload_get_ldac_switch(uint8_t *payload, uint16_t payload_len, cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_parse_payload_get_ldac_switch \n");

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

    return true;
}

ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[] = {
    // 电量显示
    {ux_app_parse_payload_get_battery_level, GET_BATTERY_LEVEL_EVENT}, // 获取设备电量

    // EQ模式
    {ux_app_parse_payload_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取EQ模式
    {ux_app_parse_payload_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式

    // 按键功能配置
    {ux_app_parse_payload_get_button, GET_BUTTON_EVENT}, // 获取按键事件
    {ux_app_parse_payload_set_button, SET_BUTTON_EVENT}, // 设置按键事件

    // 恢复出厂设置
    {ux_app_parse_payload_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_parse_payload_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置

    // 低延时开关
    {ux_app_parse_payload_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT}, // 获取低延时开关状态
    {ux_app_parse_payload_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT}, // 设置低延时开关状态

    // ANC
    {ux_app_parse_payload_get_anc_mode, GET_ANC_MODE_EVENT}, // 获取ANC模式
    {ux_app_parse_payload_set_anc_mode, SET_ANC_MODE_EVENT}, // 设置ANC模式

    // 空间音效

    // 抗风噪开关
    {ux_app_parse_payload_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_parse_payload_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    // 助眠模式
    // 听力保护

    // OTA
    {ux_app_parse_payload_get_device_version, GET_DEVICE_VERSION_EVENT},                 // 获取设备版本号
    {ux_app_parse_payload_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_parse_payload_confirm_firmware_transfer, CONFIRM_FIRMWARE_TRANSFER_EVENT},   // 确认传输完成

    // LDAC
    {ux_app_parse_payload_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_parse_payload_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态

};

const size_t ux_app_parse_payload_func_handle_size = sizeof(ux_app_parse_payload_func_handle) / sizeof(ux_app_parse_payload_func_handle_t);