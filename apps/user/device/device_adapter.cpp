#include "system.h"
#include "user_debug.h"
#include "power_public.h"
#include "device_adapter.h"
#include "capsensor.h"
#include "gsensor.h"
#include "charge.h"
#include "ux_bt.h"
#ifdef CYWEE_ALGO
#include "cwm_port.h"
#endif

#define DEVICE_DEBUG_OPEN

#ifdef DEVICE_DEBUG_OPEN
#define DEVICE_TRACE(n, s, ...)      USER_TRACE(n, "[P]" s, ##__VA_ARGS__)
#else
#define DEVICE_TRACE(...)
#endif

uint32_t device_msg_handle(APP_DEVICE_MSG_BLOCK *msg)
{
    //DEVICE_TRACE(1, "device_msg_handle: %d", msg->msg_body.type);
    if (msg->msg_body.type >= POWER_MSG_START && msg->msg_body.type <= POWER_MSG_END) {
        power_msg_handle((uint8_t)msg->msg_body.type, msg->msg_body.value, msg->msg_body.len);
    } 
#ifdef USER_CAPSENSOR_CFG
    else if (msg->msg_body.type >= CAP_MSG_START && msg->msg_body.type <= CAP_MSG_END) {
        cap_msg_handle((uint8_t)msg->msg_body.type, msg->msg_body.value, msg->msg_body.len);
    }
#endif
    else if (msg->msg_body.type >= GSR_MSG_START && msg->msg_body.type <= GSR_MSG_END) {
        gsensor_msg_handle((uint8_t)msg->msg_body.type, msg->msg_body.value, msg->msg_body.len);
    }
    return 0;
}

void device_msg_send(DEVICE_MSG_TYPE_T type, uint8_t *data, uint16_t len)
{
    APP_DEVICE_MSG_BLOCK msg;
    msg.msg_body.type = type;
    msg.msg_body.value = data;
    msg.msg_body.len = len;
    app_device_mailbox_put(&msg);
}

void device_msg_init(void)
{
    app_device_thread_init(device_msg_handle);
}

int device_init(void)
{
    // device_msg_send(GSR_INIT, NULL, 0);
    device_msg_send(POWER_INIT, NULL, 0);
#ifdef CYWEE_ALGO
#ifdef PRODUCT_PM136
    ux_cywee_init();
#else
    cwm_algo_init();
#endif
#endif
    return 0;
}

void device_capsensor_init(void)
{
    device_msg_send(CAP_INIT, NULL, 0);
}
//10s
void device_process_10s(void)
{
    // DEVICE_TRACE(1, "%s, %d", __func__, __LINE__);
    device_msg_send(POWER_EVENT_HEART, NULL, 0);
#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)) || defined(TEST_VERSION)
    TRACE(0, "TEST_VERSION ux_bt_auto_poweroff_check_event");
    ux_bt_auto_poweroff_check_event();
#endif /*PRODUCT_PM136*/
}

