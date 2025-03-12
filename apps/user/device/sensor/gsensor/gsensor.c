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

#define GSENSOR_DEBUG_OPEN

#ifdef GSENSOR_DEBUG_OPEN
#define GSENSOR_TRACE(n, s, ...)    USER_TRACE(n, "[GSR]" s, ##__VA_ARGS__)
#else
#define GSENSOR_TRACE(...)
#endif

#define GSENSOR_XYZ_DATA    3
#define GSENSOR_X_AXIS      0
#define GSENSOR_Y_AXIS      1
#define GSENSOR_Z_AXIS      2

// static int16_t g_nock_cnt = 0;    // 敲击次数
// static int32_t g_time_start = 0;    // 敲击后计时

static int16_t g_xyz_data[GSENSOR_XYZ_DATA] = {0};    // 敲击次数

static void gsensor_timer_handler(void const *param);
osTimerDef (GSENSOR, gsensor_timer_handler);
static osTimerId g_gsensor_timer = NULL;

// #define GSENSOR_TIMER_PERIOD_MS    430
// static void gsensor_timer_start(void)
// {
//     if (g_gsensor_timer) {
//         if (osTimerIsRunning(g_gsensor_timer)) {
//             osTimerStop(g_gsensor_timer);
//         }
//         osTimerStart(g_gsensor_timer, GSENSOR_TIMER_PERIOD_MS);
//     } else {
//         GSENSOR_TRACE(0, "gsensor_timer_start fail\n");
//     }
// }

static void gsensor_timer_handler(void const *param)
{
    device_msg_send(GSR_TIME_OUT, NULL, 0);
}

static void gsensor_time_out_handler(void)
{
    if (gsensor_opt.get_data == NULL) {
        return;
    }
    gsensor_opt.get_data(g_xyz_data, sizeof(g_xyz_data) / sizeof(g_xyz_data[0]));
    // GSENSOR_TRACE(0, "[gsensor] get data x:%d y:%d z:%d\n", g_xyz_data[0], g_xyz_data[1], g_xyz_data[2]);
    // switch (g_nock_cnt) {
    //     case 1:
    //         break;
    //     case 2:
    //         GSENSOR_TRACE(0, "stk8327 nock double \n");
    //         break;
    //     default:
    //         break;
    // }
    // g_nock_cnt = 0; // reset count
    // g_time_start = 0;
}

#define RATIO_CRIT_NUM    10
#define TOUCH_KEY_DEBOUNCE_MS        130
// static void gsensor_check_nock_operation(void)
// {
//     uint32_t time = 0;
//     uint32_t cur_time = system_time_ms_get() / 1000;    // uint32_t curr_tick = system_time_ms_get();    // ms
//     int tap_ratio = gsensor_opt.get_tap_ratio();

//     if (tap_ratio >= RATIO_CRIT_NUM) {
//         g_nock_cnt++;
//         if (g_nock_cnt == 1) {
//             g_time_start = cur_time;
//             gsensor_timer_start();
//         } else {
//             time = cur_time - g_time_start;
//             if (time < TOUCH_KEY_DEBOUNCE_MS) {
//                 g_nock_cnt--;
//             } else {
//                 g_time_start = cur_time;
//                 gsensor_timer_start();
//             }
//         }
//     }
// }

static void gsensor_irq_handler(void)
{
    // gsensor_int_disable();
    device_msg_send(GSR_INTERRUPT, NULL, 0);
}

static int32_t gsensor_init(void)
{
    gsensor_irq_init();
    gsensor_irq_set(gsensor_irq_handler, USER_GPIO_IRQ_POLARITY_HIGH_RISING);

    // g_gsensor_timer = osTimerCreate(osTimer(GSENSOR), osTimerOnce, NULL);
    g_gsensor_timer = osTimerCreate(osTimer(GSENSOR), osTimerPeriodic, NULL);
    if (g_gsensor_timer) {
        osTimerStart(g_gsensor_timer, 2000);
    } else {
        GSENSOR_TRACE(0, "gsensor_timer_start fail\n");
    }

    if (gsensor_opt.init == NULL) {
        return 0;
    }
    return gsensor_opt.init();
}

static void gsensor_interrupt_handle()
{
    // gsensor_check_nock_operation();

    if (gsensor_opt.reset_interrupt) {
        gsensor_opt.reset_interrupt();
    }
    // gsensor_int_enable();
}

static uint8_t gsensor_ear_side_config(void)
{
    uint8_t ear_side;

    if (gsensor_opt.get_data == NULL) {
        return -1;
    }
    gsensor_opt.get_data(g_xyz_data, sizeof(g_xyz_data) / sizeof(g_xyz_data[0]));

    ear_side = (g_xyz_data[GSENSOR_X_AXIS] < 0) ? UX_EAR_SIDE_LEFT : UX_EAR_SIDE_RIGHT;

    GSENSOR_TRACE(0, "ear side config %d", ear_side);
    // ux_set_ear_side(ear_side);
    // bt_ibrt_middleware_set_side(ear_side);
    if (ear_side == UX_EAR_SIDE_LEFT) {
        a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);
    } else {
        a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);
    }
    return 0;
}

uint32_t gsensor_msg_handle(uint8_t type, uint8_t *value, uint8_t len)
{
    GSENSOR_TRACE(0, "gsensor_msg_handle: %d", type);
    switch(type) {
        case GSR_INIT:
            gsensor_init();
            break;
        case GSR_INTERRUPT:
            gsensor_interrupt_handle();
            break;
        case GSR_TIME_OUT:
            gsensor_time_out_handler();
            break;
        case GSR_EAR_SIDE_CFG:
            gsensor_ear_side_config();
            break;
        default:
            break;
    }
    return 0;
}

