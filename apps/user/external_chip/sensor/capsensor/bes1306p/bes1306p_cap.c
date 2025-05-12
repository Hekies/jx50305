
#include "app_capsensor.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "user_debug.h"
#include "capsensor_driver.h"
#include "bes1306p_cap.h"
#include "capsensor.h"
#include "device_adapter.h"
#include "capsensor_algorithm.h"
#include "capsensor_driver_best1306p.h"
#include "app_user.h"

void bes1306p_cap_event_handle(uint8_t event);
static CAPSENSOR_STATUS_T cap_status;
uint32_t bes1306p_cap_init(void)
{
    uint8_t event = 0;

    int offset0, offset1;
	int factory_offset0, factory_offset1;
    uint32_t baseline_value_p[8];
    uint32_t baseline_value_n[4];
    app_user_odm_factory_get_offset(&factory_offset0, &factory_offset1);
    app_user_get_init_data(&offset0, &offset1, baseline_value_p, baseline_value_n);
    USER_TRACE(0, "bes1306p_cap_init offset0: %d offset1: %d", offset0, offset1);

#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    if (offset0 != 0 && offset0 != 0xFFFFFFFF) {
#else
    if (offset0 != 0 && offset0 != 0xFFFFFFFF && offset1 != 0 && offset1 != 0xFFFFFFFF) {
#endif
        USER_TRACE(0, "bes1306p_cap_init set offset");
        capsensor_set_offset(offset0, offset1);
        capsensor_set_learn_offset(offset0, offset1);
        capsensor_set_calculate_flag(false);
    }
	if (factory_offset0 != 0 && factory_offset0 != 0xFFFFFFFF) {
		USER_TRACE(0, "bes1306p_cap_init factory offset:%d", factory_offset0);
        capsensor_set_factory_offset(factory_offset0, factory_offset1);
	}
    cap_status.wear = false;
    event = app_capsensor_event_get(bes1306p_cap_event_handle);
    if (event == CAP_KEY_EVENT_ON_EAR) {
        cap_status.wear = true;
    } else if (event == CAP_KEY_EVENT_OFF_EAR) {
        cap_status.wear = false;
    }
	USER_TRACE(0, "bes1306p_cap_init end");
    return 0;
}

void bes1306p_cap_baseline_init(void)
{
    uint8_t i = 0;
    uint32_t baseline_value_p[8];
    uint32_t baseline_value_n[4];
    int offset0 = 0, offset1 = 0;

    app_user_get_init_data(&offset0, &offset1, baseline_value_p, baseline_value_n);
    for (i = 0; i < 8; i++) {
        USER_TRACE(0, "baseline_init: baseline_value_p[%d] %d", i, baseline_value_p[i]);
    }
    for (i = 0; i < 4; i++) {
        USER_TRACE(0, "baseline_init: baseline_value_n[%d] %d", i, baseline_value_n[i]);
    }

    if (baseline_value_p[0] != 0xFFFFFFFF && baseline_value_n[0] != 0xFFFFFFFF) {
        USER_TRACE(0,"baseline_init set baseline_dr");
        capsensor_driver_baseline_dr(baseline_value_p, baseline_value_n);
    }
}

uint32_t bes1306p_cap_get_params(CAPSENSOR_PARAMS_T *param)
{
    int offset0_cur, offset1_cur, ear_state;
    capsensor_get_app_para((int *)(&param->offset0), (int *)(&param->offset1), &offset0_cur, &offset1_cur, &ear_state);
    capsensor_get_learn_offset((int *)(&param->offset0), (int *)(&param->offset1));
    return 0;
}

uint32_t bes1306p_cap_set_params(CAPSENSOR_PARAMS_T *param)
{
    if (param->box_state == 0) {
        capsensor_set_box_state(0);
    } else if (param->box_state == 1) {
        capsensor_set_box_state(2);
    }

    if (param->offset0 != 0 && param->offset0 != 0xFFFFFFFF && param->offset1 != 0 && param->offset1 != 0xFFFFFFFF) {
        capsensor_set_offset((param->offset0), (param->offset1));
		USER_TRACE(0, "capsensor_set_offset ");
    }
    USER_TRACE(0, "bes1306p_cap_set_params %x, %d, %d", param->box_state, param->offset0 , param->offset1);
    return 0;
}

uint32_t bes1306p_cap_get_status(CAPSENSOR_STATUS_T *status)
{
    status->wear = cap_status.wear;
    return 0;
}

void bes1306p_cap_event_handle(uint8_t event)
{
    if (event == CAP_KEY_EVENT_ON_EAR) {
        cap_status.wear = true;
    } else if (event == CAP_KEY_EVENT_OFF_EAR) {
        cap_status.wear = false;
    }
    device_msg_send(CAP_GET_STATUS, NULL, 0);
}

CAPSENSOR_OPERATE_T capsensor_opt = {
    .init = bes1306p_cap_init,
    .get_params = bes1306p_cap_get_params,
    .set_params = bes1306p_cap_set_params,
    .get_state = bes1306p_cap_get_status,

};


