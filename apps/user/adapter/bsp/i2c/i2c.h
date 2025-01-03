#ifndef __I2C_H__
#define __I2C_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

int i2c_write_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length);
int i2c_read_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length);

#ifdef __cplusplus
}
#endif
#endif


