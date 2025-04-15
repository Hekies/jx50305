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

/*****************************以下参数需要结合客户选用的方案进行配置***************************************************/
#define CWM_DEFAUL_ODR     52
const uint16_t defautl_odr = CWM_DEFAUL_ODR;
const int dml_vendor_config[16] = {1,2};                                                     /*CID(17)*/
const int dml_hw_config[16] = {1,2,0,0,0,0,6003202,1+8};                                     /*CID(402)*/
const int dml_ag_config[16] = {1,1,1,2,1,0,25,0,CWM_DEFAUL_ODR,16,1000,0,0};                 /*CID(403)*/
const int dml_mag_config[16] = {1,1,1,1,1,0,0,4,CWM_DEFAUL_ODR};                             /*CID(404)*/
const int dml_ag_pref_config_default[16] = {1,0,0,110,110,100};                              /*CID(410)*/
const int dml_ag_pref_config_standby[16] = {1,0,0,100};                                      /*CID(410)*/
const int dml_log_config[16] = {1,0,0,1+2+4+8,64+5,3,-1-1-2-4-8-16-32-8192,-1};              /*CID(0)*/
const int dml_log_debug_config[16] = {1,1+2+4+8+16};                                         /*CID(405)*/
const int dml_hs_orien_config[16] = {1,-1,0,15,0,2,1,0,0,0,0,0,0,2};                         /*CID(300)*/
const int dml_ear_fall_config[16] = {1,4,2};                                                 /*CID(304)*/
const int dml_hs_intf_config[16] = {1,0,0,0,0};                                              /*CID(307)*/
const int dml_hs_intf_config_right[16] = {1,0,0,0,0};                                        /*CID(307)*/ 
const int dml_hs_intf_config_left[16] = {1,0,180,180,0};                                     /*CID(307)*/  
const int dml_hs_run_init_angle_config[16] = {1,2,0,0,0};                                    /*CID(306)*/
const int dml_spv_config[16] = {1,5,5,CWM_DEFAUL_ODR,28400000,3000,120000,50000,7000000};    /*CID(113)*/
const int dml_hs_tap_config[16] = {1,2+4+16,3};                                              /*CID(312)*/
const int dml_hs_earside_config[16] = {1,0,0,0,0,30};                                        /*CID(317)*/
const uint8_t standby_sensor_off = 1;
const uint8_t data_collection_on = 0;
const float algo_quiet_lev = 0.15f;
const uint32_t algo_quiet_timeout_min = 60*10;
const int dml_left_side_axis = 0;
const int dml_right_side_axis = 0;
const cwm_headset_mode_t headset_mode = CWM_PAIRS_MODE;             /*单耳配置为 CWM_SINGLE_MODE，双耳配置为 CWM_PAIRS_MODE*/

static void utoa_simple(unsigned int val, char *buf);
static void itoa_simple(int val, char *buf);



/*****************************客户需要实现这个打印接口，方便相关模块可以进行标准格式打印********************************/
/* 新增轻量级格式化函数 */
static void light_vsnprintf(char *buf, const char *fmt, va_list *args)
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
    return skt8327_i2c_read((uint8_t)reg, readData, (uint8_t)regLength);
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
    return hal_sys_timer_get();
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
    int_lock_global();
}
/*退出临界区
客户需要依据自己的平台实现中断保护的退出
*/
void customio_taskEXIT_CRITICAL(void)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    // int_unlock_global(lock);
    // taskEXIT_CRITICAL();
#endif
}

/*写入算法密钥
这部分接口的实现和客户实际使用的算法库相关，请在 Cyweemotion FAE 的协助下进行实现
*/
void customio_listen_pre(void)
{
}
void customio_listen_after(void)
{   

}
void customio_set_security_addr(uint32_t* addr,uint32_t* len)
{

}

/*判断左右耳:  1 == 左耳 / 0 == 右耳
客户需要依据自己的平台实现左右耳的判断，并赋值给 side
使用开放式耳机方案的用户不用实现这个接口
*/
uint8_t customio_side_is_left(void)
{
    uint8_t side = 1;
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    side = 0;
#endif
    return side;
}

/*判断主从耳:  1 == 主耳 / 0 == 从耳
客户需要依据自己的平台实现主从耳的判断，并赋值给 role
*/
uint8_t customio_role_is_master(void)
{
    uint8_t role = 1;
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    role = 1;
#endif
    return role;
}

/*从 FLASH 中读取 SPV 校正数据
客户需要依据自己的平台实现 spv 校正数据从 FLASH 中正常读取
*/
void customio_read_flash_cali(uint8_t* data,uint32_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    uint8_t* addr = data;
    staflash_interface_read_async("spv_cali",addr,len);
    // TRACE(0, "[algo] read spv calib value from flash state %d\n",state);
#endif
}

/*往 FLASH 中写入 SPV 校正数据
客户需要依据自己的平台实现将 spv 校正数据正常写入 FLASH 中
*/
void customio_save_flash_cali(uint8_t* data,uint32_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    uint8_t* addr = data;
    flash_interface_write("spv_cali",addr,len);
    // TRACE(0, "[algo] save spv calib value to flash  state: %d\n",status);
#endif
}

/*从 FLASH 中读取 佩戴校正数据
客户需要依据自己的平台实现佩戴校正数据从 FLASH 中正常读取
*/
void customio_read_flash_eul(uint8_t* data,uint32_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    uint8_t* addr = data; 
    flash_interface_read_async("angle_init",addr,len);
    // TRACE(0, "[algo] read angle init value from flash state %d\n",state);
#endif
}

/*往 FALSH 中写入 佩戴校正数据
客户需要依据自己的平台实现将佩戴校正数据正常写入 FLASH 中
*/
void customio_save_flash_eul(uint8_t* data,uint32_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    uint8_t* addr = data;      
    flash_interface_write("angle_init",addr,len);
    // TRACE(0, "[algo] save angle init value to flash  state: %d\n",status);
#endif
}

/*主从耳蓝牙配对成功后,计算出同步数据（mas_val）在从主耳传输到从耳的时间（单位：ms）
客户需要依据自己的平台实现传输时间的计算，并赋值给 time
*/
int32_t customio_ble_get_diff_time(void)
{
	int32_t time = 0;

#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
    extern int32_t sync_time_diff(void);
	time = sync_time_diff();
#endif
	
	return time;
}

/*主耳通过蓝牙发送接口，向从耳发送 mas_val
struct sync_mas_val{
	uint32_t mode;
	int32_t ori_buff[11];
	uint64_t time;
};
客户需要依据自己的平台实现蓝牙发送接口
*/
void customio_ble_send_mas_val(uint8_t * data, uint16_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
	master_tx_data(data,len);
#endif
}

/*从耳通过蓝牙发送接口，向主耳发送 sla_val
struct sync_sla_val{
	uint32_t mode;
	int32_t update_buff[11];
};
客户需要依据自己的平台实现蓝牙发送接口
*/
void customio_ble_send_sla_val(uint8_t * data, uint16_t len)
{
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
	sla_tx_data(data,len);
#endif
}


heset_func_api_t customio_func_api = {
    .taskENTER_CRITICAL = customio_taskENTER_CRITICAL,
    .taskEXIT_CRITICAL = customio_taskEXIT_CRITICAL,
    .listen_pre = customio_listen_pre,
    .listen_after = customio_listen_after,
    .set_security_addr = customio_set_security_addr,
    // .side_is_left = customio_side_is_left,//0317
    .role_is_master = customio_role_is_master,
    .read_flash_cali = customio_read_flash_cali,
    .save_flash_cali = customio_save_flash_cali,
    .read_flash_eul = customio_read_flash_eul,
    .save_flash_eul = customio_save_flash_eul,
    // .ble_get_diff_time = customio_ble_get_diff_time,//0317
    // .ble_send_mas_val = customio_ble_send_mas_val,//0317
    // .ble_send_sla_val = customio_ble_send_sla_val,//0317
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
    // TRACE(0, "[algo] customio_notify_security_state: %d\n",state);
}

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
void customio_notify_spv_cali_result(uint16_t whl,uint16_t pcba,uint16_t sixf)
{
    // TRACE(0, "[customio]customio_notify_spv_cali_result:whl=%d, pcba=%d, sixf=%d [2==success / 0==fail]\n",
    //     whl,
    //     pcba,
    //     sixf); 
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
void customio_notify_ori_eul_cali_result(uint16_t steps,uint16_t status)
{
    // TRACE(0, "[customio]customio_notify_ori_eul_cali_result:running steps=%d, state=%d [2==success / 0==fail] \n",
    //     steps,
    //     status);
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
void customio_read_ag(uint8_t type, float *f, uint8_t idx, uint8_t nums)
{
    // TRACE(0, "[customio]read acc-gyro*1000: %d,%d,%d   ,%d,%d,%d\n",
    //         (int32_t)(f[0]*1000),
    //         (int32_t)(f[1]*1000),
    //         (int32_t)(f[2]*1000),
    //         (int32_t)(f[3]*1000),
    //         (int32_t)(f[4]*1000),
    //         (int32_t)(f[5]*1000));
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
void customio_read_ag_avg_value(float *f)
{
    // TRACE(0, 0,"[customio]ag avg:ax=%d,ay=%d,az=%d,gx=%d,gy=%d,gz=%d\n",
    //         (uint32_t)(f[0]*100),(uint32_t)(f[1]*100),(uint32_t)(f[2]*100,)
    //         (uint32_t)(f[3]*100),(uint32_t)(f[4]*100),(uint32_t)(f[5]*100));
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
void customio_read_eul_qua(float *f)
{
    // TRACE(0, "[customio]read eul-qua: yaw=%f pitch=%f roll=%f x=%f y=%f z=%f w=%f\n",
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
void customio_read_rel_qua(float *f)
{
    // TRACE(0, "[customio]read rel-qua: yaw=%f pitch=%f roll=%f x=%f y=%f z=%f w=%f\n",
    //         f[0],f[1],f[2],
    //         f[3],f[4],f[5],f[6]);
}

/*算法输出 ar 侦测数据
event：(0: 未知, 1: 靜止, 2: 走路, 3: 跑步)
*/
void customio_notify_ar_event(int32_t event)
{
    // TRACE(0, "[customio]ar event: %d\n",event);  
}

/*算法输出 falling 侦测数据
type: 戴着耳机跌倒（组合输出=> 1: 一般模式, 2: 严格模式, 4:灵敏模式）
event：耳机掉落(1: 偵測到事件)
*/
void customio_notify_falling_event(int32_t type,int32_t event)
{
    // TRACE(0, "[customio]falling: type=%d event=%d\n",type,event);
}

/*算法输出 neck_health 侦测数据
event：(-1: none, 0: 0~15, 1: 15~30, 2: 30~45, 3: 45~60, 4: 60~)
*/
void customio_notify_neck_health(int32_t event)
{
    // TRACE(0, "[customio]neck_health: %d\n", event);
}

/*算法输出 earside 算法数据
side：（-2: Fail, -1: Unknown, 0: not decided, 1: Left, 2: Right）
*/
void customio_notify_earside(int32_t side)
{
    // TRACE(0, "[customio]earside: %d\n", side);
}

/*算法输出 headset_tap 算法数据
result： (0: not_detected, 1: 敲击1次, 2: 敲击2次, 3: 敲击3次, 4: 敲击4次, 5: 敲击5次, 6: 敲击6次, 7: 敲击7次)
*/
void customio_notify_tap_result(int32_t result)
{
    // TRACE(0, "[customio]tap_result: %d\n", result);
}

heset_data_api_t customio_data_api = {
    .notify_security_state = customio_notify_security_state,
    .notify_spv_cali_result = customio_notify_spv_cali_result,
    .notify_ori_eul_cali_result = customio_notify_ori_eul_cali_result,
    // .read_ag = customio_read_ag,//0317
    // .read_ag_avg_value = customio_read_ag_avg_value,//0317
    // .read_eul_qua = customio_read_eul_qua,//0317
    // .read_rel_qua = customio_read_rel_qua,//0317
    // .notify_ar_event = customio_notify_ar_event,//0317
    // .notify_falling_event = customio_notify_falling_event,//0317
    // .notify_neck_health = customio_notify_neck_health,
    .notify_earside = customio_notify_earside,
    // .notify_tap_result = customio_notify_tap_result,
};


