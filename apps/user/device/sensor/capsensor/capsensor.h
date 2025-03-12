#ifndef __CAPSENSOR_H__
#define __CAPSENSOR_H__

//#include "../../../../../services/capsensor/capsensor_factory_cal.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef struct {
    uint8_t box_state;
    int offset0;
	int offset1;
    uint32_t baseline_value_p[8];
    uint32_t baseline_value_n[4];
} CAPSENSOR_PARAMS_T;

typedef union {
    uint8_t all;
    struct {
        uint8_t touch : 1;
        uint8_t wear : 1;
        uint8_t resevre :6;
    };
} CAPSENSOR_STATUS_T;


typedef uint32_t (*_CAP_INIT_P)(void);
typedef uint32_t (*_CAP_PARAM_P)(CAPSENSOR_PARAMS_T *);
typedef uint32_t (*_CAP_STATE_P)(CAPSENSOR_STATUS_T *);

typedef struct {
    _CAP_INIT_P init;
    _CAP_PARAM_P get_params;
    _CAP_PARAM_P set_params;
    _CAP_STATE_P get_state;
} CAPSENSOR_OPERATE_T;

#ifdef CAPSENSOR_FAC_CALCULATE
typedef enum {
    CAL_ID_PRODUCT_TOUCH_CLEARANCE = 0,
    CAL_ID_PRODUCT_WEAR_CLEARANCE,
    CAL_ID_PRODUCT_TOUCH_DIFF,
    CAL_ID_PRODUCT_WEAR_DIFF,
    CAL_ID_PRODUCT_END,
}CAL_ID_PRODUCT_TYPE;

typedef enum {
    CAL_ID_PRODUCT_TTEST_MODE_ONGOING = 0,
    CAL_ID_PRODUCT_TEST_MODE_FINISH,
    CAL_ID_PRODUCT_TEST_MODE_END,
}CAL_ID_PRODUCT_TEST_MODE;

typedef struct {
    int wear_clearance_data[4];  //0: wear_refer0  1:wear_detect0  2:wear_refer1  3:wear_detect1
} CAPSENSOR_WEAR_CLEARANCE_DATA_T;

typedef struct{
    int touch_diff0;
    int touch_noise0;
    int touch_snr0;
    uint8_t touch_snr_result;
    uint8_t touch_diff_result;
}CAPSENSOR_TOUCH_CAL_DATA_T;

typedef struct{
    int     wear_offset0;
    int     wear_offset1;
    int     wear_noise0;
    int     wear_noise1;
    int     wear_diff0;
    int     wear_diff1;
    int     wear_snr0;
    int     wear_snr1;
    uint8_t wear_snr_result;
    uint8_t wear_diff_result;
}CAPSENSOR_WEAR_CAL_DATA_T;

typedef struct {
    int slide_channel_data;
	CAPSENSOR_TOUCH_CAL_DATA_T touch_diff_data;
} CAPSENSOR_TOUCH_DIFF_DATA_T;

typedef struct {
    int cap_wear_fac_data[4];  //0: wear_refer0  1:wear_detect0  2:wear_refer1  3:wear_detect1
    CAPSENSOR_WEAR_CAL_DATA_T wear_diff_data;
    uint32_t baseline_value_p[8];
    uint32_t baseline_value_n[4];
} CAPSENSOR_WEAR_DIFF_DATA_T;
#endif

uint32_t cap_msg_handle(uint8_t type, uint8_t *value, uint8_t len);

#ifdef CAPSENSOR_FAC_CALCULATE
void user_cal_id_product_set_val(CAL_ID_PRODUCT_TYPE id);
CAL_ID_PRODUCT_TYPE user_cal_id_product_get_val(void);
void user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE id);
CAL_ID_PRODUCT_TEST_MODE user_cal_id_product_mode_get_val(void);


void cap_touch_clearance_test(void);
void cap_wear_clearance_test(void);

void cap_touch_diff_test(void);
void cap_wear_diff_test(void);
void cap_touch_clearance_rsp(void);
void cap_wear_clearance_rsp(void);

void cap_touch_diff_rsp(void);
void cap_wear_diff_rsp(void);

int cap_get_touch_clearance_data(void);
void cap_get_wear_clearance_data(CAPSENSOR_WEAR_CLEARANCE_DATA_T *buff);
void cap_get_touch_diff_data(CAPSENSOR_TOUCH_DIFF_DATA_T *buff);
void cap_get_wear_diff_data(CAPSENSOR_WEAR_DIFF_DATA_T *buff);

void factory_cap_get_wear_clearance_data(uint8_t *data, uint8_t *len);
void factory_cap_get_wear_diff_data(uint8_t *data, uint8_t *len);
#endif

#ifdef __cplusplus
}
#endif

#endif


