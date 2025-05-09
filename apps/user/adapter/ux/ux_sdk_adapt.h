#ifndef __UX_SDK_ADAPT_H__
#define __UX_SDK_ADAPT_H__

#include <stdio.h>
#include "app_tws_ibrt.h"
#include "app_ibrt_middleware.h"
#include "bts_core_type.h"

#ifdef __cplusplus
extern "C" {
#endif

ibrt_role_e ux_tws_get_ibrt_role(const bt_bdaddr_t *p_bd_addr);
int ux_app_ibrt_if_keyboard_notify_v2(bt_bdaddr_t *remote, APP_KEY_STATUS *status, void *param);
bool ux_app_tws_ibrt_tws_link_connected(void);
HFCALL_MACHINE_ENUM ux_app_get_hfcall_machine(void);
int ux_app_hfp_siri_voice(bool en);
void ux_set_open_siri_flag(int siri_flag);
void ux_a2dp_handleKey(uint8_t a2dp_key);
void ux_hfp_handle_key(uint8_t hfp_key);
void ux_app_bt_volumeup(void);
void ux_app_bt_volumedown(void);
void ux_app_ui_role_switch(uint8_t reason);
uint8_t ux_app_get_bes_ota_state(void);
TWS_UI_ROLE_E ux_app_ui_get_current_role(void);
bool ux_btapp_hfp_is_call_active(void);
bool ux_app_ui_role_switch_ongoing(void);
uint8 ux_app_get_bes_status(void);
uint8_t* ux_app_datapath_server_get_peer_resolved_address(void);
void ux_app_ibrt_if_set_a2dp_current_abs_volume(int device_id, uint8_t volume);
bool ux_btapp_has_mobile_link_connected(void);
bool ux_btapp_has_snoop_link_connected(void);
int ux_btapp_hfp_incoming_calls(void);
bool ux_btapp_hfp_is_sco_active(void);
bool ux_btapp_a2dp_is_music_ongoing(void);

#ifdef __cplusplus
}
#endif

#endif /* __UX_SDK_ADAPT_H__ */

