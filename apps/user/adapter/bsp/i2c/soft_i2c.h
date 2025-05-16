#ifndef __ADAPTION_H__
#define __ADAPTION_H__
#include "stdint.h"
#include "hal_trace.h"


#include "hal_i2c.h"

#ifdef __cplusplus
extern "C" {
#endif


int soft_i2c_read_data(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t length);
int soft_i2c_write_data(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t length);


#ifdef __cplusplus
}
#endif

#endif

