#ifndef __DEVICE_ADAPTER_H__
#define __DEVICE_ADAPTER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

typedef enum {
    POWER_MSG_START,  //0
    POWER_INIT = POWER_MSG_START, //0
    POWER_EVENT_STATE_ENTER,
    POWER_EVENT_STATE_EXIT,
    POWER_EVENT_HEART,
    POWER_EVENT_MEASURE,
    POWER_EVENT_BAT_V,
    POWER_EVENT_NTC_V,
    POWER_EVENT_SYNC_SOC,
    CHG_VIN,
    CHG_VOUT,
    CHG_CHARGE_DONE, //10
    CHG_GET_POWER_STATUS,
    CHG_SEND_UART_DATA,
    CHG_SEND_UART_DONE,
    CHG_ENTER_SHIP_MODE,
    POWER_MSG_END, //15

    CAP_MSG_START,
    CAP_INIT = CAP_MSG_START, //16
    CAP_GET_STATUS,
    CAP_SET_BOX_STATE,
    CAP_SET_OFFSET,
    CAP_GET_OFFSET, //20
    CAP_CALIB_OFFSET,
#ifdef CAPSENSOR_FAC_CALCULATE
    CAP_TOUCH_CLEARANCE,   //触摸净空测试
    CAP_WEAR_CLEARANCE,    //入耳净空测试
    CAP_TOUCH_CLEARANCE_RSP,  //触摸净空测试数据返回
    CAP_WEAR_CLEARANCE_RSP,   //入耳净空测试数据返回
    CAP_TOUCH_PRODUCT,    //触摸测试
    CAP_WEAR_PRODUCT,     //入耳测试
    CAP_TOUCH_PRODUCT_RSP, //触摸测试数据返回
    CAP_WEAR_PRODUCT_RSP,  //入耳测试数据返回
#endif
    CAP_MSG_END,

    GSR_MSG_START,
    GSR_INIT = GSR_MSG_START, // 31
    GSR_OPEN,
    GSR_CLOSE,
    GSR_GET_DATA,
    GSR_STATUS_DETECT,
    GSR_INTERRUPT,
    GSR_TIME_OUT,
    GSR_STATUS_DETECT_START,
    GSR_STATUS_DETECT_STOP,
    UX_CYWEE_EVENT_START,
    UX_CYWEE_EVENT_INIT,
    UX_CYWEE_EVENT_DETECTED,
    UX_CYWEE_EVENT_DETECTED_STOP,
    UX_CYWEE_EVENT_RUNNING,
    UX_CYWEE_EVENT_END,
    GSR_MSG_END,

}DEVICE_MSG_TYPE_T;

typedef enum {
    POWER_SOFT_REBOOT = 3,
    POWER_SHUTDOWN = 4,
    POWER_ENTER_SHIPMODE = 7,
} POWER_CMD_TMODE_T;

typedef enum {
    POWER_PLUG_INOUT,
    POWER_CHARGE_STATUS,
    POWER_DSOC,
    POWER_BATTERY_VOLTAGE,
    POWER_BATTERY_TEMPERATURE,
} POWER_DATA_T;

int power_get_data(POWER_DATA_T type);

uint32_t power_msg_handle(uint8_t type, uint8_t *value, uint16_t len);

void device_msg_send(DEVICE_MSG_TYPE_T type, uint8_t *data, uint16_t len);

int device_init(void);

void device_process_10s(void);

void power_cmd_sync_soc(void);

void power_cmd_tmode(POWER_CMD_TMODE_T mode);

void power_cmd_charge_ctrl(uint8_t enable);

void power_cmd_charge_current_ctrl(uint8_t current);

uint8_t power_cmd_charge_current_get(void);

void power_cmd_soc_ctrl(uint8_t enable, uint8_t soc);

uint8_t power_cmd_get_soc_status();

uint8_t power_cmd_get_enable_status();

void at_box_status_ctrl(bool enable);

void device_msg_init(void);

void device_capsensor_init(void);

#ifdef __cplusplus
}
#endif
#endif
