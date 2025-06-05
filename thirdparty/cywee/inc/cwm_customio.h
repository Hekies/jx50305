#ifndef __CWM_CUSTOMIO_H__
#define __CWM_CUSTOMIO_H__

#ifdef __cplusplus
extern "C"{
#endif


#include "cwm_lib.h"
#include "cwm_config.h"
#include "hal_trace.h"
//unused_param 是一个未使用的参数，通过调用 _UN_USED(unused_param)，可以避免编译器发出警告
#define _UN_USED(p) ((void)(p))
#ifdef PRODUCT_BO1165
#define CWM_DML_USED 1
#endif
int cwm_app_debug(const char * format,...);
void customio_init(void);

extern os_api customio_os_api;
extern heset_func_api_t customio_func_api;
extern heset_data_api_t customio_data_api;

#ifdef PRODUCT_PM136
extern const uint16_t defautl_odr;
#endif

extern const int dml_vendor_config[16];
extern const int dml_hw_config[16];
extern const int dml_ag_config[16];
extern const int dml_ag_pref_config_default[16];
extern const int dml_ag_pref_config_standby[16];
extern const int dml_mag_config[16];
extern const int dml_hs_orien_config[16] ;
extern const int dml_hs_intf_config[16];
extern const int dml_hs_intf_config_right[16];
extern const int dml_hs_intf_config_left[16];
extern const int dml_ear_fall_config[16];
extern const int dml_log_config[16];
extern const int dml_log_debug_config[16];
extern const int dml_hs_run_init_angle_config[16];
extern const int dml_spv_config[16];
extern const int dml_hs_tap_config[16];
extern const int dml_hs_earside_config[16];
extern const uint8_t standby_sensor_off;
extern const uint8_t data_collection_on;
extern const float algo_quiet_lev;
extern const uint32_t algo_quiet_timeout_min;
extern const int dml_left_side_axis;
extern const int dml_right_side_axis;

#ifdef PRODUCT_BO1165
extern const uint16_t sensor_defautl_odr;
extern const uint16_t algo_resample_odr;
extern const int dml_hs_gesture_config[16];
extern const uint8_t bmi325_tap_on;
#endif

typedef enum{
    CWM_SINGLE_MODE = 1,
    CWM_PAIRS_MODE  = 2,
}cwm_headset_mode_t;
extern const cwm_headset_mode_t headset_mode;

extern u8 cwmDataRdy;

bool cywee_algo_get_run_flag(void);

#ifdef __cplusplus
}
#endif

#endif




