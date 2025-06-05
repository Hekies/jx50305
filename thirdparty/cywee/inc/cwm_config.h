#ifndef __CWM_CONFIG_H__
#define __CWM_CONFIG_H__

#ifdef __cplusplus
extern "C"{
#endif

#include "stdint.h"
#include "cwm_port.h"





enum{
    E_STATE_STANDBY,
    E_STATE_STANDBY_SPV,
    E_STATE_ALGO,
    E_STATE_SPV_WHOLE,
    E_STATE_SPV_PCBA,
    E_STATE_SPV_SIX_FACE,
    E_STATE_ORIG_EUL_CALI,
    
    E_ALGO_FUNC_LOG_CTL,
    E_ALGO_FUNC_AG_AVG_VALUE,
    E_ALGO_FUNC_SAVE_BEFORE_POWEROFF,
};
enum{
    E_ALGO_EVENT_OPEN,
    E_ALGO_EVENT_CLOSE,
};


struct sync_mas_val{
	uint32_t mode;
	int32_t ori_buff[11];
	uint64_t time;
};

struct sync_sla_val{
	uint32_t mode;
	int32_t update_buff[11];
};

struct rel_phone_info{
    int num0;
    int num1;
    int num2;
    int num3;
    int num4;
    int num5;
};

typedef struct{
    void (*taskENTER_CRITICAL)(void);
    void (*taskEXIT_CRITICAL)(void);
    void (*listen_pre)(void);
    void (*listen_after)(void);
    void (*set_security_addr)(uint32_t* addr,uint32_t* len);
    uint8_t (*side_is_left)(void);
    uint8_t (*role_is_master)(void);
    void (*read_flash_cali)(uint8_t* data,uint32_t len);
    void (*save_flash_cali)(uint8_t* data,uint32_t len);
    void (*read_flash_eul)(uint8_t* data,uint32_t len);
    void (*save_flash_eul)(uint8_t* data,uint32_t len);
    int32_t (*ble_get_diff_time)(void);
    void (*ble_send_mas_val)(uint8_t * data, uint16_t len);
    void (*ble_send_sla_val)(uint8_t * data, uint16_t len);
    void (*bmi325_tap_config)(void);
    int32_t (*bmi325_tap_detected)(void);
    void (*mas_send_earside_sync_val)(uint8_t * data, uint16_t len);
    void (*sla_send_earside_sync_val)(uint8_t * data, uint16_t len);
#ifdef PRODUCT_BO1165
    uint8_t (*side_is_left_ows)(void);
#endif
}heset_func_api_t;

typedef struct {
    void (*notify_security_state)(int state);
    void (*notify_spv_cali_result)(uint16_t whl, uint16_t pcba, uint16_t sixf);
    void (*notify_ori_eul_cali_result)(uint16_t steps, uint16_t status);
    void (*read_ag)(uint8_t type, float *f, uint8_t idx, uint8_t nums);
    void (*read_ag_avg_value)(float *f);
    void (*read_eul_qua)(float *f);
    void (*read_rel_qua)(float *f);
    void (*notify_ar_event)(int32_t event);
    void (*notify_falling_event)(int32_t type, int32_t event);
    void (*notify_neck_health)(int32_t event);
    void (*notify_earside)(int32_t earside);
    void (*notify_tap_result)(int32_t result);
}heset_data_api_t;

void algo_init(void);
uint16_t algo_get_odr(void);
void algo_data_handle(void);
void algo_spv_cali_disable_mode(void);
void algo_state_handle(uint16_t id, uint16_t event, void* param);
void algo_set_phone_info(struct rel_phone_info* phone_info);
void algo_send_wear_state(uint32_t state);
void algo_set_side_axis(int32_t side);

void algo_master_get_sync_mas_val(uint32_t mode);
void algo_slave_set_sync_mas_val(struct sync_mas_val* mas_val);
void algo_master_set_sync_sla_val(struct sync_sla_val* sla_val);

void algo_set_earside_sync_val(unsigned char *buff);

#ifdef __cplusplus
}
#endif

#endif




