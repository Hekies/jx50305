#ifndef __TWS_MSG_SYNC_H__
#define __TWS_MSG_SYNC_H__

#include <stdio.h>


#ifdef __cplusplus
extern "C" {
#endif

#ifndef USER_STEREO_CFG

typedef void (*tws_msg_process_t)(uint8_t* p_buff, uint16_t length);
typedef void (*tws_msg_send_t)(void);
typedef void (*tws_msg_init_t)(void);

typedef enum{
    TWS_MSG_BATTERY = 0,
    TWS_MSG_EAR_STATUS,
    TWS_MSG_ROLE_SW,
    TWS_MSG_ANC,
    TWS_MSG_TONE,
    TWS_MSG_APP,
    TWS_MSG_AUTO_PLAY,
    TWS_MSG_EAR_LEAK,
    TWS_MSG_BT_STATUS,
    TWS_MSG_RESTORE_FACTORY,
	TWS_MSG_SYNC_DATA,
	TWS_MSG_SYNC_VERSION,
	TWS_POWEROFF_SYNC,
	TWS_GSENSOR_SIDE_SYNC,
#ifdef SDK_WITH_USER_PROGRAM
#ifdef DOLBY_AUDIO_DAW_ENABLE
    TWS_MSG_AUDIO_DOLBY_MODE,
#ifdef PRODUCT_BO1165
    TWS_MSG_AUDIO_DYNAMIC_EQ,
#endif
#endif
    TWS_MSG_DYNAMIC_AUDIO_MODE,
#endif
#ifdef BOX_V3_BASEUS
    TWS_MSG_TOUCH_TEST,
    TWS_MSG_MIC_TEST,
#endif
#ifdef CYWEE_ALGO
    TWS_CYWEE_MSG_SYNC,
#endif
#ifdef PRODUCT_PM136
    TWS_MSG_SYNC_UX_RECONN_MOBILE,
    TWS_MSG_SYNC_UX_SHIPMODE,
#endif
    TWS_MSG_MAX
}tws_msg_type_t;

typedef struct{
    uint8_t type;
    uint8_t lenth;
    uint8_t *data;
}tws_msg_sync_type_t;

typedef enum{
    SYNC_MAX_INCOMING_CONN_FLAG = 0,
    SYNC_POWER_OFF,
    SYNC_POWER_RESET,
    SYNC_CLOSE_LATENCY,
    SYNC_MUTE_DAC,
}tws_msg_bt_status_action_cmd_t;

void user_tws_msg_send(uint8_t type, uint8_t len, uint8_t *data);
void user_tws_msg_sync_init(void);


void ux_ear_state_tws_send_handle(void);
void ux_user_sync_tws_data(void);

void user_tws_msg_sync_tws_connected(void);
void user_tws_msg_sync_tws_disconnected(void);

#ifdef BOX_V3_BASEUS
void ux_factory_touch_test_tws_send_handle(uint8_t* isRun);
void ux_factory_mic_test_tws_send_handle(uint8_t* mic);
#endif

void ux_battery_tws_send_handle(void);
void ux_bt_state_tws_send_handle(uint8_t *p_buff, uint8_t cmd);

void ux_power_off_reason_send(void);

#endif

void ux_userdata_sync_rev_handler(uint8_t* Buff, uint16_t length);
void ux_userdata_ibrt_send(void);
#if defined(PRODUCT_PM136)
void ux_master_sync_shipmode(void);
#endif

#ifdef __cplusplus
}
#endif
#endif


