#ifndef _STK8327_H__
#define _STK8327_H__

#ifdef __cplusplus
extern "C" {
#endif

#if KEY_DRIVER_SELECTION == KEY_DRIVER_STK8327

#define BASIC_MID_BASE         0
#define MY_MID (BASIC_MID_BASE + 38)

#define MSGID_GPIO_INT 1
#define MSGID_GPIO_TIMER 2
#define MSGID_GPIO_TIMER_CHECK 3

#define STK8327_CHIPID	0x26
// 当 SDO 连接到 VCC 时的 STK8327 的7位地址
#define STK8327_ADDR (0x1FU)
//bit0为读/写，bit1-bit7为地址位. 实际读写时不用再做移位
//读/写-1/0
#define STK8327_READ_ADDR (0X3F) 
#define STK8327_WRITE_ADDR (0X3E)

#define STK8327_INT_GPIO        GPIO_CUSTOMIZE_5
#define STK8327_INT_GPIO_DEFAULT        IOT_AONGPIO_01
#define GSENSOR_STK8327_INT_SCL IOT_GPIO_63  // I2C SCL 引脚
#define GSENSOR_STK8327_INT_SDA IOT_GPIO_65  // I2C SDA 引脚

#define STK8327_TIME_MS		         430
#define TOUCH_KEY_DEBOUNCE_MS        130

#define fifo_level 48
#define FRONT_BACK_BOUNDARY		(fifo_level/2)

#define stk8327_QUIET_IN_NUM 37
#define stk8327_QUIET_NO_OUT_NUM 45
#define stk8327_QUIET_FIST_OUT_NUM 100

#define stk8327_QUIET_CNT 20
#define stk8327_QUIET_TIMER 3

void stk8327_init(key_callback_t callback);
void stk8327_deinit(bool_t wakeup_enable);
void stk8327_set_param(const key_id_cfg_t *id_cfg, const key_time_cfg_t *time_cfg);
uint8_t mc3419_check(void);
void stk8327_config(void);
void stk8327_inbox_close_gsensor(void);
void stk8327_outbox_open_gsensor(void);
void get_stk8327_getregister_data(bool state);
uint16_t stk8327_get_quiet_cnt(void);

#ifdef OWS_ATE_TEST
void cli_get_stk8327_getregister_data(uint8_t *buffer, uint32_t bufferlen);
#endif

#endif

#ifdef __cplusplus
}
#endif

#endif
