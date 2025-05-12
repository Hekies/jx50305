#include "hal_trace.h"
#include "app_thread.h"
#include "system.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "hal_timer.h"
#include "ux_main.h"
#include "cmsis.h"
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
#include "ux_bt.h"
#include "bt.h"
#include "app_bt.h"
#include "me_common_define.h"
#endif
static sys_msg_callback_t sys_msg_callback = NULL;
void user_timer_ctrl_init(void);

static int system_handle_process(APP_MESSAGE_BODY *msg_body)
{
    if (sys_msg_callback != NULL) {
        sys_msg_callback(msg_body->message_id);
    }
    return 0;
}

void system_event_send(uint32_t msg_id)
{
    APP_MESSAGE_BLOCK msg;

    msg.mod_id = APP_MODUAL_USER;
#ifdef CHIP_1306P_CFG
    msg.mod_level = APP_MOD_LEVEL_2;
#endif
    msg.msg_body.message_id = msg_id;
    msg.msg_body.message_ptr = (uint32_t)NULL;
    app_mailbox_put(&msg);

    TRACE(3,"%s %d",__func__, msg_id);
}

void system_init(sys_msg_callback_t cb)
{
    sys_msg_callback = cb;
    app_set_threadhandle(APP_MODUAL_USER, system_handle_process);
    user_timer_ctrl_init();
}

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
int ux_bt_proactively_reconnect_handle_process(APP_MESSAGE_BODY *msg_body)
{
	TRACE(4,"%s tws_conn:%d conn_num:%d access_mode:%d",__func__,ux_bt_get_ibrt_tws_link_connected(),app_bt_count_connected_device(),app_bt_get_curr_access_mode());
	if (ux_bt_get_ibrt_tws_link_connected() && (app_bt_count_connected_device() == 0) && (app_bt_get_curr_access_mode() != BTIF_BAM_GENERAL_ACCESSIBLE) && ux_external_get_g_ear_event() != UX_CLOSE_BOX_EVENT)
    {
        ux_bt_proactively_reconnect_timer_start();
    } else {
		TRACE(1,"%s curr_is_unreconnect",__func__);
	}
	return 0;
}

void ux_bt_proactively_reconnect_init(void)
{
	app_set_threadhandle(APP_MODUAL_USER_RECONNECT,ux_bt_proactively_reconnect_handle_process);
}
#endif
osThreadId app_device_tid;
static void app_device_thread(void const *argument);
osThreadDef(app_device_thread, osPriorityHigh, 1, 2048, "app_device_thread");

#define APP_DEVICE_MAILBOX_MAX (25)
osMailQDef (app_device_mailbox, APP_DEVICE_MAILBOX_MAX, APP_DEVICE_MSG_BLOCK);
static osMailQId app_device_mailbox = NULL;
static uint8_t app_device_mailbox_cnt = 0;

static device_msg_callback msg_callback = NULL;

static int app_device_mailbox_init(void)
{
    app_device_mailbox = osMailCreate(osMailQ(app_device_mailbox), NULL);
    if (app_device_mailbox == NULL)  {
        TRACE(0,"Failed to Create app_device_mailbox\n");
        return -1;
    }
    app_device_mailbox_cnt = 0;
    return 0;
}

int app_device_mailbox_put(APP_DEVICE_MSG_BLOCK* msg_src)
{
    uint32_t lock;
    if(!msg_src){
        TRACE(0,"msg_src is a null pointer in app_device_mailbox_put!");
        return -1;
    }

    if(app_device_mailbox_cnt > APP_DEVICE_MAILBOX_MAX - 5)
    {
        TRACE(0,"%s warn mailbox_cnt is %d", __func__, app_device_mailbox_cnt);
    }
    osStatus status;
    APP_DEVICE_MSG_BLOCK *msg_p = NULL;
    msg_p = (APP_DEVICE_MSG_BLOCK*)osMailAlloc(app_device_mailbox, 0);
    ASSERT(msg_p, "osMailAlloc error");
    *msg_p = *msg_src;
    if (msg_src->msg_body.len != 0) {
        msg_p->msg_body.value = NULL;
        lock = int_lock_global();
        msg_p->msg_body.value = (uint8_t*)malloc(msg_src->msg_body.len);
        int_unlock_global(lock);
        ASSERT(msg_p->msg_body.value, "osMail Malloc error");
        memcpy(msg_p->msg_body.value, msg_src->msg_body.value, msg_src->msg_body.len);
    }
    status = osMailPut(app_device_mailbox, msg_p);
    if (osOK == status)
        app_device_mailbox_cnt++;
    return (int)status;
}

int app_device_mailbox_free(APP_DEVICE_MSG_BLOCK* msg_p)
{
    uint32_t lock;
    if(!msg_p){
        TRACE(0,"msg_p is a null pointer in app_device_mailbox_free!");
        return -1;
    }
    osStatus status;
    if (msg_p->msg_body.len != 0) {
        lock = int_lock_global();
        if (msg_p->msg_body.value != NULL) {
            free(msg_p->msg_body.value);
            msg_p->msg_body.value = NULL;
        }
        int_unlock_global(lock);
    }
    status = osMailFree(app_device_mailbox, msg_p);
    if (osOK == status)
        app_device_mailbox_cnt--;

    return (int)status;
}

int app_device_mailbox_get(APP_DEVICE_MSG_BLOCK** msg_p)
{
    if(!msg_p){
        TRACE(0,"msg_p is a null pointer in app_device_mailbox_get!");
        return -1;
    }

    osEvent evt;
    evt = osMailGet(app_device_mailbox, osWaitForever);
    if (evt.status == osEventMail) {
        *msg_p = (APP_DEVICE_MSG_BLOCK *)evt.value.p;
        return 0;
    }
    return -1;
}

void app_device_thread_init(device_msg_callback cb)
{
    if (app_device_mailbox_init()) {
        return;
    }
    msg_callback = cb;
    app_device_tid = osThreadCreate(osThread(app_device_thread), NULL);
    if (app_device_tid == NULL)  {
        TRACE(0,"Failed to Create app_device_thread\n");
        return;
    }

    return;
}

void app_device_thread(void const *argument)
{
    while (1) {
        APP_DEVICE_MSG_BLOCK *msg_p = NULL;
        if ((!app_device_mailbox_get(&msg_p)) && (!argument))
        {
            if (msg_callback != NULL) {
                msg_callback(msg_p);
            }
            app_device_mailbox_free(msg_p);
        }
    }
}


#define APP_TWS_MSG_MAILBOX_MAX (20)
osMailQDef (app_tws_msg_mailbox, APP_TWS_MSG_MAILBOX_MAX, APP_TWS_MSG_BLOCK);
static osMailQId app_tws_msg_mailbox = NULL;
static uint8_t app_tws_msg_mailbox_cnt = 0;

int app_tws_msg_mailbox_init(void)
{
    app_tws_msg_mailbox = osMailCreate(osMailQ(app_tws_msg_mailbox), NULL);
    if (app_tws_msg_mailbox == NULL)  {
        TRACE(0,"Failed to Create app_tws_msg_mailbox\n");
        return -1;
    }
    app_tws_msg_mailbox_cnt = 0;
    return 0;
}

int app_tws_msg_mailbox_put(uint8_t *buf, uint8_t len)
{
    uint32_t lock;
    APP_TWS_MSG_BLOCK msg_src;
    msg_src.msg_body.value = buf;
    msg_src.msg_body.len = len;
    if(buf == NULL || len == 0) {
        TRACE(0,"msg_src is a null pointer in app_device_mailbox_put!");
        return -1;
    }
    osStatus status;
    APP_TWS_MSG_BLOCK *msg_p = NULL;
    msg_p = (APP_TWS_MSG_BLOCK*)osMailAlloc(app_tws_msg_mailbox, 0);
    ASSERT(msg_p, "osMailAlloc error");
    *msg_p = msg_src;
    if (msg_src.msg_body.len != 0) {
        msg_p->msg_body.value = NULL;
        lock = int_lock_global();
        msg_p->msg_body.value = (uint8_t*)malloc(msg_src.msg_body.len);
        int_unlock_global(lock);
        ASSERT(msg_p->msg_body.value, "osMailAlloc error");
        memcpy(msg_p->msg_body.value, msg_src.msg_body.value, msg_src.msg_body.len);
    }
    status = osMailPut(app_tws_msg_mailbox, msg_p);
    if (osOK == status)
        app_tws_msg_mailbox_cnt++;
    return (int)status;
}

int app_tws_msg_mailbox_free(APP_TWS_MSG_BLOCK* msg_p)
{
    uint32_t lock;
    if(!msg_p){
        TRACE(0,"msg_p is a null pointer in app_device_mailbox_free!");
        return -1;
    }
    osStatus status;
    if (msg_p->msg_body.len != 0) {
        lock = int_lock_global();
        if (msg_p->msg_body.value != NULL) {
            free(msg_p->msg_body.value);
            msg_p->msg_body.value = NULL;
        }
        int_unlock_global(lock);
    }
    status = osMailFree(app_tws_msg_mailbox, msg_p);
    if (osOK == status)
        app_tws_msg_mailbox_cnt--;

    return (int)status;
}

int app_tws_msg_mailbox_get_count(void)
{
    return osMailGetCount(app_tws_msg_mailbox);
}

int app_tws_msg_mailbox_get(uint8_t *buf, uint8_t *len)
{
    if(buf == NULL){
        TRACE(0,"msg_p is a null pointer in app_device_mailbox_get!");
        return -1;
    }

    osEvent evt;
    evt = osMailGet(app_tws_msg_mailbox, 20);
    APP_TWS_MSG_BLOCK* msg;
    if (evt.status == osEventMail) {
        msg = (APP_TWS_MSG_BLOCK *)evt.value.p;
        memcpy(buf, msg->msg_body.value, msg->msg_body.len);
        *len = msg->msg_body.len;
        app_tws_msg_mailbox_free(msg);
        return 0;
    }
    return -1;
}


uint32_t system_time_get(void)
{
    return hal_sys_timer_get();
}

uint32_t system_time_ms_get(void)
{
    return GET_CURRENT_MS();
}



typedef struct {
    uint8_t en;
    uint8_t time;
    device_timer_callback cb;
} device_timer_type;

static device_timer_type g_device_timer_t[DEVICE_TIMER_ID_MAX];

static osTimerId device_timer = NULL;
static void device_timer_handle(void const *param);
osTimerDef(DEVICE_TIMER_ID, device_timer_handle);
#define DEVICE_DETAY_TIME  30
static uint8_t device_timer_stop_count = 0;

void device_timer_msg_handle(uint32_t event)
{
    switch (event) {
        case UX_SYSTEM_30MS_TIMER_START_EVENT:
            TRACE(1,"%s %d, %x", __func__, device_timer_stop_count, (uint32_t)device_timer);
            device_timer_stop_count = 1;
            if(device_timer == NULL) {
		        device_timer = osTimerCreate(osTimer(DEVICE_TIMER_ID), osTimerPeriodic, NULL);
	        }
            if (device_timer != NULL) {
                osTimerStart(device_timer, 30);
	        }
            break;
        case UX_SYSTEM_30MS_TIMER_STOP_EVENT:
            device_timer_stop_count = 0;
            osTimerStop(device_timer);
            break;
        default:
            break;
    }
}

void device_timer_start(DEVICE_TIMER_ID_TYPE index, uint32_t time, device_timer_callback cb)
{
	TRACE(1,"%s %d, %d", __func__, device_timer_stop_count, index);
    if (index + 1 > DEVICE_TIMER_ID_MAX) {
        return;
    }
    g_device_timer_t[index].cb = cb;
    g_device_timer_t[index].en = 1;
    if (device_timer_stop_count == 0 || device_timer_stop_count > 9) {
        system_event_send(UX_SYSTEM_30MS_TIMER_START_EVENT);
    }
}

void device_timer_stop(DEVICE_TIMER_ID_TYPE index)
{
    g_device_timer_t[index].en = 0;
}

uint8_t device_timer_running(DEVICE_TIMER_ID_TYPE index)
{
    return g_device_timer_t[index].en;
}

static void device_timer_handle(void const *param)
{
    uint8_t timer_count = 0;
    //TRACE(1,"%s, %d", __func__, device_timer_stop_count);
    for (uint8_t i = 0; i < DEVICE_TIMER_ID_MAX; i++) {
        if (g_device_timer_t[i].en) {
            if (g_device_timer_t[i].cb != NULL) {
                g_device_timer_t[i].cb();
            }
        } else {
            timer_count++;
        }
    }
    if (timer_count == DEVICE_TIMER_ID_MAX) {
        device_timer_stop_count++;
        if (device_timer_stop_count > 10) {
            device_timer_stop_count = 0;
            system_event_send(UX_SYSTEM_30MS_TIMER_STOP_EVENT);
            return;
        }
    } else {
        device_timer_stop_count = 1;
    }
}

static void user_timer_ctrl_timeout_handler(void const *param);
osTimerDef (USER_TIMER_CTRL_HANDLER, user_timer_ctrl_timeout_handler);
static osTimerId user_timer_ctrl_timer = NULL;

static APP_USER_TIMER_CTRL_T user_ctrl_timer_array[TIMER_CNT_MAX];
static APP_USER_TIMER_CTRL_T *next_timer = user_ctrl_timer_array;
static uint32_t user_ctrl_timer_status = 0;
static uint8_t diff_timeout_flag = 0;

static int user_timer_ctrl_event_handle(APP_MESSAGE_BODY *msg_body)
{
    switch (msg_body->message_id) {
        case APP_CTRL_EVENT_FUNC_CALL:
            if (msg_body->message_ptr) {
                ((app_user_ctrl_func_call_back)(msg_body->message_ptr))
                    (msg_body->message_Param0, msg_body->message_Param1, msg_body->message_Param2);
            }
            break;

        default:
            break;
    }

    return 0;
}

static void user_timer_ctrl_event_process(APP_USER_CTRL_EVENT_T msg_id, uint32_t ptr, uint32_t id, uint32_t param0, uint32_t param1)
{
    APP_MESSAGE_BLOCK msg;

    if (app_is_module_registered(APP_MODUAL_USER_TIMER) == false) {
        return;
    }

    msg.mod_id = APP_MODUAL_USER_TIMER;
    msg.msg_body.message_id = (uint32_t)msg_id;
    msg.msg_body.message_ptr = (uint32_t)ptr;
    msg.msg_body.message_Param0 = (uint32_t)id;
    msg.msg_body.message_Param1 = (uint32_t)param0;
    msg.msg_body.message_Param2 = (uint32_t)param1;
    app_mailbox_put(&msg);
}

void user_timer_ctrl_init(void)
{
    app_set_threadhandle(APP_MODUAL_USER_TIMER, user_timer_ctrl_event_handle);
}

static void user_timer_ctrl_timeout_handler(void const *param)
{
    APP_USER_TIMER_CTRL_T *timer = user_ctrl_timer_array;
    uint32_t cur_tick = system_time_ms_get();
    uint32_t diff_tick = 0;

    TRACE(5,"[%s]:0x%x,%d,%d,%d.", __func__, user_ctrl_timer_status, cur_tick, diff_timeout_flag, next_timer->en);

    if (diff_timeout_flag == 0) {
        if (next_timer->en == 1) {
            user_ctrl_timer_status &= ~(1 << next_timer->timer_id);
            user_timer_ctrl_event_process(APP_CTRL_EVENT_FUNC_CALL,\
                 next_timer->ptr, next_timer->id, next_timer->param0, next_timer->param1);
            memset(next_timer, 0x00, sizeof(APP_USER_TIMER_CTRL_T));
        }
    }

    if (user_ctrl_timer_status != 0) {
        timer = user_ctrl_timer_array;
        for (uint8_t i = 0; i < TIMER_CNT_MAX; i++) {
            if (timer->en == 1) {
                if ((next_timer->en == 0) || (next_timer->end_tick > timer->end_tick)) {
                    next_timer = timer;
                }

                if ((next_timer != timer) && (next_timer->end_tick == timer->end_tick)) {
                    timer->end_tick += 20;
                }
            }

            timer++;
        }
    }

    if (next_timer->en == 1) {
        cur_tick = system_time_ms_get();
        if (next_timer->end_tick <= cur_tick) {
            if (next_timer->end_tick + 100 < cur_tick) {
                TRACE(3,"Alarm:next_timer->id = %d,ptr:0x%x,start_tick:%d,end_tick:%d,cur_tick:%d.",
                    next_timer->timer_id, next_timer->ptr, next_timer->start_tick, next_timer->end_tick, cur_tick);
            }
            next_timer->end_tick = cur_tick + 100;
        }

        diff_tick = next_timer->end_tick - cur_tick;
        if (diff_tick > TIMER_DIFF_TICK_MAX) {
            diff_timeout_flag = 1;
            diff_tick = TIMER_DIFF_TICK_MAX;
        } else {
            diff_timeout_flag = 0;
        }

        osTimerStop(user_timer_ctrl_timer);
        osTimerStart(user_timer_ctrl_timer, diff_tick);
    }
}

void user_timer_ctrl_start(uint32_t time, uint32_t ptr, uint32_t id, uint32_t param0, uint32_t param1)
{
    APP_USER_TIMER_CTRL_T *timer = user_ctrl_timer_array;
    uint32_t cur_tick = system_time_ms_get();
    uint8_t register_flag = 0;
    uint32_t diff_tick = 0;

    TRACE(3,"[%s] time:%d,ptr:0x%x.", __func__, time, ptr);

    if (user_ctrl_timer_status == 0xffffffff) {
        TRACE(0,"Timer is max.");
        return;
    }

    if (user_timer_ctrl_timer == NULL) {
        user_timer_ctrl_timer = osTimerCreate (osTimer(USER_TIMER_CTRL_HANDLER), osTimerOnce, NULL);
	}

    timer = user_ctrl_timer_array;
    for (uint8_t i = 0; i < TIMER_CNT_MAX; i++) {
        if ((timer->en == 0) && (register_flag == 0)) {
            register_flag = 1;

            timer->en = 1;
            timer->timer_id = i;
            timer->start_tick = cur_tick;
            timer->end_tick = time + cur_tick;
            timer->ptr = ptr;
            timer->id = id;
            timer->param0 = param0;
            timer->param1 = param1;
            user_ctrl_timer_status |= (1 << i);
        }

        if (timer->en == 1) {
            if ((next_timer->en == 0) || (next_timer->end_tick > timer->end_tick)) {
                next_timer = timer;
            }

            if ((next_timer != timer) && (next_timer->end_tick == timer->end_tick)) {
                timer->end_tick += 20;
            }
        }

        timer++;
    }

    if (next_timer->en == 1) {
        cur_tick = system_time_ms_get();
        if (next_timer->end_tick <= cur_tick) {
            if (next_timer->end_tick + 100 < cur_tick) {
                TRACE(5,"Alarm:next_timer->id:%d,ptr:0x%x,start_tick:%d,end_tick:%d,cur_tick:%d.",
                    next_timer->timer_id, next_timer->ptr, next_timer->start_tick, next_timer->end_tick, cur_tick);
            }
            next_timer->end_tick = cur_tick + 100;
        }

        diff_tick = next_timer->end_tick - cur_tick;
        if (diff_tick > TIMER_DIFF_TICK_MAX) {
            diff_timeout_flag = 1;
            diff_tick = TIMER_DIFF_TICK_MAX;
        } else {
            diff_timeout_flag = 0;
        }

        osTimerStop(user_timer_ctrl_timer);
        osTimerStart(user_timer_ctrl_timer, diff_tick);
    }

    TRACE(6,"0x%x,0x%x,%d,%d,%d,%d.",
         user_ctrl_timer_status, ptr, cur_tick, diff_timeout_flag, time, diff_tick);
}

void user_timer_ctrl_stop(uint32_t ptr)
{
    APP_USER_TIMER_CTRL_T *timer = user_ctrl_timer_array;
    uint32_t cur_tick = system_time_ms_get();
    uint8_t restart_flag = 0;
    uint32_t diff_tick = 0;

    TRACE(2,"[%s] ptr:0x%x.", __func__, ptr);

    if (user_timer_ctrl_timer == NULL) {
        user_timer_ctrl_timer = osTimerCreate (osTimer(USER_TIMER_CTRL_HANDLER), osTimerOnce, NULL);
	}

    timer = user_ctrl_timer_array;
    for (uint8_t i = 0; i < TIMER_CNT_MAX; i++) {
        if (timer->ptr == ptr) {
            if((timer->en == 1) && (timer->ptr == next_timer->ptr)
                && (timer->id == next_timer->id) && (timer->param0 == next_timer->param0)
                && (timer->param1 == next_timer->param1)) {
                restart_flag = 1;
            }

            user_ctrl_timer_status &= ~(1 << timer->timer_id);
            memset(timer, 0x00, sizeof(APP_USER_TIMER_CTRL_T));
        }
        timer++;
    }

    if ((user_ctrl_timer_status != 0) && (restart_flag == 1)) {
        timer = user_ctrl_timer_array;
        for (uint8_t i = 0; i < TIMER_CNT_MAX; i++) {
            if (timer->en == 1) {
                if ((next_timer->en == 0) || (next_timer->end_tick > timer->end_tick)) {
                    next_timer = timer;
                }

                if ((next_timer != timer) && (next_timer->end_tick == timer->end_tick)) {
                    timer->end_tick += 20;
                }
            }
            timer++;
        }

        if (next_timer->en == 1) {
            cur_tick = system_time_ms_get();
            if (next_timer->end_tick <= cur_tick) {
                if (next_timer->end_tick + 100 < cur_tick) {
                    TRACE(5,"Alarm:next_timer->id:%d,ptr:0x%x,start_tick:%d,end_tick:%d,cur_tick:%d.",
                        next_timer->timer_id,next_timer->ptr, next_timer->start_tick,next_timer->end_tick,cur_tick);
                }
                next_timer->end_tick = cur_tick + 100;
            }

            diff_tick = next_timer->end_tick - cur_tick;
            if (diff_tick > TIMER_DIFF_TICK_MAX) {
                diff_timeout_flag = 1;
                diff_tick = TIMER_DIFF_TICK_MAX;
            } else {
                diff_timeout_flag = 0;
            }

            osTimerStop(user_timer_ctrl_timer);
            osTimerStart(user_timer_ctrl_timer, diff_tick);
        }
    }

    TRACE(3,"0x%x,0x%x,%d.",  user_ctrl_timer_status, ptr,diff_timeout_flag);
}
