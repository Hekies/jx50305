/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "math.h"
#include "cmsis_os.h"
#include "bt.h"
#include "earbud_ux_api.h"
#include "app_bt.h"
#include "app_tws_ibrt.h"
#include "besaud_api.h"
#include "hal_trace.h"
#include "nvrecord_env.h"
#include "nvrecord_fp_account_key.h"
#include "app_ibrt_nvrecord.h"
#include "btapp.h"
#include "app_factory.h"
#include "apps.h"
#include "bes_gap_api.h"
#include "app_btgatt.h"
#include "app_audio_active_device_manager.h"
#include "app_ui_api.h"
#include "app_hfp.h"
#include "audio_trigger_a2dp.h"
#include "bts_core_if.h"
#include "bts_tws_if.h"
#include "bts_bt_if.h"
#include "bts_ibrt_if.h"
#include "bts_core_if.h"
#include "bts_bt_conn.h"
#include "ux_bt.h"
extern HFCALL_MACHINE_ENUM app_get_hfcall_machine(void);

#ifndef USER_STEREO_CFG

#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_customif_cmd.h"

static tws_msg_receive_callback_t tws_msg_receive_callback = NULL;
#endif

#ifdef PRODUCT_LAVA
#include "ux_key.h"
#include "system.h"
#endif

#if 1
#include "audio_policy.h"
#endif

static bool bt_init_state = 0;
void bt_init_state_set(void)
{
    bt_init_state = true;
}

bool bt_init_state_get(void)
{
    return bt_init_state;
}

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
bool bt_get_ble_gatt_connect(void)
{
	if(bes_ble_gap_is_connection_on(0) == false && bes_ble_gap_is_connection_on(1) == false 
		 && app_btgatt_is_connected_by_conidx(0) == false && app_btgatt_is_connected_by_conidx(1) == false)
	{
		return false;
	}
	return true;
}



bool bt_get_ble_condix_connect(uint8_t condix)
{
	if(condix == 0 || condix == 1)
	{
		return app_btgatt_is_connected_by_conidx(condix);
	}else
	{
		return bes_ble_gap_is_connection_on(condix);
	}
}
#endif

#ifndef USER_STEREO_CFG

void tws_data_send(uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "%s, %d", __func__, length);
    if (p_buff == NULL)
    {
        return;
    }
    if (length == 0)
    {
        return;
    }
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_USER_DATA_SYNC, p_buff, length);
}

extern void ux_userdata_sync_rev_handler(uint8_t* Buff, uint16_t length);

void tws_data_receive_handle(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "%s, %x %d", __func__, (uint32_t)p_buff, length);
    if (p_buff == NULL)
    {
        return;
    }
    if (length < 3)
    {
        return;
    }

    uint16_t len = 0;
    len = (uint16_t)(*(p_buff + 1) << 8) | *(p_buff + 2);
    if (len != (length - 3))
    {
        return;
    }
    ux_userdata_sync_rev_handler(p_buff + 3, len);
}

void tws_msg_send(uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "%s, %d", __func__, length);
    if (p_buff == NULL) {
        return;
    }
    if (length == 0) {
        return;
    }
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_USER_MSG_SYNC, p_buff, length);
}

void tws_msg_send_handle(uint16_t cmdcode, uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "%s, %d", __func__, length);
    if (p_buff == NULL) {
        return;
    }
    if (length == 0) {
        return;
    }
    
}
void tws_msg_receive_handle(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
    TRACE(0, "%s, %x %d", __func__, (uint32_t)p_buff, length);
    if (p_buff == NULL) {
        return;
    }
    if (length == 0) {
        return;
    }
    
    if (tws_msg_receive_callback != NULL) {
        tws_msg_receive_callback(p_buff, length);
    }
}
void tws_msg_rsp_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(0, "%s, %d", __func__, length);
    if (p_buff == NULL) {
        return;
    }
    if (length == 0) {
        return;
    }
}
void tws_msg_rsp_timeout_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(0, "%s, %d", __func__, length);
    if (p_buff == NULL) {
        return;
    }
    if (length == 0) {
        return;
    }
}

void tws_msg_receive_ind_cb(tws_msg_receive_callback_t cb)
{
    tws_msg_receive_callback = cb;
}

uint8_t bt_tws_is_connected(void)
{
    return btif_besaud_is_connected();
}
#endif

int bt_ibrt_nvrecord_get_mobile_record(void)
{
	btif_device_record_t record = {0};
    int paired_dev_count = nv_record_get_paired_dev_count();
	int mobile_record_cnt = 0;
	
	TRACE(0,"%s-->paired_dev_count[%d]!!!",__func__, paired_dev_count);
    for (int i = paired_dev_count - 1; i >= 0; --i)
    {
        nv_record_enum_dev_records(i, &record);
		DUMP8("%02x ",record.bdAddr.address, 6);
        if (MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr(&record.bdAddr))
        {
        	mobile_record_cnt++;
        }
    }
	return mobile_record_cnt;
}

int bt_ibrt_nvrecord_get_peer_record(void)
{
	int paired_dev_count = nv_record_get_paired_dev_count();
	int paired_dev_mobile_count = bt_ibrt_nvrecord_get_mobile_record();
	return paired_dev_count - paired_dev_mobile_count;
}

bool bt_is_in_pairing_mode(void)
{
	return (app_ibrt_if_is_earbud_in_pairing_mode() || app_ui_is_enter_pairing_mode());
}

bool bt_enter_bt_pair_is_allowed(void)
{
	ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
	
	if(p_ibrt_ctrl->nv_role == 0xff || bt_is_in_pairing_mode()) {
		return false;
	}

	return true;
}

uint8_t  bt_is_in_factory_mode(void)
{
    return (uint8_t)app_factorymode_get();
}
void bt_enter_bt_pair_event(void)
{
#ifdef TEST_VERSION
    return;
#endif
    if (bt_get_tws_role() != TWS_SLAVE_ROLE) {
        app_ibrt_if_event_entry(APP_UI_EV_TWS_PAIRING);
#ifdef PRODUCT_LAVA
        user_play_pairing_tone_timer_start();
#endif
    }
}

#ifdef PRODUCT_LAVA
void ux_check_play_pairing_tone_on_box_open(void)
{
    TRACE(0,"%s", __func__);
    if(bt_ibrt_nvrecord_get_mobile_record() == 0 && bt_is_in_pairing_mode())
    {
        if (bt_get_tws_role() != TWS_SLAVE_ROLE)
        {
            user_play_pairing_tone_timer_start();
        }
    }
}
#endif

void bt_enter_open_box_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
	app_ibrt_if_event_entry(APP_UI_EV_CASE_OPEN);

	if(bt_ibrt_nvrecord_get_peer_record() == 0 && bt_ibrt_nvrecord_get_mobile_record() == 0) {
        if (bt_get_tws_role() != TWS_SLAVE_ROLE) {
            app_ibrt_if_event_entry(APP_UI_EV_TWS_PAIRING);
        }
	}
#ifdef PRODUCT_LAVA
    user_timer_ctrl_stop((uint32_t)ux_check_play_pairing_tone_on_box_open);
    user_timer_ctrl_start(1000, (uint32_t)ux_check_play_pairing_tone_on_box_open, 0, 0, 0);
#endif
}

void bt_enter_close_box_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
	app_ibrt_if_event_entry(APP_UI_EV_CASE_CLOSE);
}

void bt_enter_put_out_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
#ifdef PRODUCT_PM136
    ux_set_in_box(false);
#endif
	app_ibrt_if_event_entry(APP_UI_EV_UNDOCK);
}

void bt_enter_put_in_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
	app_ibrt_if_event_entry(APP_UI_EV_DOCK);
}

void bt_enter_wear_on_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
	//app_ibrt_if_event_entry(APP_UI_EV_WEAR_UP);
}

void bt_enter_wear_off_event(void)
{
	if (bt_is_in_factory_mode()) {
		return;
	}
	//app_ibrt_if_event_entry(APP_UI_EV_WEAR_DOWN);
}

TWS_ROLE_TYPE_T bt_get_tws_role(void)
{
    if (bts_core_get_ui_role() == IBRT_MASTER) {
        return TWS_MASTER_ROLE;
    } else if (bts_core_get_ui_role() == IBRT_SLAVE) {
        return TWS_SLAVE_ROLE;
    } else {
        return TWS_UNKNOW_ROLE;
    }
}

btif_connection_role_t bt_get_local_tws_role(void)
{
    return bts_tws_if_get_local_tws_role();
}




bool bt_get_ibrt_conn_is_slave_for_a2dp(void)
{
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote)) {
        return true;
    }

    return false;
}

bool bt_get_ibrt_is_role_switch_on(void)
{
    return app_ibrt_if_is_tws_role_switching();
}

BT_STATUS_TYPE_T bt_get_bt_status(void)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();

    if (app_ibrt_if_is_earbud_in_pairing_mode() || app_ui_is_enter_pairing_mode()) {
        return BT_PAIRING_STATUS;
    } else if (bts_bt_if_has_any_dev_link_connected() || bts_ibrt_if_is_ibrt_link_connected((&p_mobile_info->mobile_addr))) {
        return BT_CONNECTED_STATUS;
    }
    return BT_IDLE_STATUS;
}

int ux_bt_at_get_bt_status(void)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();

    if (app_ibrt_if_is_earbud_in_pairing_mode() || app_ui_is_enter_pairing_mode()) {
        if(bt_ibrt_nvrecord_get_mobile_record() == 0) {
            return 3;
        }
        return 1;
    } 
    else if (bts_bt_if_has_any_dev_link_connected() || bts_ibrt_if_is_ibrt_link_connected((&p_mobile_info->mobile_addr))) {
        return 2;
    }
    return 0;
}

uint8_t ux_bt_at_get_mobile_record(void)
{
    return bt_ibrt_nvrecord_get_mobile_record();
}

void ux_bt_at_get_mobile_address(uint8_t num, bt_bdaddr_t *address)
{
    btif_device_record_t record = {0};
    nv_record_enum_dev_records(num, &record);
    memcpy(address->address, record.bdAddr.address, sizeof(address->address));
}

bool bt_get_bt_connect_status(void)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();

    if (bts_bt_if_has_any_dev_link_connected() || bts_ibrt_if_is_ibrt_link_connected((&p_mobile_info->mobile_addr))) {
        return true;
    }

    return false;
}

void bt_get_local_mac_address(uint8_t *address)
{
    memcpy(address, bt_get_local_address(), 6);
}

void bt_get_local_ble_address(uint8_t *address)
{
    memcpy(address, bt_get_ble_local_address(), 6);
}

void bt_set_tws_mac_address(uint8_t role, uint8_t *address)
{
    if (role == TWS_MASTER_ROLE) {
        nv_record_update_ibrt_info(IBRT_MASTER,(bt_bdaddr_t *)address);
    } else {
        nv_record_update_ibrt_info(IBRT_SLAVE,(bt_bdaddr_t *)address);
    }
}

#if 1
void app_ibrt_nvrecord_delete_all_bt_pairing_record(void)
{
    btif_device_record_t record = {0};
    int paired_dev_count = nv_record_get_paired_dev_count();

    for (int i = paired_dev_count - 1; i >= 0; --i)
    {
        nv_record_enum_dev_records(i, &record);
        nv_record_ddbrec_delete(&record.bdAddr);
    }
}
#endif

void bt_clear_all_device_record(uint8_t mode)
{
	struct BT_DEVICE_T *curr_device = NULL;
	for (int i = 0; i < BT_DEVICE_NUM; ++i) {
		curr_device = app_bt_get_device(i);
		if (curr_device->acl_is_connected) {
			bts_bt_sink_conn_disconnect_connection(app_bt_get_remote_dev_by_handle(curr_device->acl_conn_hdl));
		}
	}
#ifdef GFPS_ENABLED
    nv_record_fp_account_key_delete();
#endif
#if 1
    app_ibrt_nvrecord_delete_all_bt_pairing_record();
#endif
    if (mode == FREE_MAN_MODE_CLEAR_RECORD) {
        nv_record_ddbrec_clear_all_bt_paired_list(true);
        nv_record_flash_flush();
        nv_record_rebuild(NV_REBUILD_SDK_ONLY);
    } else if (mode == TWS_AND_BT_CLEAR_RECORD) {
        nv_record_ddbrec_clear_all_bt_paired_list(false);
        nv_record_flash_flush();
        nv_record_rebuild(NV_REBUILD_SDK_ONLY);
    } else if (mode == ONLY_BT_CLEAR_RECORD) {
        app_ibrt_nvrecord_delete_all_mobile_record();
        nv_record_flash_flush();
    }
}

uint8_t bt_conn_get_ui_role(void)
{
    return bts_core_get_ui_role();
}

bool bt_get_ibrt_tws_link_connected(void)
{
    return bts_tws_if_is_tws_link_connected();
}

bool bt_get_call_is_idle(void)
{
    HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();
    
    if (hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE || hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE) {
        return true;
    }
    return false;
}

uint8_t bt_get_local_volume(void)
{
    uint8_t local_volume = 0;
    uint8_t device_id = app_bt_audio_get_device_for_user_action();
    if (bt_get_call_is_idle()) {
        local_volume = a2dp_volume_local_get(device_id);
    } else {
        local_volume = hfp_volume_local_get(device_id);
    }

    return local_volume;
}

void bt_ibrt_middleware_set_side(bool is_right)
{
    if (is_right) {
        bts_tws_if_set_local_side(EAR_SIDE_RIGHT);
    } else {
        bts_tws_if_set_local_side(EAR_SIDE_LEFT);
    }
}

void bt_disconnect_inactive_device(void)
{
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    struct BT_DEVICE_T* active_device = NULL;
    uint8_t connected_mobile_num = bts_bt_if_get_dev_connected_list(mobile_addr_list);
    uint8_t active_device_id = app_audio_adm_get_bt_active_device();

    TRACE(0,"%s ---->connected_mobile_num=%d active_device_id=%d",__func__,connected_mobile_num, active_device_id);
    if(connected_mobile_num == BT_DEVICE_NUM) {
        active_device = app_bt_get_device(active_device_id);

        if (active_device == NULL) {
            TRACE(0,"active_device is NULL !!!");
            return;
        }

        for(uint8_t index = 0;index < BT_DEVICE_NUM;index++)
        {
            if(memcmp((uint8_t*)&active_device->remote.address[0], &mobile_addr_list[index].address[0], BD_ADDR_LEN)) {
                TRACE(0,"%s ---->disconnected_mobile[%d]",__func__,index);
                app_ui_send_mobile_disconnect_event(&mobile_addr_list[index]);
                break;
            }
        }
    }
}

HFCALL_MACHINE_ENUM bt_get_hfcall_machine(void)
{
    return app_get_hfcall_machine();
}

bool bt_is_hfp_connected_byaddr(bt_bdaddr_t *remote_addr)
{
    if (remote_addr == NULL) {
        return false;
    }
	return app_bt_is_hfp_connected_byaddr(remote_addr);
}

bool bt_is_a2dp_connected_byaddr(bt_bdaddr_t *remote_addr)
{
    if (remote_addr == NULL) {
        return false;
    }
	return app_bt_is_a2dp_connected_byaddr(remote_addr);
}

struct BT_DEVICE_T* bt_get_device_info(int id)
{
	return app_bt_get_device(id);
}

#ifdef FIRMWARE_REV
void bt_get_system_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3)
{
	system_get_info(fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
}
#endif

int bt_get_paired_dev_count(void)
{
	return nv_record_get_paired_dev_count();
}

ibrt_link_type_e bt_get_link_type_by_addr(bt_bdaddr_t *p_addr)
{
	return app_tws_ibrt_get_link_type_by_addr(p_addr);
}

void bt_change_mode(bool connect_type)
{
	app_ui_change_mode(1, connect_type, NULL);
}

void bt_choice_mobile_connect(const bt_bdaddr_t* bt_addr, uint8_t try_count)
{
	app_ibrt_if_connect_mobile_device(bt_addr, try_count);
}

void bt_disconnet_moblie_device(const bt_bdaddr_t* remote_addr)
{
	app_ibrt_if_disconnect_mobile_device(remote_addr);
}

void bt_update_battery_level(uint8_t level)
{
    if (app_is_stack_ready())
    {
#if defined(SUPPORT_BATTERY_REPORT) || defined(SUPPORT_HF_INDICATORS)
#if defined(IBRT)
        uint8_t hfp_device = app_bt_audio_get_curr_hfp_device();
        struct BT_DEVICE_T *curr_device = app_bt_get_device(hfp_device);
        if (curr_device->hf_conn_flag)
        {
            app_hfp_set_battery_level(level);
        }
#elif defined(BT_HFP_SUPPORT)
        app_hfp_set_battery_level(level);
#endif
#else
        TRACE(1,"[%s] Can not enable SUPPORT_BATTERY_REPORT", __func__);
#endif
        bes_bt_osapi_notify_evm();
    }
}

bool bt_is_a2dp_connected_already(void)
{
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t connected_mobile_num = bts_bt_if_get_dev_connected_list(mobile_addr_list);
    
    TRACE(0,"%s ---->connected_mobile_num[%d]",__func__,connected_mobile_num);

    for (uint8_t index = 0; index < connected_mobile_num; index++)
    {
        if (app_bt_is_a2dp_connected_byaddr(&mobile_addr_list[index])) {
            return true;
        }
    }

    return false;
}

bool bt_is_hfp_connected_already(void)
{
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t connected_mobile_num = bts_bt_if_get_dev_connected_list(mobile_addr_list);
    
    TRACE(0,"%s ---->connected_mobile_num[%d]",__func__,connected_mobile_num);

    for (uint8_t index = 0; index < connected_mobile_num; index++)
    {
        if (app_bt_is_hfp_connected_byaddr(&mobile_addr_list[index])) {
            return true;
        }
    }

    return false;
}

uint8_t bt_a2dp_volume_get(void)
{
    uint8_t active_device_id = app_audio_adm_get_bt_active_device();

    return a2dp_volume_local_get(active_device_id);
}

uint8_t bt_hfp_volume_get(void)
{
    uint8_t active_device_id = app_audio_adm_get_bt_active_device();

    return hfp_volume_get(active_device_id);
}

void bt_set_support_steal_connection_flag(bool flag)
{
    app_ui_config_t* config = app_ui_get_config();
    TRACE(0,"bt_set_support_steal_connection_flag: [%d]--->[%d]\n", config->support_steal_connection, flag);
    config->support_steal_connection = flag;
}

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
void bt_exit_pairing_mode(void)
{
    app_ui_exit_pairing_mode_ext_interface();
}
#endif

bool bt_device_record_linkKey_is_null(uint8_t id)
{
    struct BT_DEVICE_T* bt_device = NULL;
    nvrec_btdevicerecord *bt_record = NULL;
    uint8_t linkKey[BTIF_LINK_KEY_SIZE] = {0};

    bt_device = app_bt_get_device(id);
    if (bt_device == NULL) {
        TRACE(0,"bt_device is NULL !!!");
        return true;
    }
    app_ibrt_nvrecord_find(&bt_device->remote, &bt_record);
    if (bt_record == NULL) {
        TRACE(0,"bt_record is NULL !!!");
        return true;
    }
    DUMP8("%02x ",bt_record->record.linkKey, BTIF_LINK_KEY_SIZE);

    if (!memcmp((uint8_t*)&bt_record->record.linkKey, &linkKey, BTIF_LINK_KEY_SIZE)) {
        TRACE(0,"bt_device_record_linkKey_is_null\n");
        return true;
    }

    return false;
}

void bt_hfp_send_at_cmd(const char *cmd)
{
    app_hfp_send_at_command(cmd);
}

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
bool bt_get_sync_audio_mismatch_onprocess_flag(void)
{
    return app_bt_tws_ibrt_sync_audio_mismatch_onprocess_flag();
}
#endif