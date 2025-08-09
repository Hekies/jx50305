#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "cwm_customio.h"
/*某些平台会使用 printf 函数，需要 include "stdio.h" */
/*平台相关头文件*/
//#include "FreeRTOS.h"
//#include "task.h"
#include "user_debug.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "stk8327.h"
#include "system.h"
#include "gsensor.h"
#include "ux_wear.h"
#include "ux_sdk_adapt.h"
#include "app_ibrt_middleware.h"
#include "tws_msg_sync.h"
#include "ux_main.h"
#include "norflash_api.h"
#include "system.h"

static bool cywee_run_flag = false;//赛威算法运行的标志

extern uint32_t __cywee_license_start[];
extern uint32_t __cywee_license_end[];
#define CYWEE_LICENSE_SECTION_SIZE 0x1000

extern uint32_t __cwm_license_data_start[];
extern uint32_t __cwm_license_data_end[];

#define CWM_TRACE  TRACE

typedef struct
{
	uint8_t				data[128];
} CWM_LICENSE_DATA_T;

//确认cwm_license_data里面是否是固定数据，若是加const
static CWM_LICENSE_DATA_T cwm_license_data __attribute__((used, section(".__cwm_license_data_table")));
#ifndef PRODUCT_BO1165
unsigned char SEC_FILE_KEY[95];
#else
unsigned char SEC_FILE_KEY[95];
#endif
int cm__be1__mac_ux1_init(void);
int cm__be1__mac_deinit(void);

static uint32_t cwlock;

#ifdef PRODUCT_PM136
/*****************************以下参数需要结合客户选用的方案进行配置***************************************************/
#define CWM_DEFAUL_ODR     63
const uint16_t defautl_odr = CWM_DEFAUL_ODR;
const int dml_vendor_config[16] = {1,11130200};                                              /*CID(17)*/
const int dml_hw_config[16] = {1,2,0,0,0,0,6003202,1+8};                                     /*CID(402)*/
const int dml_ag_config[16] = {1,1,1,2,1,0,25,0,CWM_DEFAUL_ODR,16,1000,0,0};                 /*CID(403)*/
const int dml_mag_config[16] = {1,1,1,1,1,0,0,4,CWM_DEFAUL_ODR};                             /*CID(404)*/
const int dml_ag_pref_config_default[16] = {1,0,0,110,110,100};                              /*CID(410)*/
const int dml_ag_pref_config_standby[16] = {1,0,0,100};                                      /*CID(410)*/
const int dml_log_config[16] = {1,0,0,1+2+4+8,64+5,0,-1-1-2-4-8-16-8192,-1};                 /*CID(0)*/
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
#else


/*****************************以下参数需要结合客户选用的方案进行配置***************************************************/
#define SENSOR_DEFAULT_ODR     100
#define ALGO_RESAMPLE_ODR      100
const uint16_t sensor_defautl_odr = SENSOR_DEFAULT_ODR;
const uint16_t algo_resample_odr = ALGO_RESAMPLE_ODR;
const int dml_vendor_config[16] = {1,11130200};                                                       /*CID(17)*/
const int dml_hw_config[16] = {1,2,0,0,0,0,6003202,1+4};                                       /*CID(402)*/
const int dml_ag_config[16] = {1,1,1,2,1,0,25,0,sensor_defautl_odr,16,1000,0,0};               /*CID(403)*/
const int dml_mag_config[16] = {1,1,1,1,1,0,0,4,sensor_defautl_odr};                           /*CID(404)*/
const int dml_ag_pref_config_default[16] = {1,0,0,120,120,100};                                /*CID(410)*/
const int dml_ag_pref_config_standby[16] = {1,0,0,100};                                        /*CID(410)*/
const int dml_log_config[16] = {1,0,0,1+4+8,5,0,-1-1-2-4-8-16-8192,-1};                /*CID(0)*/
const int dml_log_debug_config[16] = {1,0};                                           /*CID(405)*/
const int dml_hs_orien_config[16] = {1,0,0,15,0,2,1,0,0,0,0,0,0,2};                            /*CID(300)*/
const int dml_ear_fall_config[16] = {1,4,2};                                                   /*CID(304)*/
const int dml_hs_intf_config[16] = {1,0,0,0,0};                                                /*CID(307)*/
const int dml_hs_intf_config_right[16] = {1,0,0,0,0};                                          /*CID(307)*/ 
const int dml_hs_intf_config_left[16] = {1,0,180,180,0};                                       /*CID(307)*/  
const int dml_hs_run_init_angle_config[16] = {1,2,0,0,0};                                      /*CID(306)*/
const int dml_spv_config[16] = {1,5,5,sensor_defautl_odr,28400000,3000,120000,50000,7000000};  /*CID(113)*/
const int dml_hs_tap_config[16] = {1,2+4,2,0,0,0,0,0,0};                                       /*CID(312)*/
const int dml_hs_earside_config[16] = {1,0,0,0,0,30,0,2};                                      /*CID(317)*/
const int dml_hs_gesture_config[16] = {1,1,0,0,0,0,1,1,0,1,1,1,0,0,0,0};                       /*CID(309)*/
const uint8_t standby_sensor_off = 1;
const uint8_t data_collection_on = 0;
const float algo_quiet_lev = 0.15f;
const uint32_t algo_quiet_timeout_min = 60*10;
const int dml_left_side_axis = 0;
const int dml_right_side_axis = 0;
const int dml_left_side_axis_ows = 21;
const int dml_right_side_side_ows = 9;
const uint8_t bmi325_tap_on = 0;                               
const cwm_headset_mode_t headset_mode = CWM_PAIRS_MODE;             /*单耳配置为 CWM_SINGLE_MODE，双耳配置为 CWM_PAIRS_MODE*/


#endif
/*****************************客户需要实现这个打印接口，方便相关模块可以进行标准格式打印********************************/
int cwm_app_debug(const char * format,...)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    char str[256] = {0};
    va_list    args;
    va_start(args, format);
    f_vsprintf(str, format, &args);
    va_end(args);
	cwm_priv_debug(str);
	return 0;
#else
	return 0;
#endif	
}

/*****************************客户需要实现这个初始化接口，完成相关功能的初始化工作************************************/
void customio_init(void)
{
    //test_hardware_init();
}


/****************************客户移植算法库，DML库需要实现以下接口，并注册到 【customio_os_api】 中********************************/
/* I2C 读接口
regLength 和 busIndex 可以不用
支持连续的读
*/
static int OS_algo_i2c_read(uint16_t slaveAddr, uint16_t reg, int regLength, uint8_t *readData, int readDataSize, int busIndex)
{
    return skt8327_i2c_read((uint8_t)reg, readData, (uint8_t)readDataSize);
}

/* I2C 写接口
regLength 和 busIndex 可以不用
支持连续的写
*/
static int OS_algo_i2c_write(uint16_t slaveAddr, uint16_t reg, int regLength, uint8_t *writeData, int writeDataSize, int busIndex)
{
    return skt8327_i2c_write(  (uint8_t)reg, writeData, writeDataSize);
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
    uint64_t time_ms = TICKS_TO_MS(time_ticks);
    return time_ms*1000000;
}

/*延时接口
单位为微秒
*/
static void OS_algo_uSleep(uint32_t us)
{
    hal_sys_timer_delay_us(us);
}

/* lib 除错打印接口
lib 的除错信息输出是利用这个 API 来实现，请客户接至系统的 LOG 输出功能，并确保不会掉 LOG 
呼叫这个 API 后，最佳状态为一行可输出 200 个字以上，注意不包含客户自行填入的前缀字
*/
static int OS_algo_printstr(const char * format)
{
    //TRACE(0, "[OS_algo_printstr]");
    //TRACE(0, format);
    return 0;
}

os_api customio_os_api = {
    .dbgOutput = OS_algo_printstr,
    .GetTimeNs = OS_algo_get_time_ns,
    .uSleep = OS_algo_uSleep,
    .i2cRead = OS_algo_i2c_read,
    .i2cWrite = OS_algo_i2c_write,
};


/****************************客户移植耳机标准应用库需要实现以下功能接口，并注册到【customio_func_api】 中********************************/
/*进入临界区
客户需要依据自己的平台实现中断保护的进入
*/
static void customio_taskENTER_CRITICAL(void)
{
    cwlock = int_lock_global();
}
/*退出临界区
客户需要依据自己的平台实现中断保护的退出
*/
static void customio_taskEXIT_CRITICAL(void)
{
    int_unlock_global(cwlock);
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
static void customio_listen_pre(void)
{
    customio_taskENTER_CRITICAL();
    cm__be1__mac_ux1_init();
}
static void customio_listen_after(void)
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



/*判断主从耳:  1 == 主耳 / 0 == 从耳
客户需要依据自己的平台实现主从耳的判断，并赋值给 role
*/
static uint8_t customio_role_is_master(void)
{
    if (ux_get_ear_side()) {
        return 1;
    } else {
        return 0;
    }
}

#ifdef PRODUCT_BO1165

/*判断左右耳（OWS）:  1 == 左耳 / 0 == 右耳
此接口专供开放式耳机方案的客户使用
客户需要依据自己的硬件判断左右耳，并赋值给 side
*/
static uint8_t customio_side_is_left_ows(void)
{
    uint8_t dir = ux_get_ear_side();
    TRACE(0,"%s dir:%s",__func__,(dir==UX_EAR_SIDE_LEFT)?"left":"right");
    return (dir == UX_EAR_SIDE_LEFT);
}
/*判断左右耳:  1 == 左耳 / 0 == 右耳
客户需要依据自己的平台实现左右耳的判断，并赋值给 side
使用开放式耳机方案的用户不用实现这个接口
*/
// static uint8_t customio_side_is_left(void)
// {
//     if (ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
//         return 1;
//     } else {
//         return 0;
//     }
// }

/*从 FLASH 中读取 SPV 校正数据
客户需要依据自己的平台实现 spv 校正数据从 FLASH 中正常读取
*/
static void customio_read_flash_cali(uint8_t* data,uint32_t len)
{
}

/*往 FLASH 中写入 SPV 校正数据
客户需要依据自己的平台实现将 spv 校正数据正常写入 FLASH 中
*/
static void customio_save_flash_cali(uint8_t* data,uint32_t len)
{
}

/*从 FLASH 中读取 佩戴校正数据
客户需要依据自己的平台实现佩戴校正数据从 FLASH 中正常读取
*/
static void customio_read_flash_eul(uint8_t* data,uint32_t len)
{
}

/*往 FALSH 中写入 佩戴校正数据
客户需要依据自己的平台实现将佩戴校正数据正常写入 FLASH 中
*/
static void customio_save_flash_eul(uint8_t* data,uint32_t len)
{
}

/*主从耳蓝牙配对成功后,计算出同步数据（mas_val）在从主耳传输到从耳的时间（单位：ms）
客户需要依据自己的平台实现传输时间的计算，并赋值给 time
*/
static int32_t customio_ble_get_diff_time(void)
{
	int32_t time = 0;
	
	return time;
}

/*主耳通过蓝牙发送接口，向从耳发送 mas_val
struct sync_mas_val{
	uint32_t mode;
	int32_t ori_buff[11];
	uint64_t time;
};
客户只需要依据自己的平台实现主耳向从耳发送数据的蓝牙接口,将其与 master_tx_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_ble_send_mas_val(uint8_t * data, uint16_t len)
{
}

/*从耳通过蓝牙发送接口，向主耳发送 sla_val
struct sync_sla_val{
	uint32_t mode;
	int32_t update_buff[11];
};
客户只需要依据自己的平台实现从耳向主耳发送数据的蓝牙接口,将其与 sla_tx_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_ble_send_sla_val(uint8_t * data, uint16_t len)
{
}

/*配置敲击功能
1.此接口需要搭配 bmi325_tap_on = 1
2.此接口需要搭配特定的 DML 库（BMI325）使用，否则无法正常调用接口 dml_bmi325_set_feature_config 
*/
static void customio_bmi325_tap_config(void)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)	
	typedef struct {
    /*************** TAP CONFIG refer to bmi325 datasheet ***************/
    /*! Axis selection */
    int axis_sel;

    /*! Wait time */
    int wait_for_timeout;

    /*! Maximum number of zero crossing expected around a tap */
    int max_peaks_for_tap;

    /*! Mode for detection of tap gesture */
    int mode;

    /*! Minimum threshold for peak resulting from the tap */
    int tap_peak_thres;

    /*! Maximum duration between each taps */
    int max_gest_dur;

    /*! Maximum duration between positive and negative peaks to tap */
    int max_dur_between_peaks;

    /*! Maximum duration for which tap impact is observed */
    int tap_shock_settling_dur;

    /*! Minimum duration between two tap impact */
    int min_quite_dur_between_taps;

    /*! Minimum quite time between the two gesture detection */
    int quite_time_after_gest;
    /*************** TAP CONFIG refer to bmi325 datasheet ***************/



    /*! Enable single tap detection: 0: disable, 1: enable */
    int s_tap_enable;

    /*! Enable double tap detection: 0: disable, 1: enable */
    int d_tap_enable;

    /*! Enable triple tap detection: 0: disable, 1: enable */
    int t_tap_enable;

    /*! Tap INT pin select: 1:int pin 1, 2:int pin 2*/
    int int_pin;

} dml_bmi325_tap_cfg_t;
    void dml_bmi325_set_feature_config(dml_bmi325_tap_cfg_t *cfg);
    dml_bmi325_tap_cfg_t m_bmi325_tap;
	m_bmi325_tap.axis_sel = 2;
	m_bmi325_tap.wait_for_timeout = 1;
	m_bmi325_tap.max_peaks_for_tap = 5;
	m_bmi325_tap.mode = 1;
	m_bmi325_tap.tap_peak_thres = 400;        //0x2C     //0x5A
	m_bmi325_tap.max_gest_dur = 0x11;
	m_bmi325_tap.max_dur_between_peaks = 5;  //0x0f
	m_bmi325_tap.tap_shock_settling_dur = 5; //0x0f
	m_bmi325_tap.min_quite_dur_between_taps = 7;
	m_bmi325_tap.quite_time_after_gest = 5;
	m_bmi325_tap.s_tap_enable = 1;
	m_bmi325_tap.d_tap_enable = 1;
	m_bmi325_tap.t_tap_enable = 1;
	m_bmi325_tap.int_pin = 2;

	dml_bmi325_set_feature_config(&m_bmi325_tap);
#endif
}

/*检测敲击状态
1.此接口需要搭配 bmi325_tap_on = 1
2.此接口需要搭配特定的 DML 库（BMI325）使用，否则无法正常调用接口 dml_bmi325_is_tap_detected
*/
static int32_t customio_bmi325_tap_detected(void)
{
    int val = 0;
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    extern int dml_bmi325_is_tap_detected(void);
    val = dml_bmi325_is_tap_detected();
#endif
    return val;
}
#endif
/*主耳通过蓝牙接口，向从耳发送左右耳识别同步信息
unsigned char earside_buffer[50];
客户只需要依据自己的平台实现主耳向从耳发送数据的蓝牙接口,将其与 master_tx_earside_sync_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_mas_send_earside_sync_val(uint8_t* data, uint16_t len){
    user_tws_msg_send(TWS_CYWEE_MSG_SYNC, len, data);
}

/*从耳通过蓝牙接口，向主耳发送左右耳识别同步信息
unsigned char earside_buffer[50];
客户只需要依据自己的平台实现从耳向主耳发送数据的蓝牙接口,将其与 sla_tx_earside_sync_data 进行替换，
参数则直接沿用 data,len 即可,因为此接口为底层自动调用，参数也为底层自动传入
*/
static void customio_sla_send_earside_sync_val(uint8_t* data, uint16_t len){
    user_tws_msg_send(TWS_CYWEE_MSG_SYNC, len, data);
}

heset_func_api_t customio_func_api = {
    .taskENTER_CRITICAL = customio_taskENTER_CRITICAL,
    .taskEXIT_CRITICAL = customio_taskEXIT_CRITICAL,
    .listen_pre = customio_listen_pre,
    .listen_after = customio_listen_after,
    .set_security_addr = customio_set_security_addr,
    .role_is_master = customio_role_is_master,
#ifdef PRODUCT_BO1165
    .side_is_left_ows = customio_side_is_left_ows,
    //.side_is_left = customio_side_is_left,
    .read_flash_cali = customio_read_flash_cali,
    .save_flash_cali = customio_save_flash_cali,
    .read_flash_eul = customio_read_flash_eul,
    .save_flash_eul = customio_save_flash_eul,
    .ble_get_diff_time = customio_ble_get_diff_time,
    .ble_send_mas_val = customio_ble_send_mas_val,
    .ble_send_sla_val = customio_ble_send_sla_val,
    .bmi325_tap_config = customio_bmi325_tap_config,
    .bmi325_tap_detected = customio_bmi325_tap_detected,
#endif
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
static void customio_notify_security_state(int state)
{
    CWM_TRACE(0,"[algo] customio_notify_security_state: %d\n",state);
    user_best_ibrt_struct.cywee_security_state = state;
}

#ifdef PRODUCT_BO1165

/*算法输出 spv 校正结果
校正结果枚举：
    enum{
        E_CALI_FAIL,//失败
        E_CALI_RUNNING,//执行中
        E_CALI_SUCCESS,//成功
    };
whl：整机校正结果。
pcba：pcba 校正结果。
sixf：六面校正结果。
*/
static void customio_notify_spv_cali_result(uint16_t whl,uint16_t pcba,uint16_t sixf)
{
    CWM_TRACE(0,"[customio]customio_notify_spv_cali_result:whl=%d, pcba=%d, sixf=%d [2==success / 0==fail]\n",
        whl,
        pcba,
        sixf); 
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
	slave_tx_spv_state(whl,pcba,sixf);
#endif
}

/*算法输出 佩戴校正结果
steps：当前校正步骤：
    enum{
        E_ANGLE_INIT_STEP1 = 1,//第一步
        E_ANGLE_INIT_STEP2 = 2,//第二步
        E_ANGLE_INIT_STEP3 = 3,//第三步
    };
status：当前校正步骤结果：
    enum{
        E_ORI_EUL_CALI_FAIL,//失败
        E_ORI_EUL_CALI_RUNNING,//执行中
        E_ORI_EUL_CALI_SUCCESS,//成功
    };
*/
static void customio_notify_ori_eul_cali_result(uint16_t steps,uint16_t status)
{
    CWM_TRACE(0,"[customio]customio_notify_ori_eul_cali_result:running steps=%d, state=%d [2==success / 0==fail] \n",
        steps,
        status);
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
	slave_tx_angle_state(steps,status);
#endif
}

/*算法输出 ag 数据
type：
    bit0:    1: ACC
    bit1:    2: GYRO
float *f:
    struct ag_t{
        float ax;//单位：m/s^2
        float ay;//单位：m/s^2
        float az;//单位：m/s^2
        float gx;//单位：rad/s
        float gy;//单位：rad/s
        float gz;//单位：rad/s
    };
uint8_t idx:
    当前 ag 数据包序号
uint8_t nums：
     ag 数据总包数
*/
static void customio_read_ag(uint8_t type, float *f, uint8_t idx, uint8_t nums)
{
    // CWM_TRACE(0,"[customio]read acc-gyro*1000: %d,%d,%d   ,%d,%d,%d\n",
    //         (int32_t)(f[0]*1000),
    //         (int32_t)(f[1]*1000),
    //         (int32_t)(f[2]*1000),
    //         (int32_t)(f[3]*1000),
    //         (int32_t)(f[4]*1000),
    //         (int32_t)(f[5]*1000));
}
static s16 cwm_xyz[3];
u8 customio_extr_getdata(s16 *data)
{
    if(!cwmDataRdy)
        return 0;
    data[0] = cwm_xyz[0];
    data[1] = cwm_xyz[1];
    data[2] = cwm_xyz[2];
    return 1;
}
/*算法输出 ag 数据 1s 平均值
float *f:
    struct ag_t{
        float ax;//单位：m/s^2
        float ay;//单位：m/s^2
        float az;//单位：m/s^2
        float gx;//单位：rad/s
        float gy;//单位：rad/s
        float gz;//单位：rad/s
    };
*/
static void customio_read_ag_avg_value(float *f)
{
    cwm_xyz[0] = (s16)(f[0] * 1000);
    cwm_xyz[1] = (s16)(f[1] * 1000);
    cwm_xyz[2] = (s16)(f[2] * 1000);
    cwmDataRdy = 1;
    CWM_TRACE(0,"[customio]ag avg:ax=%f,ay=%f,az=%f,gx=%f,gy=%f,gz=%f\n",
            (double)f[0],(double)f[1],(double)f[2],
            (double)f[3],(double)f[4],(double)f[5]);
}

/*算法输出欧拉角和四元数数据
float *f:
    struct eul_qua_t{
        float yaw;  //(degrees)
        float pitch;//(degrees)
        float roll; //(degrees)
        float x;    //quaternion_x
        float y;    //quaternion_y
        float z;    //quaternion_z
        float w;    //quaternion_w
    };
*/
static void customio_read_eul_qua(float *f)
{
    // CWM_TRACE(0,"[customio]read eul-qua: yaw=%f pitch=%f roll=%f x=%f y=%f z=%f w=%f\n",
    //         f[0],f[1],f[2],
    //         f[3],f[4],f[5],f[6]);
}

/*算法输出欧拉角和四元数的相对数据
float *f:
    struct eul_qua_t{
        float yaw;  //(degrees)
        float pitch;//(degrees)
        float roll; //(degrees)
        float x;    //quaternion_x
        float y;    //quaternion_y
        float z;    //quaternion_z
        float w;    //quaternion_w
    };
*/
static void customio_read_rel_qua(float *f)
{
    // CWM_TRACE(0,"[customio]read rel-qua: yaw=%f pitch=%f roll=%f x=%f y=%f z=%f w=%f\n",
    //         f[0],f[1],f[2],
    //         f[3],f[4],f[5],f[6]);
}

/*算法输出 ar 侦测数据
event：(0: 未知, 1: 靜止, 2: 走路, 3: 跑步)
*/
static void customio_notify_ar_event(int32_t event)
{
    CWM_TRACE(0,"[customio]ar event: %d\n",event);  
}

/*算法输出 falling 侦测数据
type: 戴着耳机跌倒（组合输出=> 1: 一般模式, 2: 严格模式, 4:灵敏模式）
event：耳机掉落(1: 偵測到事件)
*/
static void customio_notify_falling_event(int32_t type,int32_t event)
{
    CWM_TRACE(0,"[customio]falling: type=%d event=%d\n",type,event);
}

/*算法输出 neck_health 侦测数据
event：(-1: none, 0: 0~15, 1: 15~30, 2: 30~45, 3: 45~60, 4: 60~)
*/
static void customio_notify_neck_health(int32_t event)
{
    CWM_TRACE(0,"[customio]neck_health: %d\n", event);
}
#endif
/*算法输出 earside 算法数据
ear_side：（-2: Fail, -1: Unknown, 0: not decided, 1: Left, 2: Right）
*/
static void customio_notify_earside(int32_t earside)
{
    TRACE(0, "[customio]customio_notify_earside: %d\n", earside);

#ifdef PRODUCT_PM136
    ux_cywee_algo_detect_stop();
    ux_set_running_cywee(false);
#endif
    gsensor_side_local_set(earside);
    user_timer_ctrl_start(500, (uint32_t)ux_audio_channel_select, 0, 0, 0);
}

/*算法输出 headset_tap 算法数据
result： (0: not_detected, 1: 敲击1次, 2: 敲击2次, 3: 敲击3次, 4: 敲击4次, 5: 敲击5次, 6: 敲击6次, 7: 敲击7次)
*/
#ifdef PRODUCT_BO1165
static void customio_notify_tap_result(int32_t result)
{
    if(result == 2)
        send_key_event(HAL_KEY_CODE_FN1, HAL_KEY_EVENT_DOUBLECLICK);
    else
        send_key_event(HAL_KEY_CODE_FN1, HAL_KEY_EVENT_TRIPLECLICK);

    CWM_TRACE(0,"[customio]tap_result: %d\n", result);
}
#endif

heset_data_api_t customio_data_api = {
    .notify_security_state = customio_notify_security_state,
    .notify_earside = customio_notify_earside,
#ifdef PRODUCT_BO1165
    .notify_spv_cali_result = customio_notify_spv_cali_result,
    .notify_ori_eul_cali_result = customio_notify_ori_eul_cali_result,
    .read_ag = customio_read_ag,
    .read_ag_avg_value = customio_read_ag_avg_value,
    .read_eul_qua = customio_read_eul_qua,
    .read_rel_qua = customio_read_rel_qua,
    .notify_ar_event = customio_notify_ar_event,
    .notify_falling_event = customio_notify_falling_event,
    .notify_neck_health = customio_notify_neck_health,
    .notify_tap_result = customio_notify_tap_result,
#endif
};

//true--赛威算法已经运行了
//false---赛威算法还没有运行
void cywee_algo_set_run_flag(bool running)
{
    cywee_run_flag = running;
}

bool cywee_algo_get_run_flag(void)
{
    return cywee_run_flag;
}