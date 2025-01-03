#ifndef __POWER_MASS_DATA_H__
#define __POWER_MASS_DATA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "plat_types.h"

void power_mass_data_dot_idle_timeout(void);
void power_mass_data_dot_inbox_bat(uint8_t inout_state);

#ifdef __cplusplus
}
#endif

#endif