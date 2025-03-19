#ifndef __SYSTEM_CHIP_H__
#define __SYSTEM_CHIP_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

void chip_power_off(void);
void chip_reset(uint8_t type);
void app_single_dld_mode_enter(void);
void app_dut_mode_enter(void);
#ifndef USER_STEREO_CFG
void app_freeman_mode_enter(void);
#endif
#ifdef BOX_V3_BASEUS
void factory_system_sw_version_get(uint8_t *data);
#endif
void system_sw_version_get(uint8_t *sw_version);
void system_hw_version_get(char *buff);
void app_user_delay(uint32_t ms);
#ifdef AGING_TEST
void at_power_status_ctrl(bool enable);
#endif
#ifdef __cplusplus
}
#endif
#endif

