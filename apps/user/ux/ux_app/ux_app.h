#ifndef __UX_APP_H__
#define __UX_APP_H__
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "ux_app_protocol.h"
#include "app_anc.h"
#include "bt_common_define.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef enum
{
    IOT_DEV_IS_WATCH = 0x01,
	IOT_DEV_IS_LEFT_EAR = 0x02,
	IOT_DEV_IS_RIGHT_EAR = 0x03,
	IOT_DEV_IS_BOX = 0x04,
	DEVI_IS_RESERVE = 0x05,
    DEVE_BT_ADDR = 0x06,
}IOT_APP_DEVICE_TYPE_E;

typedef enum
{
    REMOTE_TYPE_HW_VERSION =1,
    REMOTE_TYPE_SW_VERSION ,
    REMOTE_TYPE_BK_SW_VERSION,
    REMOTE_TYPE_SN,
    REMOTE_TYPE_BUILD_DATE,
    REMOTE_TYPE_BT_ADDR,
}REMOTE_CONFIGURATION_E;

#define IOT_APP_FRAME_LENGTH_MAX 255

typedef struct
{
  uint8_t cfgDevice;
  uint8_t cfgType;
  char cfgValue[20];
}__attribute__((__packed__))IOT_REMOTE_CONFIGURATION_T;

typedef enum iot_ctrl_event
{
    GET_PROTOCOL_VERSION_IOT_CTRL_EVENT                 = 0XC001,
    GET_REMOTE_CONFIGURATION_IOT_CTRL_EVENT             = 0XC006,
    GET_REMOTE_BATTERY_LEVEL_IOT_CTRL_EVENT             = 0XC007,
    GET_UPGRADE_CAPABILITY_IOT_CTRL_EVENT               = 0XC008,
    GET_DEVICE_STATUS_IOT_CTRL_EVENT                    = 0XC00A,
    GET_REMOTE_EXTRA_VERSION_CODE_IOT_CTRL_EVENT        = 0XC00B,
    GET_REMOTE_COLOR_ID_IOT_CTRL_EVENT                  = 0XC00C,
    GET_SUPPORTED_FEATURE_IOT_CTRL_EVENT                = 0XC00D,
    GET_EXTRA_FEATURE_STATUS_IOT_CTRL_EVENT             = 0XC00E,
    GET_KEY_CONFIGURATION_IOT_CTRL_EVENT                = 0XC018,
    GET_DEVICE_NAME_IOT_CTRL_EVENT                      = 0XC01B,
    GET_DEVICE_MODEL_IOT_CTRL_EVENT                     = 0XC01C,
    GET_NOISE_REDUCTION_CONFIGURATION_IOT_CTRL_EVENT    = 0XC01D,
    GET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT          = 0XC01E,
    GET_EQ_MODE_IOT_CTRL_EVENT                          = 0XC01F,
    GET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT             = 0XC027,
    GET_PAIRED_DEVICE_LIST_IOT_CTRL_EVENT               = 0XC028,
    GET_HIRES_CODEC_EVENT               				= 0XC029,
    GET_LAG_MODE_IOT_CTRL_EVENT                         = 0XC041,
    GET_FW_VERSION_IOT_CTRL_EVENT                       = 0XC042,
    GET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT                 = 0XC043,
    GET_CUSTOM_EQ_VALUE_IOT_CTRL_EVENT                  = 0XC044,
    GET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT          = 0XC04E,
    GET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT            = 0XC04F,
    GET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT              = 0XC050,

    BATTERY_CHANGED_EVENT_IOT_CTRL_EVENT                = 0XE001,
    DEVICE_STATUS_CHANGED_EVENT_IOT_CTRL_EVENT          = 0XE002,
    NOISE_REDUCTION_LEVEL_CHANGED_EVENT_IOT_CTRL_EVENT  = 0XE003,
    COMPACTNESS_DETECTION_EVENT_IOT_CTRL_EVENT          = 0XE004,
    GAME_MODE_CHANGED_EVENT_IOT_CTRL_EVENT              = 0XE005,
    WORKING_STATUS_CHANGE_EVEN_IOT_CTRL_EVENT           = 0XE009,
    TWS_CONNECTED_STATUS_CHANGE_EVEN_IOT_CTRL_EVENT     = 0XE00A,
    EAR_LEAK_DETECT_RESULT_EVENT_IOT_CTRL_EVENT         = 0XE00D,
    DEVICE_CONNECTED_STATUS_CHANGE_EVENT_IOT_CTRL_EVENT = 0XE00E,
    NEWS_WIDGET_EVENT_IOT_CTRL_EVENT                    = 0XE014,

    SET_PROTOCOL_ACTIVATED_IOT_CTRL_EVENT               = 0XF001,
    SET_WHERE_AM_I_IOT_CTRL_EVENT                       = 0XF002,
    SET_KEY_CONFIGURATION_IOT_CTRL_EVENT                = 0XF003,
    SET_EXTRA_FEATURE_ENABLE_DISABLE_IOT_CTRL_EVENT     = 0XF004,
    SET_EQ_ID_IOT_CTRL_EVENT                            = 0XF007,
    SET_DEVICE_NAME_IOT_CTRL_EVENT                      = 0XF009,
    SET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT          = 0XF00F,
    SET_EQ_MODE_IOT_CTRL_EVENT                          = 0XF010,
    SET_EAR_LEAK_DETECT_IOT_CTRL_EVENT                  = 0XF014,
    SET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT             = 0XF01A,
    SET_DEVICE_CONNECT_IOT_CTRL_EVENT                   = 0XF01B,
    SET_HIRES_CODEC_EVENT								= 0XF01C,
    SET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT              = 0XF01D,
    SET_LATENCY_MODE_IOT_CTRL_EVENT                     = 0XF040,
    SET_CUSTOM_EQ_IOT_CTRL_EVENT                        = 0XF041,
    SET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT                 = 0XF042,
    SELECT_CURRENT_EQ_MODE_IOT_CTRL_EVENT               = 0XF043,
    SET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT          = 0XF051,
    SET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT            = 0XF052,
#ifdef DUMP_NORMAL_LOG
    LOG_DUMP_DEBUG_COMMANDS_EVENT                       = 0XFC00,
    LOG_DUMP_ENTER_TEST_MODE_EVENT                      = 0XFC01,
    LOG_DUMP_PARAMETER_NEGOTIATION_EVENT                = 0XFC02,
    LOG_DUMP_GET_DEBUG_FILE_LIST_EVENT                  = 0XFC03,
    LOG_DUMP_QUERY_SINGLE_FILE_INFO_EVENT               = 0XFC04,
    LOG_DUMP_REQUEST_SINGLE_FILE_INFO_EVENT             = 0XFC05,
    LOG_DUMP_DEVICE_SEND_DATA_EVENT                     = 0XFC06,
    LOG_DUMP_EXIT_TEST_MODE_EVENT                       = 0XFC07,
    LOG_DUMP_SET_DEBUG_INFO_EVENT                       = 0XFC08,
    LOG_DUMP_GET_DEBUG_INFO_EVENT                       = 0XFC09,
#endif
#ifdef MASS_DATA_DOT_ENABLED
    ENTER_TEST_MODE_FC20                                = 0XFC20, //设备连接后主动向 app 发起数据请求
    ENTER_TEST_MODE_FC21                                = 0XFC21, //app 主动发起数据请求
    ENTER_TEST_MODE_FC22                                = 0XFC22, //数据传输到
#endif

}iot_ctrl_event_t;

typedef enum iot_app_msg_event   
{
    IOT_CTRL_APP_EVENT_RECEIVE_DATA = 0,
    IOT_CTRL_APP_EVENT_INIT,
    IOT_CTRL_APP_EVENT_GET_BARERY_LEVEL,
    IOT_CTRL_APP_EVENT_SEND_DATA,
    IOT_CTRL_APP_EVENT_PACKET_DECODE,
    IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I,    //5
    IOT_CTRL_APP_EVENT_EAR_LEAK_DETECT,
    IOT_CTRL_APP_EVENT_BATTERY_LEVEL_NOTIFY,
    IOT_CTRL_APP_EVENT_DEV_STATUS_CHANGE_NOTIFY,
    IOT_CTRL_APP_EVENT_TWS_STATUS_NOTIFY,
    IOT_CTRL_APP_EVENT_DETECT_TIMER,
    IOT_CTRL_APP_EVENT_DETECT_TWS_STATUS,
    IOT_CTRL_APP_EVENT_DETECT_CONNET_STATUS,
    IOT_CTRL_APP_EVENT_APP_RESET,
    IOT_CTRL_APP_EVENT_SET_HIRES_LDAC,
	IOT_CTRL_APP_EVENT_CONNECTED_STATUS_CHANGE,
    IOT_CTRL_APP_EVENT_BT_RECONNECT,
    IOT_CTRL_APP_EVENT_DELAY_RESET,
    IOT_CTRL_APP_EVENT_DELAY_CHANGE_OT,
    IOT_CTRL_APP_EVENT_DELAY_CLEAN_KEY,
#ifdef DUMP_NORMAL_LOG
	IOT_CTRL_APP_EVENT_SEND_DUMP_LOG,
#endif
}iot_app_msg_event_t;

typedef enum iot_app_protocol_type
{
    IOT_APP_PROTOCOL_TYPE_BLE = 0,
    IOT_APP_PROTOCOL_TYPE_SPP,
    IOT_APP_PROTOCOL_TYPE_MAX,
}iot_app_protocol_type_t;

typedef enum iot_app_noise_type
{
    IOT_APP_NOISE_ERR,
    IOT_APP_NOISE_STRONG,
    IOT_APP_NOISE_NORMAL,
    IOT_APP_NOISE_WEAK,
    IOT_APP_NOISE_ADAPT,
    IOT_APP_NOISE_OFF,
    IOT_APP_NOISE_RESERVED,
    IOT_APP_NOISE_THROUGH,
    IOT_APP_NOISE_MAX,
}iot_app_noise_type_t;

//app协议触控get/set指令对应id
typedef enum {
	WEARSDK_CLICK = 0x01,		// 单击
	WEARSDK_DOUBLE_CLICK,	 	// 双击
	WEARSDK_TRIPLE_CLICK,	 	// 三击
	WEARSDK_SIX_CLICK,	 		// 六击
	WEARSDK_SLIDE,				// 滑动
	WEARSDK_FAST_SLIDE,	 		// 快速滑动
	WEARSDK_LONGPRESS,	 		// 长按
	WEARSDK_LONGLONGPRESS,	 	// 超长按
	WEARSDK_CLICK_AND_PRESS,	// 单击后长按
	WEARSDK_ROTAY,				// 旋转
} WearSdkKeyGesture;

typedef enum {
	LAG_MODE_DELAY = 0x01,		// 低延迟模式
	LAG_MODE_NOAMAL,	 	    // 普通模式
} LAG_MODE_T;

typedef struct {
	uint8_t conidx;
	uint16_t dataLength;
	uint8_t ptrData[64];
} app_ble_sync_t;

typedef struct {
	bool is_quit;
	uint8_t result;
} app_check_sync_t;

typedef void (*app_msg_process_t)(uint32_t rfcomm_handle, iot_ctrl_packet_format* receive_packet);

typedef struct{
    uint16_t event_id;
    app_msg_process_t tws_msg_process;
}app_receive_msg_type_t;

void ux_app_receive_packet_application(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet);
void ux_app_init(void);

void iot_app_battery_update_delay_ms(int delay_ms);
void iot_ctrl_app_data_sync_send(uint8_t* Buff, uint16_t length);
void iot_ctrl_app_data_sync_rev_handler(uint16_t rsp_seq, uint8_t* Buff, uint16_t length);
uint8_t get_iot_ctrl_app_latency_mode(void);
void iot_ctrl_app_notify_connected_state(uint8_t * bdaddr, uint8_t connect_state);
void app_clear_handler(void);
void iot_ctrl_app_check_ear_send(uint8_t* Buff, uint16_t length);
void iot_ctrl_app_check_ear_rev_handler(uint16_t rsp_seq, uint8_t* Buff, uint16_t length);
#ifdef DUMP_NORMAL_LOG
void send_packet(uint8_t *data, uint16_t length);
void dump_log_process_timer_close(void);
void set_master_log_flag(bool flag);
void reset_log_dump_all_flags(void);
#endif
void iot_ctrl_app_stop_ear_send(uint8_t* Buff, uint16_t length);
void iot_ctrl_app_stop_ear_rev_handler(uint16_t rsp_seq, uint8_t* Buff, uint16_t length);
bool get_master_log_flag(void);
bool iot_ctrl_app_get_ear_reboot_flag(void);
extern void message_manager_loop(void);
void iot_app_update_anc_mode_to_app(uint8_t ancmode);
uint8_t get_iot_ctrl_app_display_latency_status(void);
void handle_send_fw_version_handle(uint8_t *data, uint16_t length);
void sync_set_one_bring_two_enable(bool mode);
void set_check_ear_cancel_key(uint8_t mode);
uint8_t get_check_ear_cancel_key(void);
void iot_ctrl_app_notify_connected_state_to_app(uint8_t * bdaddr, uint8_t connect_state);
void ux_app_ble_sync_process(uint8_t* p_buff, uint16_t length);
void iot_app_handle_update_battery(iot_ctrl_packet_format*receive_packet, uint8_t local_level, uint8_t peer_level, uint8_t box_level);
void iot_ctrl_notification_commands(iot_ctrl_packet_format*packet);
uint8_t ux_app_get_init_status(void);
bool ux_app_get_conneted_app(void);
void ux_app_check_ear_rev_handler(uint8_t* Buff, uint16_t length);
uint8_t ux_app_get_ble_status(void);
uint8_t ux_app_get_latency_mode(void);
void ux_app_set_ble_status(uint8_t en);
void app_set_latency_mode(uint8_t mode);
void ux_app_send_device_handle(const bt_bdaddr_t *addr);
void ux_app_set_gatt_notify_status(uint8_t conidx, bool enable);
int ux_app_printf_bt_addr(const bt_bdaddr_t *addr, char *buffer, size_t buffer_size);
void ux_app_printf_all_device_info(void);
bool ux_app_get_notify_flag(void);
void ux_app_set_notify_flag(bool flag);


void handle_get_protocol_version(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_remote_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_remote_battery_level(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_upgrade_capability(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_device_status(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_remote_extra_version_code(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_remote_color_id(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_supported_feature(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_extra_feature_status(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_key_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_device_name(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_device_model(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_noise_reduction_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_current_noise_reduction(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_one_bring_two_enable(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_paired_device_list(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_hires_codec_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_lag_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_fw_version(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_adaptive_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_custom_eq_value(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_dynamic_bass_boost_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_virtual_surround_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_get_dirac_opteo_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_protocol_activated(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_where_am_i(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_key_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_set_extra_feature_enable_disable(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_eq_id(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_device_name(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_current_noise_reduction(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_set_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_ear_leak_detect(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_one_bring_two_enable(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_device_connect(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_set_hires_codec_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_dirac_opteo_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_latency_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_custom_eq(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

void handle_set_adaptive_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_select_current_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_dynamic_bass_boost_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_virtual_surround_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

#ifdef DUMP_NORMAL_LOG    
void handle_enter_test_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_parameter_negotiation(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_debug_file_list(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_query_single_file_info(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_request_single_file_info(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_exit_test_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_set_debug_info(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_get_debug_info(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
#endif

#if defined(NEED_EVENT_TRACKING)
//void handle_test_mode_fc20(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_enter_test_fc21(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);
void handle_enter_test_fc22(uint32_t rfcomm_handle, iot_ctrl_packet_format *packet_format);

#endif

uint8_t get_check_ear_cancel_key(void);
//void ux_app_ear_check_is_ble_disconnect(uint8_t conidx);
void ux_app_virtual_onoff_notify(uint8_t status);

typedef void (*app_msg_func_t)(void *data , uint16_t len);

typedef struct{
    uint16_t event_id;
    app_msg_func_t tws_msg_process;
}app_receive_msg_func_t;

void handle_msg_receive_data(void *data , uint16_t len);
void handle_msg_init(void *data , uint16_t len);
void handle_msg_get_battery(void *data , uint16_t len);
void handle_msg_send_data(void *data , uint16_t len);

void handle_msg_packet_decode(void *data , uint16_t len);
void handle_msg_sound_where(void *data , uint16_t len);
void handle_msg_check_ear(void *data , uint16_t len);
void handle_msg_battery_notify(void *data , uint16_t len);

void handle_msg_dev_status_change(void *data , uint16_t len);
void handle_msg_tws_status(void *data , uint16_t len);
void handle_msg_detect_timer(void *data , uint16_t len);
void handle_msg_detect_tws(void *data , uint16_t len);

void handle_msg_detect_connet(const bt_bdaddr_t*data, uint16_t len);
void handle_msg_app_reset(void *data , uint16_t len);
void handle_msg_set_hires(void *data , uint16_t len);
void handle_msg_connected_change(void *data , uint16_t len);

void handle_msg_bt_reconnect(void *data , uint16_t len);
void handle_msg_delay_reset(void *data , uint16_t len);
void handle_msg_delay_change_ot(void *data , uint16_t len);
void handle_msg_clean_key(void *data , uint16_t len);
#ifdef DUMP_NORMAL_LOG
void handle_msg_send_dump(void *data , uint16_t len);
#endif
void ux_app_notify_news_widget_button_event(void);

#ifdef __cplusplus
}
#endif


#endif


