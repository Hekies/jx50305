#include "app_tws_ibrt.h"
#include "app_ibrt_internal.h"
#include "app_hfp.h"
#include "btapp.h"
#include "app_bt.h"
#include "ota_control.h"
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
#include "ble_datapath_server.h"
#else
#include "ble_datapath.h"
#endif
#include "earbud_profiles_api.h"
#include "app_a2dp.h"
#include "bts_core_if.h"
#include "bts_tws_if.h"
#include "bts_bt_conn.h"
#include "earbud_ux_api.h"

// Function to get the IBR-T role of the device
ibrt_role_e ux_tws_get_ibrt_role(const bt_bdaddr_t *p_bd_addr)
{
    ibrt_role_e role = bts_bt_sink_conn_get_ibrt_role(p_bd_addr);
    return role;
}

int ux_app_ibrt_if_keyboard_notify_v2(bt_bdaddr_t *remote, APP_KEY_STATUS *status, void *param)
{
    return app_ibrt_if_keyboard_notify_v2(remote, status, param);
}

bool ux_app_tws_ibrt_tws_link_connected()
{
    return (bts_tws_if_is_tws_link_connected() && bes_bt_tws_besaud_is_connected());
}

HFCALL_MACHINE_ENUM ux_app_get_hfcall_machine()
{
    return app_get_hfcall_machine();
}

int ux_app_hfp_siri_voice(bool en)
{
    return app_hfp_siri_voice(en);
}

#ifdef SUPPORT_SIRI
extern int open_siri_flag;
#endif

void ux_set_open_siri_flag(int siri_flag)
{
    open_siri_flag = siri_flag;
}

void ux_a2dp_handleKey(uint8_t a2dp_key)
{
    a2dp_handleKey(a2dp_key);
}

void ux_hfp_handle_key(uint8_t hfp_key)
{
    hfp_handle_key(hfp_key);
}

void ux_app_bt_volumeup()
{
    app_bt_volumeup();
}

void ux_app_bt_volumedown()
{
    app_bt_volumedown();
}

void ux_app_ui_role_switch(uint8_t reason)
{
    app_ibrt_if_customer_role_switch();
}

uint8_t ux_app_get_bes_ota_state()
{
    return app_get_bes_ota_state();
}

TWS_UI_ROLE_E ux_app_ui_get_current_role()
{
    return bts_core_get_ui_role();
}

bool ux_btapp_hfp_is_call_active()
{
    return btapp_hfp_is_call_active();
}

bool ux_app_ui_role_switch_ongoing()
{
    return app_ui_role_switch_ongoing();
}

uint8 ux_app_get_bes_status(void)
{
	return app_get_bes_ota_state();
}

extern uint8_t* app_datapath_server_get_peer_resolved_address(void);
uint8_t* ux_app_datapath_server_get_peer_resolved_address(void)
{
	return app_datapath_server_get_peer_resolved_address();
}

void ux_app_ibrt_if_set_a2dp_current_abs_volume(int device_id, uint8_t volume)
{
    app_ibrt_if_set_a2dp_current_abs_volume(device_id, volume);
}

bool ux_btapp_has_mobile_link_connected(void)
{
    return app_bt_ibrt_has_mobile_link_connected();
}

bool ux_btapp_has_snoop_link_connected(void)
{
    return app_bt_ibrt_has_snoop_link_connected();
}

int ux_btapp_hfp_incoming_calls(void)
{
    return btapp_hfp_incoming_calls();
}

bool ux_btapp_hfp_is_sco_active(void)
{
    return btapp_hfp_is_sco_active();
}

bool ux_btapp_a2dp_is_music_ongoing(void)
{
    return a2dp_is_music_ongoing();
}
