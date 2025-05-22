#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "cwm_customio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "user_debug.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "stk8327.h"
#include "system.h"
#include "gsensor.h"
#include "system.h"
#include "ux_wear.h"
#include "ux_sdk_adapt.h"
#include "app_ibrt_middleware.h"
#include "tws_msg_sync.h"
#include "ux_main.h"
#include "norflash_api.h"

extern uint32_t __cywee_license_start[];
extern uint32_t __cywee_license_end[];
#define CYWEE_LICENSE_SECTION_SIZE 0x1000

/*****************************以下参数需要结合客户选用的方案进行配置***************************************************/
#define CWM_DEFAUL_ODR     63
const uint16_t defautl_odr = CWM_DEFAUL_ODR;
const int dml_vendor_config[16] = {1,11130200};                                              /*CID(17)*/
const int dml_hw_config[16] = {1,2,0,0,0,0,6003202,1+8};                                     /*CID(402)*/
const int dml_ag_config[16] = {1,1,1,2,1,0,25,0,CWM_DEFAUL_ODR,16,1000,0,0};                 /*CID(403)*/
const int dml_mag_config[16] = {1,1,1,1,1,0,0,4,CWM_DEFAUL_ODR};                             /*CID(404)*/
const int dml_ag_pref_config_default[16] = {1,0,0,110,110,100};                              /*CID(410)*/
const int dml_ag_pref_config_standby[16] = {1,0,0,100};                                      /*CID(410)*/
const int dml_log_config[16] = {1,0,0,1+2+4+8,64+5,1,-1-1-2-4-8-16-8192,-1};                 /*CID(0)*/
const int dml_log_debug_config[16] = {1,4+8};                                                /*CID(405)*/
const int dml_hs_orien_config[16] = {1,-1,0,15,0,2,1,0,0,0,0,0,0,2};                         /*CID(300)*/
const int dml_ear_fall_config[16] = {1,4,2};                                                 /*CID(304)*/
const int dml_hs_intf_config[16] = {1,0,0,0,0};                                              /*CID(307)*/
const int dml_hs_intf_config_right[16] = {1,0,0,0,0};                                        /*CID(307)*/ 
const int dml_hs_intf_config_left[16] = {1,0,180,180,0};                                     /*CID(307)*/  
const int dml_hs_run_init_angle_config[16] = {1,2,0,0,0};                                    /*CID(306)*/
const int dml_spv_config[16] = {1,5,5,CWM_DEFAUL_ODR,28400000,3000,120000,50000,7000000};    /*CID(113)*/
const int dml_hs_tap_config[16] = {1,2+4+16,3};                                              /*CID(312)*/
const int dml_hs_earside_config[16] = {1,CWM_DEFAUL_ODR,0,0,0,30};                           /*CID(317)*/
const uint8_t standby_sensor_off = 1;
const uint8_t data_collection_on = 0;
const float algo_quiet_lev = 0.15f;
const uint32_t algo_quiet_timeout_min = 60*10;
const int dml_left_side_axis = 0;
const int dml_right_side_axis = 19;
const cwm_headset_mode_t headset_mode = CWM_PAIRS_MODE;             /*单耳配置为 CWM_SINGLE_MODE，双耳配置为 CWM_PAIRS_MODE*/

static void utoa_simple(unsigned int val, char *buf);
static void itoa_simple(int val, char *buf);

uint32_t lock;


extern uint32_t __cwm_license_data_start[];
extern uint32_t __cwm_license_data_end[];
typedef struct
{
	uint8_t				data[128];
} CWM_LICENSE_DATA_T;

//确认cwm_license_data里面是否是固定数据，若是加const
static CWM_LICENSE_DATA_T cwm_license_data __attribute__((used, section(".__cwm_license_data_table")));

unsigned char SEC_FILE_KEY[95];

int cm__be1__mac_ux1_init(void);
int cm__be1__mac_deinit(void);

/*****************************客户需要实现这个打印接口，方便相关模块可以进行标准格式打印********************************/
/* 新增轻量级格式化函数 */
void light_vsnprintf(char *buf, const char *fmt, va_list *args)
{
    char *p = buf;
    const char *s;
    int num;
    unsigned int unum;
    char num_buf[16]; // 足够存放32位整数（-2147483648）

    while (*fmt) {
        if (*fmt != '%') {
            *p++ = *fmt++;
            continue;
        }

        switch (*++fmt) {
            case 'd':
                num = va_arg(*args, int);
                itoa_simple(num, num_buf);
                s = num_buf;
                while (*s) *p++ = *s++;
                break;
                
            case 'u':
                unum = va_arg(*args, unsigned int);
                utoa_simple(unum, num_buf);
                s = num_buf;
                while (*s) *p++ = *s++;
                break;
                
            case 's':
                s = va_arg(*args, char *);
                while (*s) *p++ = *s++;
                break;
                
            default:
                *p++ = '%';
                *p++ = *fmt;
                break;
        }
        fmt++;
    }
    *p = '\0';
}

/* 轻量级整数转字符串 */
static void itoa_simple(int val, char *buf)
{
    char *p = buf;
    int sign = 0;
    
    if (val < 0) {
        sign = 1;
        val = -val;
    }
    
    do {
        *p++ = (val % 10) + '0';
        val /= 10;
    } while (val > 0);
    
    if (sign) *p++ = '-';
    
    *p-- = '\0';
    
    // 反转字符串
    char *start = buf;
    while (start < p) {
        char temp = *start;
        *start = *p;
        *p = temp;
        start++;
        p--;
    }
}

/* 无符号整数转字符串 */
static void utoa_simple(unsigned int val, char *buf)
{
    char *p = buf;
    
    do {
        *p++ = (val % 10) + '0';
        val /= 10;
    } while (val > 0);
    
    *p-- = '\0';
    
    // 反转字符串
    char *start = buf;
    while (start < p) {
        char temp = *start;
        *start = *p;
        *p = temp;
        start++;
        p--;
    }
}

int cwm_app_debug(const char * format,...)
{
    char str[128] = {0};
    va_list args;
    va_start(args, format);
    light_vsnprintf(str, format, &args);  // 替换原有的f_vsprintf
    va_end(args);
	
    TRACE(0,str);
    return 0;
}



/****************************客户移植算法库，DML库需要实现以下接口，并注册到 【customio_os_api】 中********************************/
/* I2C 读接口
regLength 和 busIndex 可以不用
支持连续的读
*/
int OS_algo_i2c_read(uint16_t slaveAddr, uint16_t reg, int regLength, uint8_t *readData, int readDataSize, int busIndex)
{
    return skt8327_i2c_read((uint8_t)reg, readData, (uint8_t)readDataSize);
}

/* I2C 写接口
regLength 和 busIndex 可以不用
支持连续的写
*/
int OS_algo_i2c_write(uint16_t slaveAddr, uint16_t reg, int regLength, uint8_t *writeData, int writeDataSize, int busIndex)
{
    return skt8327_i2c_write((uint8_t)reg, (uint8_t)(*writeData));
}

/*获取时间接口
lib 为了可以实现整个架构，所以需要这个 API 来让 lib 获得现在的时间
这个时间是从系统开机到呼叫这个 API 的时间，单位为 纳秒，为 10 的 -9 次方秒，所需的格式为 uint64_t ，虽然单位是纳秒，但是精度可以到毫秒即可，为 10 的 -3 次方秒
例如要回传 5 ms，则回传值为5 000000 ns 
若客户系统是可以休眠的，则这个 API 回传的时间要包含休眠时的时间
*/
uint64_t OS_algo_get_time_ns(void)
{
    uint32_t time_ticks = hal_sys_timer_get();
    uint64_t time_us = TICKS_TO_US(time_ticks);
    return time_us*1000;
}

/*延时接口
单位为微秒
*/
void OS_algo_usleep(uint32_t udelay)
{
    hal_sys_timer_delay_us(udelay);
}

/* lib 除错打印接口
lib 的除错信息输出是利用这个 API 来实现，请客户接至系统的 LOG 输出功能，并确保不会掉 LOG 
呼叫这个 API 后，最佳状态为一行可输出 200 个字以上，注意不包含客户自行填入的前缀字
*/
int OS_algo_printstr(const char * format)
{
    TRACE(0, format);
    return 0;
}

os_api customio_os_api = {
    .dbgOutput = OS_algo_printstr,
    .GetTimeNs = OS_algo_get_time_ns,
    .uSleep = OS_algo_usleep,
    .i2cRead = OS_algo_i2c_read,
    .i2cWrite = OS_algo_i2c_write,
};


/****************************客户移植耳机标准应用库需要实现以下功能接口，并注册到【customio_func_api】 中********************************/
/*进入临界区
客户需要依据自己的平台实现中断保护的进入
*/
void customio_taskENTER_CRITICAL(void)
{
    lock = int_lock_global();
}

/*退出临界区
客户需要依据自己的平台实现中断保护的退出
*/
void customio_taskEXIT_CRITICAL(void)
{
    int_unlock_global(lock);
}

void cywee_license_init(void)
{
	enum NORFLASH_API_RET_T result;
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;
	uint32_t lock;
    enum NORFLASH_API_RET_T res;

    hal_norflash_get_size(HAL_FLASH_ID_0,
                    NULL,
                    &block_size,
                    &sector_size,
                    &page_size);
    result = norflash_api_register(NORFLASH_API_MODULE_ID_CYWEE_LICENSE,
                    HAL_FLASH_ID_0,
                    ((uint32_t)__cywee_license_start),
                    (uint32_t)__cywee_license_end - (uint32_t)__cywee_license_start,
                    block_size,
                    sector_size,
                    page_size,
                    CYWEE_LICENSE_SECTION_SIZE,
                    NULL
                    );
    ASSERT(result == NORFLASH_API_OK,"cywee_license_init: module register failed! result = %d.", result);

	lock = int_lock_global();

    res = norflash_api_read(NORFLASH_API_MODULE_ID_CYWEE_LICENSE, (uint32_t)__cywee_license_start, (uint8_t *)SEC_FILE_KEY, sizeof(SEC_FILE_KEY));
	TRACE(1, "%s res=%d", __func__, res);
    int_unlock_global(lock);

    DUMP8("%02x ", SEC_FILE_KEY, sizeof(SEC_FILE_KEY));
}


/*写入算法密钥
这部分接口的实现和客户实际使用的算法库相关，请在 Cyweemotion FAE 的协助下进行实现
*/
void customio_listen_pre(void)
{
    customio_taskENTER_CRITICAL();
    cm__be1__mac_ux1_init();
}

void customio_listen_after(void)
{
    cm__be1__mac_deinit();
    customio_taskEXIT_CRITICAL();
}

void customio_set_security_addr(uint32_t* addr,uint32_t* len)
{
    cywee_license_init();
    *addr = (uint32_t)SEC_FILE_KEY;
    *len = sizeof(SEC_FILE_KEY);
}

/*判断主从耳: 左 1 == 主耳 / 右 0 == 从耳
客户需要依据自己的平台实现主从耳的判断，并赋值给 role
*/
uint8_t customio_role_is_master(void)
{
    if (ux_get_ear_side()) {
        return 0;
    } else {
        return 1;
    }
}

/*主耳通过蓝牙接口，向从耳发送左右耳识别同步信息
unsigned char earside_buffer[50];
客户只需要依据自己的平台实现主耳向从耳发送数据的蓝牙接口,将其与 master_tx_earside_sync_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_mas_send_earside_sync_val(uint8_t* data, uint16_t len)
{
    user_tws_msg_send(TWS_CYWEE_MSG_SYNC, len, data);
}

/*从耳通过蓝牙接口，向主耳发送左右耳识别同步信息
unsigned char earside_buffer[50];
客户只需要依据自己的平台实现从耳向主耳发送数据的蓝牙接口,将其与 sla_tx_earside_sync_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_sla_send_earside_sync_val(uint8_t* data, uint16_t len)
{
    user_tws_msg_send(TWS_CYWEE_MSG_SYNC, len, data);
}

heset_func_api_t customio_func_api = {
    .taskENTER_CRITICAL = customio_taskENTER_CRITICAL,
    .taskEXIT_CRITICAL = customio_taskEXIT_CRITICAL,
    .listen_pre = customio_listen_pre,
    .listen_after = customio_listen_after,
    .set_security_addr = customio_set_security_addr,
    .role_is_master = customio_role_is_master,
    .mas_send_earside_sync_val = customio_mas_send_earside_sync_val,
    .sla_send_earside_sync_val = customio_sla_send_earside_sync_val,
};

/****************************客户移植耳机标准应用库需要实现以下数据获取接口，并注册到【customio_data_api】中********************************/
/*算法输出密钥状态
0: 这个晶片不支援此api，标示为不合法晶片
1: 合法的security_code
2: 晶片未写入security_code，标示为不合法晶片
3: 晶片有写入security_code，但验证后不合法
4: 略过security_code的验证，标示为不合法晶片
5: 有输入认证档的位址，但是档案不合法
6. 有输入认证档的位址，但是uid/mac不在认证档的清单里面
*/
void customio_notify_security_state(int state)
{
    TRACE(0, "[algo] customio_notify_security_state: %d\n",state);
    user_best_ibrt_struct.cywee_security_state = state;
}

/*算法输出 earside 算法数据
side：（-2: Fail, -1: Unknown, 0: not decided, 1: Left, 2: Right）
*/
void customio_notify_earside(int32_t side)
{
    TRACE(0, "[customio]earside: %d\n", side);
    ux_cywee_algo_detect_stop();
    gsensor_side_local_set(side);
    user_timer_ctrl_start(500, (uint32_t)ux_audio_channel_select, 0, 0, 0);
}

heset_data_api_t customio_data_api = {
    .notify_security_state = customio_notify_security_state,
    .notify_earside = customio_notify_earside,
};
