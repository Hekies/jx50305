#include <string.h>
#include "ux_main.h"
#include "system.h"
#include "ux_box.h"
#include "bt.h"
#include "hal_timer.h"
#include "gpio_config.h"
#include "driver_gsensor.h"
#include <string.h>
#include "user_debug.h"
#include "device_adapter.h"
#include "i2c.h"
#include "ux_main.h"
#include "a2dp_decoder.h"
#include "tws_msg_sync.h"
#ifdef CYWEE_ALGO
#include "cwm_port.h"
#endif

#define GSENSOR_DEBUG_OPEN

#ifdef GSENSOR_DEBUG_OPEN
#define GSENSOR_TRACE(n, s, ...)    USER_TRACE(n, "[GSR]" s, ##__VA_ARGS__)
#else
#define GSENSOR_TRACE(...)
#endif

extern EAR_STATUS_T ear_status;

typedef struct {
    uint8_t process_status;
    uint8_t data_num;
    uint8_t status;
} gsensor_get_status_type_t;

gsensor_get_status_type_t gsensor_get_status;

void gsensor_status_get_timer(void)
{
#ifdef CYWEE_ALGO
    // cwm_algo_runing();
#endif
}

//0:left 1:right
void gsensor_side_local_set(uint8_t side)
{
#ifdef CYWEE_ALGO
    if (side != CYWEE_SIDE_LEFT && side != CYWEE_SIDE_RIGHT) {
        if (ux_get_ear_side()) {
            side = CYWEE_SIDE_RIGHT;
        } else {
            side = CYWEE_SIDE_LEFT;
        }
    }
    ear_status.local.gs_side = side;
    user_tws_msg_send(TWS_GSENSOR_SIDE_SYNC, 1, (uint8_t *)&ear_status.local.gs_side);
#endif
}

static void gsensor_time_out_handler(void)
{
return;
#ifdef CYWEE_ALGO
    if (gsensor_get_status.process_status) {
        TRACE(0, "[gsensor_status_get_start]DEVICE_TIMER_GSENSOR START");
        cwm_send_wear_state(1);
        cwm_algo_open(E_ALGO_IDX_EARSIDE_SYNC);
        cwm_dml_disable(IDX_ACCEL);
        device_timer_start(DEVICE_TIMER_GSENSOR, 30, gsensor_status_get_timer);
    }
#endif
}

static void gsensor_status_get_start(bool enable)
{
return;
    if (enable) {
        gsensor_get_status.process_status = 1;
        // device_msg_send(GSR_TIME_OUT, NULL, 0);
    } else {
        gsensor_get_status.process_status = 0;
        TRACE(0, "[gsensor_status_get_start]DEVICE_TIMER_GSENSOR STOP");
        device_timer_stop(DEVICE_TIMER_GSENSOR);
    }
    gsensor_get_status.data_num = 0;
}

//lwy 0509 testing
// static void gsensor_irq_handler(void)
// {
//     device_msg_send(GSR_INTERRUPT, NULL, 0);
// }

int32_t gsensor_init(void)
{
    gsensor_irq_init();
    // gsensor_irq_set(gsensor_irq_handler, USER_GPIO_IRQ_POLARITY_HIGH_RISING);//lwy 0509 testing

    if (gsensor_opt.init == NULL) {
        return 0;
    }
    return gsensor_opt.init();
}

static void gsensor_interrupt_handle()
{
    if (gsensor_opt.reset_interrupt) {
        gsensor_opt.reset_interrupt();
    }
}


#ifdef CYWEE_ALGO

static void cywee_algo_timer_handle(void const *param)
{
    //cwm_algo_runing();
    
    device_msg_send(UX_CYWEE_EVENT_RUNNING, NULL, 0);
}

osTimerDef(CYWEE_ALGO_TIMER_ID, cywee_algo_timer_handle);
static osTimerId cywee_algo_timer = NULL;
#define CYWEE_ALGO_TIMER_DELAY  20 //20ms
#endif

uint32_t gsensor_msg_handle(uint8_t type, uint8_t *value, uint8_t len)
{
    //GSENSOR_TRACE(0, "gsensor_msg_handle: %d", type);
    switch(type) {
        case GSR_INIT:
            //0509 lwy testing
            // gsensor_init();
            break;
        case GSR_INTERRUPT:
            gsensor_interrupt_handle();
            break;
        case GSR_TIME_OUT:
            gsensor_time_out_handler();
            break;
        case GSR_STATUS_DETECT_START:
            gsensor_status_get_start(true);
            break;
        case GSR_STATUS_DETECT_STOP:
            gsensor_status_get_start(false);
            break;

#ifdef CYWEE_ALGO
        case UX_CYWEE_EVENT_INIT:
            cwm_algo_init();
            if (cywee_algo_timer == NULL) {
                cywee_algo_timer = osTimerCreate(osTimer(CYWEE_ALGO_TIMER_ID), osTimerPeriodic, NULL);
#ifdef PRODUCT_BO1165
            osTimerStart(cywee_algo_timer, CYWEE_ALGO_TIMER_DELAY);
            cwm_algo_open(E_ALGO_IDX_TAP);
#endif
            }
            break;
        case UX_CYWEE_EVENT_DETECTED:
            cwm_send_wear_state(1);
            cwm_algo_open(E_ALGO_IDX_EARSIDE_SYNC);
            cwm_dml_disable(IDX_ACCEL);
#ifndef PRODUCT_BO1165
            osTimerStop(cywee_algo_timer);
            osTimerStart(cywee_algo_timer, CYWEE_ALGO_TIMER_DELAY);
#endif
            break;
        case UX_CYWEE_EVENT_DETECTED_STOP:
            cwm_algo_close(E_ALGO_IDX_EARSIDE_SYNC);
#ifndef PRODUCT_BO1165
            osTimerStop(cywee_algo_timer);
#endif
            break;
        case UX_CYWEE_EVENT_RUNNING:
            //TRACE(0, "algo_runing0 %d", hal_sys_timer_get());
            cwm_algo_runing();
            //TRACE(0, "algo_runing1 %d", hal_sys_timer_get());
            break;
#endif
        default:
            break;
    }
    return 0;
}

