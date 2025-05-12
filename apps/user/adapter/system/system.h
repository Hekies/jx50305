#ifndef __SYSTEM_H__
#define __SYSTEM_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t type;
    uint8_t *value;
    uint16_t len;
} APP_DEVICE_MSG_BODY;

typedef struct {
    APP_DEVICE_MSG_BODY msg_body;
} APP_DEVICE_MSG_BLOCK;

typedef struct {
    uint8_t *value;
    uint16_t len;
} APP_TW_MSG_BODY;

typedef struct {
    APP_TW_MSG_BODY msg_body;
} APP_TWS_MSG_BLOCK;
typedef uint32_t (*tws_msg_callback)(APP_TWS_MSG_BLOCK*);

typedef void (*sys_msg_callback_t)(uint32_t id);

typedef uint32_t (*device_init_in_thread)(void);
typedef uint32_t (*device_msg_callback)(APP_DEVICE_MSG_BLOCK*);

void system_init(sys_msg_callback_t cb);
void system_event_send(uint32_t msg_id);

void app_device_thread_init(device_msg_callback cb);

int app_device_mailbox_put(APP_DEVICE_MSG_BLOCK* msg_src);

int app_tws_msg_mailbox_init(void);
int app_tws_msg_mailbox_put(uint8_t *buf, uint8_t len);
int app_tws_msg_mailbox_get_count(void);
int app_tws_msg_mailbox_get(uint8_t *buf, uint8_t *len);


uint32_t system_time_ms_get(void);

#ifdef CYWEE_ALGO
typedef enum {
    CYWEE_SIDE_FAIL = -2,
    CYWEE_SIDE_UNKNOWN = -1,
    CYWEE_SIDE_NOT_DETECT = 0,
    CYWEE_SIDE_LEFT = 1,
    CYWEE_SIDE_RIGHT = 2,
}CYWEE_SIDE_INFO;
#endif

typedef enum {
    DEVICE_TIMER_CHARGER,
    DEVICE_TIMER_WEAR,
    DEVICE_TIMER_BT,
    DEVICE_TIMER_CAPSENSOR,
    DEVICE_TIMER_TWSMSG,
    DEVICE_TIMER_GSENSOR,
    DEVICE_TIMER_ID_MAX,
}DEVICE_TIMER_ID_TYPE;

typedef void(*device_timer_callback)(void);
void device_timer_start(DEVICE_TIMER_ID_TYPE index, uint32_t time, device_timer_callback cb);
void device_timer_stop(DEVICE_TIMER_ID_TYPE index);
uint8_t device_timer_running(DEVICE_TIMER_ID_TYPE index);
void device_timer_msg_handle(uint32_t event);


#define TIMER_DIFF_TICK_MAX         60000       //60s
#define TIMER_CNT_MAX               32
typedef enum
{
    APP_CTRL_EVENT_NONE = 0,
    APP_CTRL_EVENT_FUNC_CALL,
} APP_USER_CTRL_EVENT_T;


typedef struct
{
    uint8_t  en;
    uint8_t  timer_id;
    uint32_t start_tick;
    uint32_t end_tick;
    uint32_t ptr;
    uint32_t id;
    uint32_t param0;
    uint32_t param1;
} APP_USER_TIMER_CTRL_T;

typedef void (*app_user_ctrl_func_call_back)(uint32_t id, uint32_t param0, uint32_t param1);

void user_timer_ctrl_init(void);
void user_timer_ctrl_start(uint32_t time, uint32_t ptr, uint32_t id, uint32_t param0, uint32_t param1);
void user_timer_ctrl_stop(uint32_t ptr);
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
void ux_bt_proactively_reconnect_init(void);
#endif
#ifdef __cplusplus
}
#endif
#endif

