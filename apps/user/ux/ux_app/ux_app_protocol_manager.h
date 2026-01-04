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
/*file: ux_app_protocol_manager.h*/
/*brief: 调度层 可以调用业务层的接口比如电量组包，不要直接调用功能层接口，封装的接口可供业务层和其它模块使用如BT/Audio*/

#ifndef UX_APP_PROTOCOL_MANAGER_H
#define UX_APP_PROTOCOL_MANAGER_H

#include "hal_trace.h"
#include "ux_key.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_LOG_DBG(n, s, ...) REL_TRACE(n, "[APP_DBG]" s, ##__VA_ARGS__)
#define APP_LOG_DUMP(buf, cnt)        \
    do                                \
    {                                 \
        TRACE_NOCRLF(0, "[APP_DBG]"); \
        DUMP8("%02x ", buf, cnt);     \
    } while (0)

#define BT_ADDR_STR_LEN 18

typedef bool (*ux_app_protocol_init_func_t)(void);

typedef struct
{
    ux_app_protocol_init_func_t spp_client_init;
    ux_app_protocol_init_func_t gatt_service_init;
    ux_app_protocol_init_func_t ble_adv_init;
} ux_app_protocol_interface_t;

typedef struct
{
    bt_bdaddr_t target_addr;
    bool is_connect_operation; // true: 连接操作, false: 断连操作
    bool timer_active;
} device_connect_timer_ctx_t;

extern bool g_ux_app_gatt_sync_enabled;

void ux_app_protocol_manager_init(void);
bool ux_app_protocol_manager_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);
bool ux_app_protocol_manager_print_bt_addr(const bt_bdaddr_t *addr, char *buffer, size_t buffer_size);
void ux_app_protocol_manager_print_all_device_info(void);
void ux_app_protocol_manager_start_timer_print_info(void);
bool ux_app_protocol_manager_is_mobile_link_connected(void);

bool ux_app_protocol_manager_is_spp_connected_by_addr(bt_bdaddr_t *addr);
bool ux_app_protocol_manager_is_gatt_connected_by_addr(bt_bdaddr_t *addr);
bool ux_app_protocol_manager_is_spp_connected(bt_bdaddr_t *addr);
bool ux_app_protocol_manager_is_gatt_connected(bt_bdaddr_t *addr);
bool ux_app_protocol_manager_is_app_connected(bt_bdaddr_t *addr);
bt_bdaddr_t ux_app_protocol_manager_get_remote_gatt_addr(void);

void ux_app_protocol_manager_gatt_sync_restore(void);
void ux_app_protocol_manager_gatt_sync_set_enabled(bool enabled);

bool ux_app_protocol_manager_is_in_call(void);
void ux_app_protocol_manager_printf_user_key_info(void);
void ux_app_protocol_manager_reverse_addr(uint8_t *addr);
void ux_app_protocol_manager_reverse_addr_safe(const uint8_t *src, uint8_t *dst);
void ux_app_protocol_manager_queue_clear(void);

bool ux_app_protocol_manager_notify_battery_level(void);
bool ux_app_protocol_manager_notify_left_battery_level(void);
bool ux_app_protocol_manager_notify_right_battery_level(void);
bool ux_app_protocol_manager_notify_box_battery_level(void);
bool ux_app_protocol_manager_notify_anc_mode(void);
bool ux_app_protocol_manager_notify_spatial_sound(void);
bool ux_app_protocol_manager_notify_tone_language(void);
bool ux_app_protocol_manager_notify_eq_mode(void);
bool ux_app_protocol_manager_notify_dynamic_eq(void);
bool ux_app_protocol_manager_notify_dynamic_sound(void);
bool ux_app_protocol_manager_notify_paired_list(void);
bool ux_app_protocol_manager_notify_pumpwater(void);
bool ux_app_protocol_manager_notify_find_earbuds(uint8_t ear_side);
bool ux_app_protocol_manager_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success);
bool ux_app_protocol_manager_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success);
bool ux_app_protocol_manager_notify_multipoint_switch(void);
bool ux_app_protocol_manager_notify_device_mac(void);
void ux_app_protocol_manager_notify_ota_failed(void);
void ux_app_protocol_manager_notify_ota_transfer_finish(bool success);
bool ux_app_protocol_manager_notify_send_firmware_size_version(void);
bool ux_app_protocol_manager_notify_low_latency_switch(void);
bool ux_app_protocol_manager_notify_ldac_switch(void);
bool ux_app_protocol_manager_notify_button(key_event gesture);
bool ux_app_protocol_manager_notify_factory_reset(void);
bool ux_app_protocol_manager_notify_bt_state(bool is_connected);
bool ux_app_protocol_manager_notify_wear_check_switch(void);
bool ux_app_protocol_manager_notify_battery_saver_mode(void);
bool ux_app_protocol_manager_notify_adaptive_switch(void);
bool ux_app_protocol_manager_notify_call_switch(void);

bool ux_app_protocol_manager_ota_start(uint32_t total_size);
bool ux_app_protocol_manager_ota_data(uint8_t *data, uint32_t length);
bool ux_app_protocol_manager_ota_verify(void);
bool ux_app_protocol_manager_ota_apply(void);
bool ux_app_protocol_manager_ota_reset_env(void);
void ux_app_protocol_manager_ota_reset_all_env(void);
void ux_app_protocol_manager_reset(void);
void ux_app_protocol_manager_ota_data_recv(uint8_t *buf, uint16_t len);
void ux_app_protocol_manager_ota_timeout_handler(void);
bool ux_app_protocol_manager_ota_is_in_progress(void);

void ux_app_protocol_manager_refresh_adv_state(void);
void ux_app_protocol_manager_stop_adv(void);
void ux_app_protocol_manager_role_switch_cycle(void);
int ux_app_protocol_manager_get_build_date(uint8_t *buildDate, uint32_t maxLen);

bool ux_app_protocol_manager_connect_mobile(bt_bdaddr_t *addr, uint8_t retry_count);
bool ux_app_protocol_manager_disconnect_mobile(bt_bdaddr_t *addr);
void ux_app_protocol_manager_delete_device_record_by_mac(uint8_t *mac_address);
void ux_app_protocol_manager_mobile_connection_cb(bt_bdaddr_t *addr, bool is_connected, uint8_t profile_mask);
void ux_app_protocol_manager_start_device_connect_timer(bt_bdaddr_t *addr, bool is_connect);
void ux_app_protocol_manager_stop_device_connect_timer(void);
void ux_app_protocol_manager_device_connect_timeout_handler(void);
#ifdef __cplusplus
}
#endif

#endif // UX_APP_PROTOCOL_MANAGER_H
