#ifndef __UX_BT_H__
#define __UX_BT_H__

#include <stdio.h>
#include "stdbool.h"
#include "ux_main.h"
#include "bt_common_define.h"


#ifdef __cplusplus
extern "C" {
#endif

#define UX_BT_DEBUG_OPEN

#ifdef UX_BT_DEBUG_OPEN
#define UX_BT_TRACE(n, s, ...)      TRACE(n, "[UX_BT]" s, ##__VA_ARGS__)
#else
#define UX_BT_TRACE(...)
#endif
#define UX_BT_MAX_MOBILE_CONNECT_NUM   8
typedef uint8_t ibrt_role_e;

typedef enum {
    TWS_ROLE_IDLE             = 0,
    TWS_ROLE_SWAP_INITIATED   = 1,
    TWS_ROLE_SWAP_COMPLETE    = 2,
    TWS_ROLE_CHANGE_REQUESTED = 3,
    TWS_ROLE_CHANGE_COMPLETE  = 4,
    TWS_ROLE_CHANGED          = 5,
    TWS_ROLE_SWAP_DISALLOW    = 6,
    TWS_ROLE_SWAP_PASSIVE     = 7,
    TWS_ROLE_UPDATE           = 8,
    TWS_ROLE_SWAP_FAILED      = 9,
} tws_role_change_state;

typedef enum {
    A2DP_PROFILE_IDLE             = 0,
    A2DP_PROFILE_CLOSED           = 1,
    A2DP_PROFILE_CONFIGURED       = 2,
    A2DP_PROFILE_OPEN             = 3,
    A2DP_PROFILE_STREAMING        = 4,
    A2DP_PROFILE_SUSPENED         = 5,
} a2dp_profile_state;

typedef enum
{
    DONOT_NEED_SWITCH = 0,
    IN_OUT_BOX,
    BAT_LEVEL_DIFF,
    TWS_RSSI_DIFF,
    EAR_ON_SWITCH,
    ROLE_SWITCH_DEFAULT,
}user_app_role_switch_reason_e;

typedef enum
{
    APP_UX_STATUS_NOT_READY = 0,
    APP_UX_STATUS_IDLE,
    APP_UX_STATUS_INCOMMING,
    APP_UX_STATUS_CALLING,
    APP_UX_STATUS_PLAYING,
}user_app_ux_status_e;

typedef struct {
    bt_bdaddr_t btaddr;                                     //设备地址
} at_mobile_address_t;

typedef struct {
    at_mobile_address_t mobbuff[UX_BT_MAX_MOBILE_CONNECT_NUM];
} at_mobile_info_t;

void ux_bt_open_box_event(void);

void ux_bt_disable_opt(void);
void ux_bt_process(uint32_t event);
void ux_bt_role_switch_process(uint32_t event);

void ux_bt_auto_poweroff_check_event(void);
uint8_t ux_bt_audio_get_device_for_user_action(void);
struct BT_DEVICE_T * ux_bt_get_device(uint8_t device_id);
#ifndef USER_STEREO_CFG
void ux_bt_enter_freeman_mode(void);
#endif
void ux_bt_clear_mobile_device_record(void);
void ux_bt_enter_ship_mode(void);
void ux_bt_disconnect_device(void);
void ux_bt_reconnect_device(void);
void ux_bt_reconnect_device_handle(void);
void ux_bt_set_tx_power_calib_flag(uint8_t grade);
uint8_t ux_bt_get_tx_power_calib_flag(void);
void ux_bt_set_tx_power_handle(uint8_t grade);
uint8_t ux_bt_get_tx_power_flag_handle(void);
void ux_bt_get_bt_mac_addr(uint8_t *btAddr);
void ux_bt_set_bt_mac_addr(uint8_t* btAddr);
void ux_bt_get_ble_mac_addr(uint8_t *bleAddr);
void ux_bt_set_ble_mac_addr(uint8_t* bleAddr);
// #ifndef SANUO
void ux_bt_set_bt_name(const char *name, int len);
// #else
// u8 ux_bt_set_bt_name(const char *name, int len);
// u8 ux_bt_set_ble_name (const char *name, int len);
// #endif
bool ux_bt_get_at_set_bt_name_flag(void);
uint8_t* ux_bt_get_bt_name(void);
uint8_t* ux_bt_get_ble_name(void);
void ux_bt_clear_reset_event(void);
void ux_bt_clear_mobile_reset_event(void);
uint8_t ux_bt_tx_power_init_value(void);
user_app_ux_status_e bt_work_status(void);
void ux_bt_get_peer_mac_address(uint8_t *address);
bool ux_bt_get_ibrt_tws_link_connected(void);
bool ux_bt_is_a2dp_connected_already(void);
bool ux_bt_is_hfp_connected_already(void);
uint8_t ux_bt_a2dp_volume_get(void);
uint8_t ux_bt_hfp_volume_get(void);
int ux_bt_get_tws_role(void);
bool ux_bt_get_bt_connect_status(void);
int ux_bt_get_bt_status(void);
bool ux_bt_refresh_adv_is_allowed(void);
int ux_bt_get_mobile_record();
void ux_bt_get_mobile_address(uint8_t num, at_mobile_info_t *at_mobile_info);
void ux_bt_enter_bt_pair_event(void);
UX_EVENT_TYPE_T ux_external_get_g_ear_event(void);
void ux_bt_handle_tws_role_switch_state(const bt_bdaddr_t *addr, tws_role_change_state state, ibrt_role_e role);
void ux_bt_set_tws_role_switch_state(tws_role_change_state state);
tws_role_change_state ux_bt_get_tws_role_switch_state(void);
void ux_bt_handle_a2dp_state_change(const bt_bdaddr_t *addr, a2dp_profile_state state);
void factory_app_bt_set_access_mode(uint8_t mode);
void user_open_box_reconnect_timer_start(void);
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
void ux_bt_proactively_reconnect_devices(void);
void ux_bt_proactively_reconnect_timer_start(void);
void ux_bt_proactively_reconnect_timer_stop(void);
void ux_bt_proactively_reconnect_send_state(uint32_t msg_id);
void ux_bt_proactively_reconnect_init(void);

/*
*true---enter pairing
*false---disallow enter pairing
*/
void ux_update_enter_pairing_on_reconnect_mobile_failed_config(bool enter_pairing);
void ux_set_in_box(bool is_in_box);
bool ux_get_in_box(void);
void ux_reconn_mobile(void);
void ux_enter_pairing_on_mobile_disconnect(uint8_t reason);
void ux_sync_reconn_mobile(void);
#endif
#ifdef __cplusplus
}
#endif
#endif


