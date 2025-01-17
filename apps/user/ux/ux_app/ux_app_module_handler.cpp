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
#include "app_tws_ibrt_conn.h"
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

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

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

void ux_app_module_handle_get_device_mac(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac module_data is NULL\n");
        return;
    }

    memset(&g_device_mac, 0, sizeof(ux_app_device_mac_t));
    uint8_t local_ear_mac[6] = {0};
    uint8_t peer_ear_mac[6] = {0};

#ifndef USER_STEREO_CFG
    uint8_t ear_side = ux_get_ear_side();
    ux_bt_get_bt_mac_addr(local_ear_mac);
    ux_bt_get_peer_mac_address(peer_ear_mac);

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

    ux_app_module_data->len = sizeof(ux_app_device_mac_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_device_mac, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac L_mac:%02x:%02x:%02x:%02x:%02x:%02x R_mac:%02x:%02x:%02x:%02x:%02x:%02x\n",
                g_device_mac.left_ear_mac[0], g_device_mac.left_ear_mac[1], g_device_mac.left_ear_mac[2],
                g_device_mac.left_ear_mac[3], g_device_mac.left_ear_mac[4], g_device_mac.left_ear_mac[5],
                g_device_mac.right_ear_mac[0], g_device_mac.right_ear_mac[1], g_device_mac.right_ear_mac[2],
                g_device_mac.right_ear_mac[3], g_device_mac.right_ear_mac[4], g_device_mac.right_ear_mac[5]);
    APP_LOG_DBG(0, "ux_app_module_handle_get_device_mac is_right_side:%d is_bt_connected:%d\n",
                g_device_mac.is_right_side, g_device_mac.is_bt_connected);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_bt_state(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bt_state module_data is NULL\n");
        return;
    }

    ux_app_module_data_t tempData;

    memset(&tempData, 0, sizeof(tempData));
    //复用模块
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

void ux_app_module_handle_get_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level module_data is NULL\n");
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
    uint8_t ear_side = ux_get_ear_side();
    local_battery = ux_get_battery_level_local();
    peer_battery = ux_get_battery_level_peer();
    box_battery = ux_get_battery_level_box();
    local_ear_charging = false;
    peer_ear_charging = false;
    box_charging = false;
    local_ear_in_box = ux_get_ear_inbox_local_state();
    peer_ear_in_box = ux_get_ear_inbox_peer_state();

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

    ux_app_module_data->len = sizeof(ux_app_module_battery_level_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_battery_level, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_battery_level L_level:%d R_level:%d box_level:%d\n",
                g_battery_level.left_ear_battery, g_battery_level.right_ear_battery, g_battery_level.box_battery);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode module_data is NULL\n");
        return;
    }

    memset(&g_eq_mode, 0, sizeof(ux_app_eq_mode_t));
    g_eq_mode.eq_mode = (EQ_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);

    ux_app_module_data->len = sizeof(ux_app_eq_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_eq_mode eq_mode:%d\n", g_eq_mode.eq_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode module_data is NULL\n");
        return;
    }
    
    //如果要设置的模式与当前模式相同，则不做处理
    EQ_MODE_E current_eq_mode = (EQ_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);
    if (current_eq_mode == ((ux_app_eq_mode_t *)params)->eq_mode)
    {
        g_eq_mode.is_switch_success = false;
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode eq_mode:%d is already set\n", current_eq_mode);
        return;
    }

    memset(&g_eq_mode, 0, sizeof(ux_app_eq_mode_t));
    ux_app_eq_mode_t *eq_mode = (ux_app_eq_mode_t *)params;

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
    adapter_audio_update_eq_cfg();
    audio_set_eq_mode_change(true);
    g_eq_mode.is_switch_success = true;

    ux_app_module_data->len = sizeof(ux_app_eq_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_eq_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_eq_mode eq_mode:%d\n", eq_mode->eq_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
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

    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));
    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;
    // 当前只获取MFB按键的配置
#ifndef PRODUCT_PM136
    g_custom_key.operation = (WearSdkKeyOperation)nv_userdata_get_key_val(MFB_KEY, (key_event)custom_key->gesture);
#endif
    g_custom_key.gesture = (key_event)custom_key->gesture;

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_button gesture:%d operation:%d\n", (key_event)custom_key->gesture, (WearSdkKeyOperation)g_custom_key.operation);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button_config module_data is NULL\n");
        return;
    }

    memset(&g_custom_key, 0, sizeof(ux_app_custom_key_t));
    ux_app_custom_key_t *custom_key = (ux_app_custom_key_t *)params;

    APP_LOG_DBG(0, "ux_app_module_handle_set_button before set \n");
    ux_app_protocol_manager_printf_user_key_info();
#ifndef PRODUCT_PM136
    // 目前暂时只支持对MFB按键 单击/双击/三击/长按的配置
    if (custom_key->gesture == KEY_DOUBLECLICK_EVENT || custom_key->gesture == KEY_TRIPLECLICK_EVENT || custom_key->gesture == KEY_CLICK_EVENT)
    {
        user_key_set_click_mode(MFB_KEY, (key_event)custom_key->gesture, (WearSdkKeyOperation)custom_key->operation);

        g_custom_key.is_set_success = true;
    }
    else if (custom_key->gesture == KEY_LONGPRESS_EVENT)
    {
        user_key_set_long_mode(MFB_KEY, (key_event)custom_key->gesture, (WearSdkKeyOperation)custom_key->operation);
        g_custom_key.is_set_success = true;
    }
#endif
    APP_LOG_DBG(0, "ux_app_module_handle_set_button after set \n");
    ux_app_protocol_manager_printf_user_key_info();

    ux_app_module_data->len = sizeof(ux_app_custom_key_t);

    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_button: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_custom_key, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_button gesture:%d operation:%d\n", custom_key->gesture, custom_key->operation);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_factory_reset_support(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support module_data is NULL\n");
        return;
    }

    memset(&g_factory_reset, 0, sizeof(ux_app_factory_reset_t));
    g_factory_reset.is_support = true;

    ux_app_module_data->len = sizeof(ux_app_factory_reset_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_factory_reset, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_factory_reset_support is_support = %d \n", g_factory_reset.is_support);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_factory_reset(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset module_data is NULL\n");
        return;
    }

    memset(&g_factory_reset, 0, sizeof(ux_app_factory_reset_t));
    g_factory_reset.is_reset_success = true;
    user_timer_ctrl_start((uint32_t)2000, (uint32_t)ux_bt_clear_reset_event, 0, 0, 0); // 延时2s执行

    ux_app_module_data->len = sizeof(ux_app_factory_reset_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_factory_reset, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_factory_reset is_reset_success = %d \n", g_factory_reset.is_reset_success);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_low_latency_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch module_data is NULL\n");
        return;
    }

    memset(&g_low_latency_switch, 0, sizeof(ux_app_low_latency_switch_t));
    g_low_latency_switch.is_low_latency = audio_get_latency_mode();

    ux_app_module_data->len = sizeof(ux_app_low_latency_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_low_latency_switch is_low_latency:%d\n", g_low_latency_switch.is_low_latency);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_low_latency_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch module_data is NULL\n");
        return;
    }

    memset(&g_low_latency_switch, 0, sizeof(ux_app_low_latency_switch_t));
    ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)params;

    APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch need_set:%d cur_set:%d\n", low_latency_switch->is_low_latency, audio_get_latency_mode());
    if (low_latency_switch->is_low_latency == audio_get_latency_mode())
    {
        g_low_latency_switch.is_low_latency_switch_success = false;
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

    ux_app_module_data->len = sizeof(ux_app_low_latency_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_low_latency_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_low_latency_switch is_low_latency = %d \n", low_latency_switch->is_low_latency);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_anc_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode module_data is NULL\n");
        return;
    }

    memset(&g_anc_mode, 0, sizeof(ux_app_anc_mode_t));    
    g_anc_mode.noise_mode = audio_anc_get_mode_to_app();
    g_anc_mode.noise_level = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, NULL, 0);

    ux_app_module_data->len = sizeof(ux_app_anc_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_anc_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_anc_mode noise_mode:%d noise_level:%d\n", (ux_app_noise_type_e)g_anc_mode.noise_mode, g_anc_mode.noise_level);
}

void ux_app_module_handle_set_anc_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode module_data is NULL\n");
        return;
    }

    memset(&g_anc_mode, 0, sizeof(ux_app_anc_mode_t));
    ux_app_anc_mode_t *anc_mode = (ux_app_anc_mode_t *)params;
    audio_anc_app_set_process((ux_app_noise_type_e)anc_mode->noise_mode);
    g_anc_mode.is_anc_mode_switch_success = true;

    ux_app_module_data->len = sizeof(ux_app_anc_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_anc_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_anc_mode noise_mode:%d noise_level:%d \n", (ux_app_noise_type_e)anc_mode->noise_mode, anc_mode->noise_level);
}

void ux_app_module_handle_get_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound module_data is NULL\n");
        return;
    }

    memset(&g_spatial_sound_switch, 0, sizeof(ux_app_spatial_sound_switch_t));
    g_spatial_sound_switch.spatial_sound_mode = adapter_audio_dolby_get_switch();
    ux_app_module_data->len = sizeof(ux_app_spatial_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_spatial_sound spatial_sound_mode:%d dolby_switch:%d \n", g_spatial_sound_switch.spatial_sound_mode, adapter_audio_dolby_get_switch());
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound module_data is NULL\n");
        return;
    }

    ux_app_spatial_sound_switch_t *spatial_sound = (ux_app_spatial_sound_switch_t *)params;
    memset(&g_spatial_sound_switch, 0, sizeof(ux_app_spatial_sound_switch_t));
    APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound need_set:%d cur_set:%d\n", spatial_sound->spatial_sound_mode, adapter_audio_dolby_get_switch());
    if (spatial_sound->spatial_sound_mode == adapter_audio_dolby_get_switch())
    {
        g_spatial_sound_switch.is_switch_success = false;
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound spatial_sound_mode:%d is already set\n", spatial_sound->spatial_sound_mode);
        return;
    }

    if (spatial_sound->spatial_sound_mode)
    {
        adapter_audio_dolby_switch(true);
        g_spatial_sound_switch.spatial_sound_mode = true;
        g_spatial_sound_switch.is_switch_success = true;
    }
    else
    {
        adapter_audio_dolby_switch(false);
        g_spatial_sound_switch.spatial_sound_mode = false;
        g_spatial_sound_switch.is_switch_success = true;
    }
    ux_app_module_data->len = sizeof(ux_app_spatial_sound_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_spatial_sound: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_spatial_sound_switch, ux_app_module_data->len);

    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_wind_noise_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch module_data is NULL\n");
        return;
    }

    // 获取当前抗风噪是否打开 todo
    memset(&g_wind_noise, 0, sizeof(ux_app_wind_noise_switch_t));
    g_wind_noise.is_wind_noise = false;

    ux_app_module_data->len = sizeof(ux_app_wind_noise_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_wind_noise, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_wind_noise_switch is_wind_noise:%d\n", g_wind_noise.is_wind_noise);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_wind_noise_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch module_data is NULL\n");
        return;
    }

    ux_app_wind_noise_switch_t *wind_noise = (ux_app_wind_noise_switch_t *)params;
    memset(&g_wind_noise, 0, sizeof(ux_app_wind_noise_switch_t));

    if (wind_noise->is_wind_noise)
    {
        // 打开抗风噪 todo
        g_wind_noise.is_switch_success = true;
    }
    else
    {
        // 关闭抗风噪 todo
        g_wind_noise.is_switch_success = true;
    }

    ux_app_module_data->len = sizeof(ux_app_wind_noise_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_wind_noise, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_wind_noise_switch is_wind_noise:%d\n", wind_noise->is_wind_noise);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_get_sleep_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode module_data is NULL\n");
        return;
    }

    // 获取当前睡眠模式 todo
    memset(&g_sleep_mode, 0, sizeof(ux_app_sleep_mode_t));
    g_sleep_mode.is_sleep_mode = false;
    g_sleep_mode.music_index = 0x00;

    ux_app_module_data->len = sizeof(ux_app_sleep_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_sleep_mode is_sleep_mode:%d\n", g_sleep_mode.is_sleep_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_sleep_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode module_data is NULL\n");
        return;
    }

    ux_app_sleep_mode_t *sleep_mode = (ux_app_sleep_mode_t *)params;
    memset(&g_sleep_mode, 0, sizeof(ux_app_sleep_mode_t));

    if (sleep_mode->is_sleep_mode)
    {
        // 打开睡眠模式 todo
        g_sleep_mode.is_switch_success = true;
    }
    else
    {
        // 关闭睡眠模式 todo
        g_sleep_mode.is_switch_success = true;
    }

    ux_app_module_data->len = sizeof(ux_app_sleep_mode_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_sleep_mode, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_sleep_mode is_sleep_mode:%d\n", sleep_mode->is_sleep_mode);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

// 听力保护 todo

void ux_app_module_handle_get_device_version(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_version module_data is NULL\n");
        return;
    }

    memset(&g_device_version, 0, sizeof(ux_app_device_version_t));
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

    ux_app_module_data->len = sizeof(ux_app_device_version_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_device_version: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_device_version, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_device_version version:%c%c%c%c\n", fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_send_firmware_size_version(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_size_version module_data is NULL\n");
        return;
    }
}

void ux_app_module_handle_send_firmware_data(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_send_firmware_data module_data is NULL\n");
        return;
    }
}

void ux_app_module_handle_confirm_firmware_transfer(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_confirm_firmware_transfer module_data is NULL\n");
        return;
    }
}

void ux_app_module_handle_get_ldac_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch module_data is NULL\n");
        return;
    }

    uint8_t hires_codec_mode = app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);
    memset(&g_ldac_switch, 0, sizeof(ux_app_ldac_switch_t));

    if (hires_codec_mode == HIRSE_CODE_LDAC) // 0 AAC 1 LHDC 2 LDAC
    {
        g_ldac_switch.is_ldac = true;
    }
    else
    {
        g_ldac_switch.is_ldac = false;
    }

    ux_app_module_data->len = sizeof(ux_app_ldac_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_ldac_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_ldac_switch is_ldac:%d\n", g_ldac_switch.is_ldac);
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_ldac_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch module_data is NULL\n");
        return;
    }

    ux_app_ldac_switch_t *ldac_switch = (ux_app_ldac_switch_t *)params;
    uint8_t hires_codec_mode = HIRSE_CODE_AAC;
    memset(&g_ldac_switch, 0, sizeof(ux_app_ldac_switch_t));

    if (ldac_switch->is_ldac)
    {
        hires_codec_mode = HIRSE_CODE_LDAC;
        app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        g_ldac_switch.is_ldac_switch_success = true;
    }
    else
    {
        // 关闭ldac默认设置为AAC
        hires_codec_mode = HIRSE_CODE_AAC;
        app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        g_ldac_switch.is_ldac_switch_success = true;
    }

    ux_app_module_data->len = sizeof(ux_app_ldac_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_ldac_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_set_ldac_switch is_ldac = %d \n", ldac_switch->is_ldac);   
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len); 
}

void ux_app_module_handle_get_bass_boost_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch module_data is NULL\n");
        return;
    }

    memset(&g_bass_boost_switch, 0, sizeof(ux_app_bass_boost_switch_t));
    g_bass_boost_switch.is_bass_boost = adapter_audio_bass_enhancer_get_switch();

    ux_app_module_data->len = sizeof(ux_app_bass_boost_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);

    APP_LOG_DBG(0, "ux_app_module_handle_get_bass_boost_switch is_bass_boost:%d bass_get_switch:%d \n", g_bass_boost_switch.is_bass_boost,adapter_audio_bass_enhancer_get_switch());
    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

void ux_app_module_handle_set_bass_boost_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data)
{
    if (ux_app_module_data->module_data == NULL)
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch module_data is NULL\n");
        return;
    }

    ux_app_bass_boost_switch_t *bass_boost_switch = (ux_app_bass_boost_switch_t *)params;
    memset(&g_bass_boost_switch, 0, sizeof(ux_app_bass_boost_switch_t));

    APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch need_set:%d cur_set:%d\n", bass_boost_switch->is_bass_boost, adapter_audio_bass_enhancer_get_switch());
    if (bass_boost_switch->is_bass_boost == adapter_audio_bass_enhancer_get_switch())
    {
        g_bass_boost_switch.is_bass_boost_switch_success = false;
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch is_bass_boost:%d is already set\n", bass_boost_switch->is_bass_boost);
        return;
    }

    if (bass_boost_switch->is_bass_boost)
    {
        adapter_audio_bass_enhancer_switch(true);
        g_bass_boost_switch.is_bass_boost = true;
        g_bass_boost_switch.is_bass_boost_switch_success = true;
    }
    else
    {
        adapter_audio_bass_enhancer_switch(false);
        g_bass_boost_switch.is_bass_boost = false;
        g_bass_boost_switch.is_bass_boost_switch_success = true;
    }

    ux_app_module_data->len = sizeof(ux_app_bass_boost_switch_t);
    if (ux_app_module_data->len > sizeof(ux_app_module_data->module_data))
    {
        APP_LOG_DBG(0, "ux_app_module_handle_set_bass_boost_switch: Data length (%d) exceeds module_data buffer size (%zu)\n",
                    ux_app_module_data->len, sizeof(ux_app_module_data->module_data));
        return;
    }
    memcpy(ux_app_module_data->module_data, &g_bass_boost_switch, ux_app_module_data->len);

    APP_LOG_DUMP(ux_app_module_data->module_data, ux_app_module_data->len);
}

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

#ifndef PRODUCT_PM136
    // block 3 ANC
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_anc_mode(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_anc_mode_t))
    {
        memcpy(&g_all_features.anc_mode, tempData.module_data, sizeof(ux_app_anc_mode_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get ANC mode data length error\n");
    }
#endif /*PRODUCT_PM136*/

    // block 4 助眠模式
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_sleep_mode(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_sleep_mode_t))
    {
        memcpy(&g_all_features.sleep_mode, tempData.module_data, sizeof(ux_app_sleep_mode_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get sleep mode data length error\n");
    }

    // block 5 低延时开关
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

    // block 6 低音增强
    memset(&tempData, 0, sizeof(tempData));
    ux_app_module_handle_get_bass_boost_switch(remote, NULL, &tempData);

    if (tempData.len == sizeof(ux_app_bass_boost_switch_t))
    {
        memcpy(&g_all_features.bass_boost_switch, tempData.module_data, sizeof(ux_app_bass_boost_switch_t));
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_module_handle_get_all_features: Get bass boost switch data length error\n");
    }

    // block 7 耳机版本号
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

    // block 8 是否支持恢复出厂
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
    // 支持的所有功能
    {ux_app_module_handle_get_all_features, GET_ALL_FEATURES_EVENT}, // 查询耳机支持的所有功能

    // 耳机地址
    {ux_app_module_handle_get_device_mac, GET_DEVICE_MAC_EVENT}, // 获取耳机地址

    // 连接状态
    {ux_app_module_handle_get_bt_state, GET_BT_STATE_EVENT}, // 获取经典蓝牙状态

    // 电量显示
    {ux_app_module_handle_get_battery_level, GET_BATTERY_LEVEL_EVENT}, // 获取设备电量

    // EQ模式
    {ux_app_module_handle_get_eq_mode, GET_EQ_MODE_EVENT}, // 获取EQ模式
    {ux_app_module_handle_set_eq_mode, SET_EQ_MODE_EVENT}, // 设置EQ模式

    // // 按键功能配置
    {ux_app_module_handle_get_button, GET_BUTTON_EVENT}, // 获取按键事件
    {ux_app_module_handle_set_button, SET_BUTTON_EVENT}, // 设置按键事件

    // 恢复出厂设置
    {ux_app_module_handle_get_factory_reset_support, GET_FACTORY_RESET_SUPPORT_EVENT}, // 查询耳机是否支持"恢复出厂设置"功能
    {ux_app_module_handle_set_factory_reset, SET_FACTORY_RESET_EVENT},                 // 恢复出厂设置

    // 低延时开关
    {ux_app_module_handle_get_low_latency_switch, GET_LOW_LATENCY_SWITCH_EVENT}, // 获取低延时开关状态
    {ux_app_module_handle_set_low_latency_switch, SET_LOW_LATENCY_SWITCH_EVENT}, // 设置低延时开关状态

#ifndef PRODUCT_PM136
    // ANC
    {ux_app_module_handle_get_anc_mode, GET_ANC_MODE_EVENT}, // 获取ANC模式
    {ux_app_module_handle_set_anc_mode, SET_ANC_MODE_EVENT}, // 设置ANC模式
#endif /*PRODUCT_PM136*/

    // 空间音效
    {ux_app_module_handle_get_spatial_sound, GET_SPATIAL_SOUND_EVENT}, // 获取空间音效
    {ux_app_module_handle_set_spatial_sound, SET_SPATIAL_SOUND_EVENT}, // 设置空间音效

    // 抗风噪开关
    {ux_app_module_handle_get_wind_noise_switch, GET_WIND_NOISE_SWITCH_EVENT}, // 获取抗风噪开关状态
    {ux_app_module_handle_set_wind_noise_switch, SET_WIND_NOISE_SWITCH_EVENT}, // 设置抗风噪开关状态

    // 助眠模式
    {ux_app_module_handle_get_sleep_mode, GET_SLEEP_MODE_EVENT}, // 获取助眠模式
    {ux_app_module_handle_set_sleep_mode, SET_SLEEP_MODE_EVENT}, // 设置助眠模式

    // 听力保护

    // OTA
    {ux_app_module_handle_get_device_version, GET_DEVICE_VERSION_EVENT},                 // 获取耳机版本号
    {ux_app_module_handle_send_firmware_size_version, SEND_FIRMWARE_SIZE_VERSION_EVENT}, // 发固件大小和版本号
    {ux_app_module_handle_confirm_firmware_transfer, CONFIRM_FIRMWARE_TRANSFER_EVENT},   // 确认传输完成

    // LDAC
    {ux_app_module_handle_get_ldac_switch, GET_LDAC_SWITCH_EVENT}, // 获取LDAC开关状态
    {ux_app_module_handle_set_ldac_switch, SET_LDAC_SWITCH_EVENT}, // 设置LDAC开关状态

    // 低音增强
    {ux_app_module_handle_get_bass_boost_switch, GET_BASS_BOOST_SWITCH_EVENT}, // 获取低音增强开关状态
    {ux_app_module_handle_set_bass_boost_switch, SET_BASS_BOOST_SWITCH_EVENT}, // 设置低音增强开关状态
};

const size_t ux_app_module_func_handle_size = sizeof(ux_app_module_func_handle) / sizeof(ux_app_module_func_handle_t);