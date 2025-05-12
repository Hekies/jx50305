#include <string.h>
#include "driver_capsensor.h"

#include "gpio_config.h"
#include "system.h"
#include "user_debug.h"
#include "device_adapter.h"
#include "ux_main.h"
#include "app_user.h"
#include "capsensor_factory_cal.h"
#include "capsensor_algorithm.h"
#include "capsensor_driver_best1306p.h"
#include "cmsis_os.h"

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
#define CAPSENSOR_DEBUG_OPEN
#endif

#ifdef CAPSENSOR_DEBUG_OPEN
#define CAP_TRACE(n, s, ...)      USER_TRACE(n, "[CAP]" s, ##__VA_ARGS__)
#else
#define CAP_TRACE(...)
#endif

#ifdef CAPSENSOR_FAC_CALCULATE
CAL_ID_PRODUCT_TYPE cal_id_product_test = CAL_ID_PRODUCT_END;
CAL_ID_PRODUCT_TEST_MODE cal_id_product_mode = CAL_ID_PRODUCT_TEST_MODE_END;
#endif

#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif

uint32_t cap_init(void)
{
    if (capsensor_opt.init == NULL) {
        return 0;
    }
    return capsensor_opt.init();
}

static uint32_t cap_get_status(CAPSENSOR_STATUS_T *status)
{
    if (capsensor_opt.get_state == NULL) {
        return 0;
    }
    return capsensor_opt.get_state(status);
}

static uint32_t cap_set_param(CAPSENSOR_PARAMS_T *param)
{
    if (capsensor_opt.set_params == NULL) {
        return 0;
    }
    return capsensor_opt.set_params(param);
}

static uint32_t cap_get_param(CAPSENSOR_PARAMS_T *param)
{
    if (capsensor_opt.get_params == NULL) {
        return 0;
    }
    return capsensor_opt.get_params(param);
}

void cap_status_process(void)
{
    CAPSENSOR_STATUS_T status;
    cap_get_status(&status);
    if (status.wear) {
        system_event_send(UX_SENSOR_WEAR_ON_EVENT);
    } else {
        system_event_send(UX_SENSOR_WEAR_OFF_EVENT);
    }
}

#ifdef CAPSENSOR_FAC_CALCULATE
void user_cal_id_product_set_val(CAL_ID_PRODUCT_TYPE id)
{
    cal_id_product_test = id;
}

CAL_ID_PRODUCT_TYPE user_cal_id_product_get_val(void)
{
    return cal_id_product_test;
}

void user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE id)
{
    cal_id_product_mode = id;
}

//获取测试模式
CAL_ID_PRODUCT_TEST_MODE user_cal_id_product_mode_get_val(void)
{
    return cal_id_product_mode;
}
#endif
void cap_close_box_calib_offset(void)
{
    CAP_TRACE(0, "cap_close_box_calib_offset");
    device_msg_send(CAP_CALIB_OFFSET, NULL, 0);
}

#ifdef CAPSENSOR_FAC_CALCULATE
//触摸净空测试
void cap_touch_clearance_test(void)
{
    CAP_TRACE(0, "cap_touch_clearance_test");
    device_msg_send(CAP_TOUCH_CLEARANCE, NULL, 0);
}

//入耳净空测试
void cap_wear_clearance_test(void)
{
    CAP_TRACE(0, "cap_wear_clearance_test");
    device_msg_send(CAP_WEAR_CLEARANCE, NULL, 0);
}

void cap_touch_clearance_rsp(void)
{
    CAP_TRACE(0, "cap_touch_clearance_rsp");
    device_msg_send(CAP_TOUCH_CLEARANCE_RSP, NULL, 0);
}

void cap_wear_clearance_rsp(void)
{
    CAP_TRACE(0, "cap_wear_clearance_rsp");
    device_msg_send(CAP_WEAR_CLEARANCE_RSP, NULL, 0);
}

void cap_touch_diff_test(void)
{
    CAP_TRACE(0, "cap_touch_diff_test");
    device_msg_send(CAP_TOUCH_PRODUCT, NULL, 0);
}

void cap_wear_diff_test(void)
{
    CAP_TRACE(0, "cap_wear_diff_test");
    device_msg_send(CAP_WEAR_PRODUCT, NULL, 0);
}

void cap_touch_diff_rsp(void)
{
    CAP_TRACE(0, "cap_touch_diff_rsp");
    device_msg_send(CAP_TOUCH_PRODUCT_RSP, NULL, 0);
}

void cap_wear_diff_rsp(void)
{
    CAP_TRACE(0, "cap_wear_diff_rsp");
    device_msg_send(CAP_WEAR_PRODUCT_RSP, NULL, 0);
}

#ifdef CAPSENSOR_TOUCH
int cap_get_touch_clearance_data(void)
{
    int cal_touch_data = 0;
    capsensor_get_touch_clearance_cal_data(&cal_touch_data);
    CAP_TRACE(0, "cap_get_touch_clearance_data %d", cal_touch_data);
    return cal_touch_data;
}
#endif

void cap_get_wear_clearance_data(CAPSENSOR_WEAR_CLEARANCE_DATA_T *buff)
{
    CAPSENSOR_WEAR_CLEARANCE_DATA_T cal_wear_data_buf = {0};
    capsensor_get_wear_clearance_cal_data(cal_wear_data_buf.wear_clearance_data);
    CAP_TRACE(0, "cap_get_wear_clearance_data: %d  %d  %d  %d", cal_wear_data_buf.wear_clearance_data[0], cal_wear_data_buf.wear_clearance_data[1], \
                            cal_wear_data_buf.wear_clearance_data[2], cal_wear_data_buf.wear_clearance_data[3]);
    memcpy(buff, &cal_wear_data_buf, sizeof(CAPSENSOR_WEAR_CLEARANCE_DATA_T));                        
    return;
}

#ifdef CAPSENSOR_TOUCH
void cap_get_touch_diff_data(CAPSENSOR_TOUCH_DIFF_DATA_T *buff)
{
    CAPSENSOR_TOUCH_DIFF_DATA_T cal_touch_diff_data = {0};
    capsensor_get_touch_cal_data((capsensor_touch_cal_data*)&cal_touch_diff_data.touch_diff_data);
    capsensor_get_touch_diff_cal_data(&cal_touch_diff_data.slide_channel_data);
    CAP_TRACE(0, "cap_get_touch_diff_data %d", cal_touch_diff_data.slide_channel_data);
    CAP_TRACE(0, "cap_get_touch_diff_data: %d  %d  %d", cal_touch_diff_data.touch_diff_data.touch_diff0 , \
    cal_touch_diff_data.touch_diff_data.touch_noise0, cal_touch_diff_data.touch_diff_data.touch_snr0);
    memcpy(buff, &cal_touch_diff_data, sizeof(CAPSENSOR_TOUCH_DIFF_DATA_T));   
    return;
}
#endif

void cap_get_wear_diff_data(CAPSENSOR_WEAR_DIFF_DATA_T *buff)
{
    CAPSENSOR_WEAR_DIFF_DATA_T cap_wear_cal_data = {0};
    capsensor_get_wear_cal_data((capsensor_wear_cal_data*)&cap_wear_cal_data.wear_diff_data);
    capsensor_get_wear_diff_cal_data(cap_wear_cal_data.cap_wear_fac_data);
    capsensor_driver_baseline_reg_read(cap_wear_cal_data.baseline_value_p, cap_wear_cal_data.baseline_value_n);
    CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: %d  %d  %d  %d", cap_wear_cal_data.cap_wear_fac_data[0], cap_wear_cal_data.cap_wear_fac_data[1], \
    cap_wear_cal_data.cap_wear_fac_data[2], cap_wear_cal_data.cap_wear_fac_data[3]);
    CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: %d  %d  %d  %d %d %d %d %d", cap_wear_cal_data.wear_diff_data.wear_diff0, cap_wear_cal_data.wear_diff_data.wear_diff1, \
    cap_wear_cal_data.wear_diff_data.wear_offset0, cap_wear_cal_data.wear_diff_data.wear_offset1, cap_wear_cal_data.wear_diff_data.wear_noise0, \
    cap_wear_cal_data.wear_diff_data.wear_noise1, cap_wear_cal_data.wear_diff_data.wear_snr0, cap_wear_cal_data.wear_diff_data.wear_snr1);
    memcpy(buff, &cap_wear_cal_data, sizeof(CAPSENSOR_WEAR_DIFF_DATA_T));       
    return;
}

void factory_cap_get_wear_clearance_data(uint8_t *data, uint8_t *len)
{
    CAPSENSOR_WEAR_CLEARANCE_DATA_T wear_data_buf = {0};
    char str[35]={0};
    cap_wear_clearance_test();
	user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
    TRACE(0, "%s timer_start",__func__);
    while(user_cal_id_product_mode_get_val() != CAL_ID_PRODUCT_TEST_MODE_FINISH)
    {
        osDelay(1000);
        TRACE(0, "%s is CAL_ID_PRODUCT_TESTING",__func__);
    }
    TRACE(0, "%s timer_over",__func__);
    cap_get_wear_clearance_data(&wear_data_buf);
    sprintf(str, "DETECT0:%d_REFERENCE0:%d", 
    wear_data_buf.wear_clearance_data[1], wear_data_buf.wear_clearance_data[0]);
    memcpy(data+2, str, strlen(str)); 
    *len = strlen(str)+2;
    return;
}

void factory_cap_get_wear_diff_data(uint8_t *data, uint8_t *len)
{
    CAPSENSOR_WEAR_DIFF_DATA_T diff_buff = {0};
    char str[150]={0};
    cap_wear_diff_test();
	user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
    TRACE(0, "%s timer_start",__func__);
    while(user_cal_id_product_mode_get_val() != CAL_ID_PRODUCT_TEST_MODE_FINISH)
    {
        osDelay(1000);
        TRACE(0, "%s is CAL_ID_PRODUCT_TESTING",__func__);
    }
    TRACE(0, "%s timer_over",__func__);
    cap_get_wear_diff_data(&diff_buff);
    sprintf(str, "OFFSET0:%d_NOISE0:%d_DIFF0:%d_SNR0:%d_DETECT0:%d_REFERENCE0:%d_BASELINE_P:%d,%d,%d,%d,%d,%d,%d,%d_BASELINE_N:%d,%d,%d,%d", 
            diff_buff.wear_diff_data.wear_offset0,diff_buff.wear_diff_data.wear_noise0, diff_buff.wear_diff_data.wear_diff0,
            diff_buff.wear_diff_data.wear_snr0,diff_buff.cap_wear_fac_data[1], diff_buff.cap_wear_fac_data[0],
            diff_buff.baseline_value_p[0],diff_buff.baseline_value_p[1], diff_buff.baseline_value_p[2], diff_buff.baseline_value_p[3],
            diff_buff.baseline_value_p[4],diff_buff.baseline_value_p[5], diff_buff.baseline_value_p[6], diff_buff.baseline_value_p[7],
            diff_buff.baseline_value_n[0],diff_buff.baseline_value_n[1], diff_buff.baseline_value_n[2], diff_buff.baseline_value_n[3]); 
    memcpy(data+2, str, strlen(str));    
    *len =  strlen(str)+2;
    return;
}
#endif



void cap_box_state_refresh(uint8_t state)
{
#define UPDATE_OFFSET_DELAY_TIME 10000

    CAPSENSOR_PARAMS_T param;
    param.offset0 = 0;
	param.offset1 = 0;
    
    if (state) {
        param.box_state = 1;
        user_timer_ctrl_start(UPDATE_OFFSET_DELAY_TIME, (uint32_t)cap_close_box_calib_offset, 0, 0, 0);
    } else {
        param.box_state = 0;
        user_timer_ctrl_stop((uint32_t)cap_close_box_calib_offset);
    }
    CAP_TRACE(0, "cap_box_state_refresh %x", state);
    cap_set_param(&param);
}

void cap_calib_offset(void)
{
    CAPSENSOR_PARAMS_T param;
    int m_offset0_learn_flag = 0;
    int m_offset1_learn_flag = 0;
    cap_get_param(&param);
    capsensor_get_offset_learn_flag(&m_offset0_learn_flag, &m_offset1_learn_flag);
    CAP_TRACE(0, "cap_calib_offset offset0:%d offset1:%d", param.offset0, param.offset1);
    CAP_TRACE(0, "cap_calib_offset m_offset0_learn_flag:%d m_offset1_learn_flag:%d", m_offset0_learn_flag, m_offset1_learn_flag);
    if (m_offset0_learn_flag == true)
    {
        app_user_capsensor_offset0_save(param.offset0);	
    }
    if (m_offset1_learn_flag == true)
    {
        app_user_capsensor_offset1_save(param.offset1);	
    }
    #ifdef MASS_DATA_DOT_ENABLED
    if (m_offset0_learn_flag == false || m_offset1_learn_flag == false)
    {
        
        mass_data_dot_add_event_info(ERROR_ID_GESTRUE_RECOGNITION,ERROR_INFO1_TRANSDUCER_ABNORMAL,ERROR_INFO2_RECOVERY_calibration_ERROR,ERROR_INFO3_OPEN_calibration_CAP_FAILURE);
    }
    #endif
}

void cap_set_offset(int offset0, int offset1)
{
    CAPSENSOR_PARAMS_T param;
    param.box_state = 0;
    param.offset0 = offset0;
	param.offset1 = offset1;
    CAP_TRACE(0, "cap_set_offset offset0:%d offset1:%d", offset0, offset1);
    cap_set_param(&param);
}

void cap_delay_wear_factory_calculate_flag_set(void)
{
    CAP_TRACE(0, "cap_delay_wear_factory_calculate_flag_set");
    user_cal_id_product_set_val(CAL_ID_PRODUCT_WEAR_CLEARANCE);
    user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
    capsensor_factory_calculate_flag_set(true, false);
}
uint32_t cap_msg_handle(uint8_t type, uint8_t *value, uint8_t len)
{
    //CAP_TRACE(0, "cap_msg_handle: %d", type);
    switch(type) {
        case CAP_INIT:
            cap_init();
            break;
        case CAP_GET_STATUS:
            cap_status_process();
            break;
        case CAP_SET_BOX_STATE:
            cap_box_state_refresh(*value);
            break;
        case CAP_SET_OFFSET:
            cap_set_offset(*((int32_t *)value), *((int32_t *)(value+4)));
            if (*(uint32_t *)(value) != 0xFFFFFFFF && *(uint32_t *)(value+4) != 0xFFFFFFFF)
            {
                CAP_TRACE(0, "capsensor_set_calculate_flag");
                capsensor_set_calculate_flag(false);
            }
            
            break;
        case CAP_CALIB_OFFSET:
            cap_calib_offset();
            break;
#ifdef CAPSENSOR_FAC_CALCULATE
        case CAP_TOUCH_CLEARANCE:
            user_cal_id_product_set_val(CAL_ID_PRODUCT_TOUCH_CLEARANCE);
            user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
            capsensor_factory_calculate_flag_set(true, false);
            break;
        case CAP_WEAR_CLEARANCE:
            app_odm_factory_baseline_value_reset();
            capsensor_restart();   //重启capsensor
            user_timer_ctrl_stop((uint32_t)cap_delay_wear_factory_calculate_flag_set);
            user_timer_ctrl_start((uint32_t)1000, (uint32_t)cap_delay_wear_factory_calculate_flag_set, 0, 0, 0);
            break;
#ifdef CAPSENSOR_TOUCH
        case CAP_TOUCH_CLEARANCE_RSP:
            {
                int cal_touch_data;
                capsensor_get_touch_clearance_cal_data(&cal_touch_data);
                CAP_TRACE(0, "CAP_TOUCH_CLEARANCE_RSP %d", cal_touch_data);
                user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE_FINISH);
            }
            break;
#endif
        case CAP_WEAR_CLEARANCE_RSP:
            {
                capsensor_wear_cal_data cap_wear_cal_data;
                int cal_wear_data_buf[4];
				uint8_t i = 0;
                uint32_t baseline_value_p[8] = {0}, baseline_value_n[4] = {0};
                capsensor_get_wear_cal_data(&cap_wear_cal_data);
                capsensor_get_wear_clearance_cal_data(cal_wear_data_buf);
                capsensor_driver_baseline_reg_read(baseline_value_p, baseline_value_n);
                CAP_TRACE(0, "CAP_WEAR_CLEARANCE_RSP: %d  %d  %d  %d", cal_wear_data_buf[0], cal_wear_data_buf[1], \
                            cal_wear_data_buf[2], cal_wear_data_buf[3]);
                user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE_FINISH);
				for (i = 0; i < 8; i++) {
				    USER_TRACE(0, "CAP_WEAR_CLEARANCE_RSP: baseline_value_p[%d] %d", i, baseline_value_p[i]);
				}
				for (i = 0; i < 4; i++) {
				    USER_TRACE(0, "CAP_WEAR_CLEARANCE_RSP: baseline_value_n[%d] %d", i, baseline_value_n[i]);
				}
				USER_TRACE(0, "CAP_WEAR_CLEARANCE_RSP: offset0: %d", cap_wear_cal_data.wear_offset0);
                app_odm_factory_set_offset(cap_wear_cal_data.wear_offset0, cap_wear_cal_data.wear_offset1);
                app_user_data_offset_save(cap_wear_cal_data.wear_offset0, cap_wear_cal_data.wear_offset1);
                app_odm_factory_baseline_value_write_to_flash(baseline_value_p, baseline_value_n);
            }
            break;
        case CAP_TOUCH_PRODUCT:
            user_cal_id_product_set_val(CAL_ID_PRODUCT_TOUCH_DIFF);
            user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
            capsensor_factory_calculate_flag_set(false, true);
            break;
        case CAP_WEAR_PRODUCT:
            user_cal_id_product_set_val(CAL_ID_PRODUCT_WEAR_DIFF);
            user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TTEST_MODE_ONGOING);
            capsensor_factory_calculate_flag_set(false, true);
            break;
#ifdef CAPSENSOR_TOUCH
        case CAP_TOUCH_PRODUCT_RSP:
            {
                capsensor_touch_cal_data cap_touch_cal_data;
                int cal_touch_diff_data;
                capsensor_get_touch_cal_data(&cap_touch_cal_data);
                capsensor_get_touch_diff_cal_data(&cal_touch_diff_data);
                CAP_TRACE(0, "CAP_TOUCH_PRODUCT_RSP %d", cal_touch_diff_data);
                CAP_TRACE(0, "CAP_TOUCH_PRODUCT_RSP: %d  %d  %d", cap_touch_cal_data.touch_diff0 , \
                cap_touch_cal_data.touch_noise0, cap_touch_cal_data.touch_snr0);
                user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE_FINISH);
            }
            break;
#endif
        case CAP_WEAR_PRODUCT_RSP:
            {
                capsensor_wear_cal_data cap_wear_cal_data;
                uint8_t i = 0;
                int cal_wear_diff_data[4];
                uint32_t baseline_value_p[8] = {0}, baseline_value_n[4] = {0};
                capsensor_get_wear_cal_data(&cap_wear_cal_data);
                capsensor_get_wear_diff_cal_data(cal_wear_diff_data);
                capsensor_driver_baseline_reg_read(baseline_value_p, baseline_value_n);
                for (i = 0; i < 8; i++)
                {
                    CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: baseline_value_p %d", baseline_value_p[i]);
                }
                for (i = 0; i < 4; i++)
                {
                    CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: baseline_value_n %d", baseline_value_n[i]);
                }
                CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: %d  %d  %d  %d", cal_wear_diff_data[0], cal_wear_diff_data[1], \
                cal_wear_diff_data[2], cal_wear_diff_data[3]);
                CAP_TRACE(0, "CAP_WEAR_PRODUCT_RSP: %d  %d  %d  %d %d %d %d %d", cap_wear_cal_data.wear_diff0, cap_wear_cal_data.wear_diff1, \
                cap_wear_cal_data.wear_offset0, cap_wear_cal_data.wear_offset1, cap_wear_cal_data.wear_noise0, \
                cap_wear_cal_data.wear_noise1, cap_wear_cal_data.wear_snr0, cap_wear_cal_data.wear_snr1);
                user_cal_id_product_mode_set_val(CAL_ID_PRODUCT_TEST_MODE_FINISH);
                app_odm_factory_set_offset(cap_wear_cal_data.wear_offset0, cap_wear_cal_data.wear_offset1);
                app_user_data_offset_save(cap_wear_cal_data.wear_offset0, cap_wear_cal_data.wear_offset1);
                app_odm_factory_baseline_value_write_to_flash(baseline_value_p, baseline_value_n);
            }
            break;
#endif
        default:
            break;
    }
    return 0;
}

