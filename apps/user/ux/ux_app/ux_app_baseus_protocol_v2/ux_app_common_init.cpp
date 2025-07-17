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
/*file: ux_app_common_init.cpp*/
/*brief: 业务层用于spp/gatt/adv的初始化 spp需要设置uuid/rfcomm channel gatt需要设置service uuid/scan uuid/tx uuid/rx uuid adv需要设置广播数据*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "system.h"
#include "ble_core_common.h"
#include "ux_bt.h"
#include "app_ble.h"
#include "app_at_flash.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

/****************************************************************************/
// SPP init 用于连接Android APP

void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bt_bdaddr_t gatt_remote;

    if (ux_app_protocol_manager_is_gatt_connected(&gatt_remote)) // 已连gatt的情况下spp不处理数据
    {

        APP_LOG_DBG(0, "ux_app_common_spp_recv_data gatt already connected spp don't process \n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_common_spp_recv_data \n");
    ux_app_common_parse_packet(remote, ptrData, length);
}

void ux_app_common_spp_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bt_bdaddr_t gatt_remote;
    ux_app_common_init_validator();

    if (ux_app_protocol_manager_is_gatt_connected(&gatt_remote)) // 已连gatt的情况下跳过上报电量
    {

        APP_LOG_DBG(0, "ux_app_common_spp_connect_callback gatt already connected spp don't process \n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_common_spp_connect_callback \n");
    ux_app_protocol_manager_stop_adv();                 // 未连gatt 已连spp 则停止广播防止ios app搜索连接到
    ux_app_protocol_manager_notify_battery_level();     // 耳机电量
    ux_app_protocol_manager_notify_box_battery_level(); // 充电盒电量
    ux_app_protocol_manager_notify_factory_reset();     // 连接app后判断是否需要上报恢复出厂
}

void ux_app_common_spp_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_spp_disconnect_callback \n");
    bt_bdaddr_t gatt_remote;
    ux_app_common_deinit_validator();

    if (ux_app_protocol_manager_is_gatt_connected(&gatt_remote)) // 已连gatt的情况下不能重启广播
    {
        APP_LOG_DBG(0, "ux_app_common_gatt_disconnect_callback spp already connected adv don't refresh \n");
    }
    else
    {
        ux_app_protocol_manager_refresh_adv_state(); // 已断开spp且GATT未连接 则恢复广播
    }
}

static spp_client_config_t spp_client_config = {
    .max_packet_num = MAX_COMMON_PACKET_NUM,
    .max_packet_size = MAX_COMMON_PACKET_SIZE,
    .uuid = {0xCC, 0x52, 0xF1, 0x7C, 0x48, 0x34, 0x3A, 0x84, 0x8F, 0x49, 0xF5, 0xDF, 0x03, 0x4A, 0x52, 0xCC},
    .rfcomm_channel = {RFCOMM_CHANNEL_RED, RFCOMM_CHANNEL_GREEN},
    .receive_cb = ux_app_common_spp_recv_data,
    .connect_cb = ux_app_common_spp_connect_callback,
    .disconnect_cb = ux_app_common_spp_disconnect_callback};

bool ux_app_common_spp_init(void)
{
    return ux_app_spp_client_init(&spp_client_config);
}

/****************************************************************************/
// GATT init 用于连接IOS APP

void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_protocol_manager_stop_adv(); // 单右耳开机master->unkown 会强制刷新广播
    ux_app_common_parse_packet(remote, ptrData, length);
}

void ux_app_common_gatt_connect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_connect_callback cur_ble_count:%d \n", app_ble_connection_count());
    ux_app_spp_client_remove_listen();                  // gatt连接成功 移除spp监听
    ux_app_protocol_manager_stop_adv();                 // 已连接gatt 则停止广播减小功耗
    ux_app_protocol_manager_notify_battery_level();     // 耳机电量
    ux_app_protocol_manager_notify_box_battery_level(); // 充电盒电量
    ux_app_protocol_manager_notify_factory_reset();     // 连接app后判断是否需要上报恢复出厂
    ux_app_common_init_validator();
}

void ux_app_common_gatt_disconnect_callback(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_disconnect_callback \n");
    ux_app_spp_client_listen();                     // gatt断开连接后恢复spp监听
    ux_app_protocol_manager_notify_battery_level(); // gatt断开尝试上报电量（如果存在spp连接）
    ux_app_common_deinit_validator();

    bt_bdaddr_t spp_remote;
    if (ux_app_protocol_manager_is_spp_connected(&spp_remote)) // 已连spp的情况下不能重启广播
    {
        APP_LOG_DBG(0, "ux_app_common_gatt_disconnect_callback spp already connected adv don't refresh \n");
        return;
    }

    ux_app_protocol_manager_refresh_adv_state(); // 断连gatt且spp未连接则恢复广播
}

static gatt_server_config_t gatt_service_config = {
    .receive_cb = ux_app_common_gatt_recv_data,
    .connect_cb = ux_app_common_gatt_connect_callback,
    .disconnect_cb = ux_app_common_gatt_disconnect_callback};

bool ux_app_common_gatt_init(void)
{
    return ux_app_gatt_server_init(&gatt_service_config);
}

/****************************************************************************/
// ADV init 用于IOS APP搜索到设备发起连接

void ux_app_common_adv_data_update(ble_adv_config_t *ble_adv_config)
{
    APP_LOG_DBG(0, "ux_app_common_adv_data_update updating manufacturer data");

    uint8_t index = 0;
    uint8_t local_ble_mac[6] = {0};
    bt_get_local_ble_address(local_ble_mac); // 统一对外地ble地址
    ux_app_protocol_manager_reverse_addr(local_ble_mac);
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    // 复制bt地址 TWS组队后的对外地址
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[5];
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[4];
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[3];
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[2];
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[1];
    ble_adv_config->manufacturer_data[index++] = p_ibrt_ctrl->local_addr.address[0];

    // 复制BLE地址
    for (int i = 0; i < 6; i++)
    {
        ble_adv_config->manufacturer_data[index++] = local_ble_mac[i];
    }

    ble_adv_config->manufacturer_data[index++] = 0x00; // 左耳标识

    // 读取颜色ID
    uint8_t color_id = EAR_COLOR_BLACK; // 默认黑色
    uint8_t nv_color_id = at_ear_color_read_to_flash();

    if (nv_color_id != ERA_COLOR_INVALID && nv_color_id != 0xFF)
    {
        color_id = nv_color_id;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_adv_data_update new flash has not write");
    }

    ble_adv_config->manufacturer_data[index++] = color_id;
    ble_adv_config->manufacturer_data_len = index;

    if (index > ADV_DATA_LEN_MAX)
    {
        APP_LOG_DBG(0, "ux_app_common_adv_data_update manufacturer_data_len error %d", index);
    }
}

static ble_adv_config_t ble_adv_config = {
    .user = USER_BLE_CUSTOMER_0,
    .adv_handle = BLE_CUSTOMER0_ADV_HANDLE,
    .manufacturer_data = {0},
    .manufacturer_data_len = 0,
    .service_uuid = {0},
    .service_uuid_len = 0,
    .need_service_uuid = true,
    .adv_param = NULL};

bool ux_app_common_adv_init(void)
{
    uint8_t index = 0;

    uint8_t service_uuid[16] = {
        0x68, 0x25, 0x78, 0x34, 0x73, 0x99, 0x74, 0x4E,
        0x11, 0xAE, 0xF7, 0x29, 0xA4, 0x7A, 0x52, 0x53};

    for (int i = 0; i < 16; i++)
    {
        ble_adv_config.service_uuid[index++] = service_uuid[i];
    }

    ble_adv_config.service_uuid_len = index;

    if (index > ADV_DATA_LEN_MAX)
    {
        APP_LOG_DBG(0, "ux_app_common_adv_init service_uuid_len error %d", index);
        return false;
    }

    ux_app_common_adv_data_update(&ble_adv_config);
    ux_app_ble_adv_register_update_callback(ux_app_common_adv_data_update);

    APP_LOG_DBG(0, "ux_app_common_adv_init \n");
    return ux_app_ble_adv_init(&ble_adv_config);
}