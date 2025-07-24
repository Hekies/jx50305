#ifndef __BT_H__
#define __BT_H__

#include "hal_trace.h"
#include <stdio.h>
#include <string.h>
#include "bt_common_define.h"
#include "app_tws_ibrt.h"
#include "btapp.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef FIRMWARE_REV
void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3);
#endif

typedef enum {
    TWS_MASTER_ROLE,
    TWS_SLAVE_ROLE,
    TWS_UNKNOW_ROLE,
}TWS_ROLE_TYPE_T;

typedef enum {
    BT_IDLE_STATUS,
    BT_PAIRING_STATUS,
    BT_CONNECTED_STATUS,
    TWS_PAIRING_STATUS,
}BT_STATUS_TYPE_T;

typedef enum {
    FREE_MAN_MODE_CLEAR_RECORD,
    TWS_AND_BT_CLEAR_RECORD,
    ONLY_BT_CLEAR_RECORD,
}BT_CLEAR_RECORD_TYPE_T;


void bt_init_state_set(void);
bool bt_init_state_get(void);

uint8_t  bt_is_in_factory_mode(void);
bool bt_is_in_pairing_mode(void);
bool bt_enter_bt_pair_is_allowed(void);
TWS_ROLE_TYPE_T bt_get_tws_role(void);
btif_connection_role_t bt_get_local_tws_role(void);
bool bt_get_ibrt_conn_is_slave_for_a2dp(void);
bool bt_get_ibrt_is_role_switch_on(void);
BT_STATUS_TYPE_T bt_get_bt_status(void);
bool bt_get_bt_connect_status(void);
uint8_t bt_tws_is_connected(void);
void bt_get_local_mac_address(uint8_t *address);
void bt_get_local_ble_address(uint8_t *address);
void bt_set_tws_mac_address(uint8_t role, uint8_t *address);

void bt_enter_bt_pair_event(void);
void bt_enter_open_box_event(void);
void bt_enter_close_box_event(void);
void bt_enter_put_out_event(void);
void bt_enter_put_in_event(void);
void bt_enter_wear_on_event(void);
void bt_enter_wear_off_event(void);
void bt_clear_all_device_record(uint8_t mode);

#ifndef USER_STEREO_CFG

typedef void (*tws_msg_receive_callback_t)(uint8_t* p_buff, uint16_t length);

void tws_data_send(uint8_t* p_buff, uint16_t length);
void tws_data_receive_handle(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length);
void tws_msg_send(uint8_t* p_buff, uint16_t length);
void tws_msg_send_handle(uint16_t cmdcode, uint16_t rsp_seq, uint8_t* p_buff, uint16_t length);
void tws_msg_receive_handle(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length);
void tws_msg_rsp_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void tws_msg_rsp_timeout_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void tws_msg_receive_ind_cb(tws_msg_receive_callback_t cb);
#endif

uint8_t bt_conn_get_ui_role(void);
bool bt_get_ibrt_tws_link_connected(void);
bool bt_get_call_is_idle(void);
uint8_t bt_get_local_volume(void);
void bt_ibrt_middleware_set_side(bool is_right);
void bt_disconnect_inactive_device(void);
HFCALL_MACHINE_ENUM bt_get_hfcall_machine(void);
bool bt_is_hfp_connected_byaddr(bt_bdaddr_t *remote_addr);
bool bt_is_a2dp_connected_byaddr(bt_bdaddr_t *remote_addr);
struct BT_DEVICE_T* bt_get_device_info(int id);
#ifdef FIRMWARE_REV
void bt_get_system_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3);
#endif
int bt_get_paired_dev_count(void);
ibrt_link_type_e bt_get_link_type_by_addr(bt_bdaddr_t *p_addr);
void bt_change_mode(bool connect_type);
void bt_choice_mobile_connect(const bt_bdaddr_t* bt_addr, uint8_t try_count);
void bt_disconnet_moblie_device(const bt_bdaddr_t* remote_addr);
void bt_update_battery_level(uint8_t level);
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
bool bt_get_ble_gatt_connect(void);
#endif
bool bt_is_a2dp_connected_already(void);
bool bt_is_hfp_connected_already(void);
uint8_t bt_a2dp_volume_get(void);
uint8_t bt_hfp_volume_get(void);
void bt_set_support_steal_connection_flag(bool flag);
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
void bt_exit_pairing_mode(void);
#endif
bool bt_device_record_linkKey_is_null(uint8_t id);
int ux_bt_at_get_bt_status(void);
int bt_ibrt_nvrecord_get_mobile_record(void);
uint8_t ux_bt_at_get_mobile_record(void);
void ux_bt_at_get_mobile_address(uint8_t num, bt_bdaddr_t *address);
void bt_hfp_send_at_cmd(const char *cmd);
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
bool bt_get_ble_condix_connect(uint8_t condix);
bool bt_get_sync_audio_mismatch_onprocess_flag(void);
#endif
#ifdef SDK_WITH_USER_PROGRAM
int bt_ibrt_nvrecord_get_mobile_record(void);
#endif
#ifdef __cplusplus
}
#endif
#endif


