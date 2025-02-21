#ifndef __I2C_H__
#define __I2C_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

int i2c_write_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length);
int i2c_read_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length);

int gpio_i2c_open(void);
uint32_t gpio_i2c_write_data(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t length);
uint32_t gpio_i2c_read_data(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t length);

#ifdef __cplusplus
}
#endif
#endif


