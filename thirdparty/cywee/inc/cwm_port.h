#ifndef __CWM_PORT_H__
#define __CWM_PORT_H__

#ifdef __cplusplus
extern "C"{
#endif

#include "stdint.h"
#include "cwm_lib.h"
#include "cwm_lib_dml.h"
enum{
    E_ALGO_MSG_LOG_DEBUG_CTL,
    E_ALGO_MSG_ALGO_OPEN,
    E_ALGO_MSG_ALGO_CLOSE,
    E_ALGO_MSG_SPV_CALI_EN,
    E_ALGO_MSG_SPV_CALI_DIS,
    E_ALGO_MSG_ORI_EUL_CALI_EN,
    E_ALGO_MSG_ORI_EUL_CALI_DIS,
    E_ALGO_MSG_AVG_AG_VALUE_EN,
    E_ALGO_MSG_SAVE_BEFORE_POWEROFF,
    E_ALGO_MSG_SET_PHONE_INFO,
    E_ALGO_MSG_SEND_WEAR_STATE,

	
	E_ALGO_MSG_MASTER_GET,
	E_ALGO_MSG_SLAVE,
	E_ALGO_MSG_MASTER_SET,

    E_ALGO_MSG_SET_EARSIDE_SYNC_VAL,


    //DML INTERFACE
    E_DML_ENABLE = 0xF0,
    E_DML_DISABLE,
    E_DML_SETING_CONTROL,

};
enum{
    E_CALI_FAIL,//失败
    E_CALI_RUNNING,//执行中
    E_CALI_SUCCESS,//成功
};
enum{
    E_CALI_SPV_WHOLE = 1,
    E_CALI_SPV_PCBA = 2,
    E_CALI_SIX_FACE = 5,
};
enum{
    E_ORI_EUL_CALI_FAIL,//失败
    E_ORI_EUL_CALI_RUNNING,//执行中
    E_ORI_EUL_CALI_SUCCESS,//成功
};
enum{
    E_ANGLE_INIT_STEP1 = 1,//第一步
    E_ANGLE_INIT_STEP2 = 2,//第二步
    E_ANGLE_INIT_STEP3 = 3,//第三步
};
typedef enum{
    E_ALGO_IDX_HS_ORIT = 0,   //耳机方向
    E_ALGO_IDX_AR,            //耳机活动识别
    E_ALGO_IDX_FALL,          //耳机跌倒
    E_ALGO_IDX_NECK_HLTH,     //颈椎侦测
    E_ALGO_IDX_REL,           //耳机相对方向
    E_ALGO_IDX_EARSIDE,       //左右耳识别（单耳独立运行）
    E_ALGO_IDX_TAP,           //耳机敲击
    E_ALGO_IDX_EARSIDE_SYNC,  //左右耳识别（双耳同步运行）
    E_ALGO_IDX_HS_GESTURE,    //耳机特定动作识别
    E_ALGO_IDX_MAX,
    //最大 32 个算法
}E_ALGO_IDX;

struct acc_t{
    float ax;//单位：m/s^2
    float ay;//单位：m/s^2
    float az;//单位：m/s^2
};
struct gyro_t{
    float gx;//单位：rad/s
    float gy;//单位：rad/s
    float gz;//单位：rad/s
};
struct ag_t{
    float ax;//单位：m/s^2
    float ay;//单位：m/s^2
    float az;//单位：m/s^2
    float gx;//单位：rad/s
    float gy;//单位：rad/s
    float gz;//单位：rad/s
};
struct eul_qua_t{
    float yaw;  //(degrees)
    float pitch;//(degrees)
    float roll; //(degrees)
    float x;    //quaternion_x
    float y;    //quaternion_y
    float z;    //quaternion_z
    float w;    //quaternion_w
};

void cwm_algo_init(void);
void cwm_algo_runing(void);


void cwm_log_debug_ctl(uint32_t ctr);
void cwm_algo_open(uint32_t id);
void cwm_algo_close(uint32_t id);
void cwm_spv_cali_en(uint32_t mode);
void cwm_spv_cali_dis(void);
void cwm_ori_eul_cali_en(uint32_t steps);
void cwm_ori_eul_cali_dis(void);
void cwm_avg_ag_value_en(void);
void cwm_save_before_poweroff(void);
void cwm_set_phone_info(const uint8_t *data, uint16_t len);
void cwm_send_wear_state(uint32_t state);
void cwm_set_earside_sync_val(const uint8_t *data, uint16_t len);

void cwm_master_get(uint32_t sync_mode);
void cwm_slave(const uint8_t *data, uint16_t len);
void cwm_master_set(const uint8_t *data, uint16_t len);

////DML INTERFACE
void cwm_dml_enable(uint32_t id);
void cwm_dml_disable(uint32_t id);
void cwm_dml_seting_control(uint32_t id, SettingControl_t* scl);

uint8_t customio_extr_getdata(int16_t *data);

#ifdef __cplusplus
}
#endif

#endif




