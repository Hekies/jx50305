#ifndef _STK8327_H__
#define _STK8327_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define STK8327_CHIPID    0x26

#define STK8327_SLAVE_ADDR    0x1F

#define STK8327_REG_CHIPID     0x00

#define STK8327_REG_XOUT1    0x02
#define STK8327_REG_XOUT2    0x03
#define STK8327_REG_YOUT1    0x04
#define STK8327_REG_YOUT2    0x05
#define STK8327_REG_ZOUT1    0x06
#define STK8327_REG_ZOUT2    0x07

#define STK8327_REG_RANGESEL     0x0F
#define STK8327_REG_BWSEL        0x10
#define STK8327_REG_POWMODE      0x11
#define STK8327_REG_ODRMODE      0x12
#define STK8327_REG_DATASETUP    0x13
#define STK8327_REG_SWRST        0x14

#define STK8327_REG_INTEN1    0x16
#define STK8327_REG_INTEN2    0x17

#define STK8327_REG_INTMAP1    0x19
#define STK8327_REG_INTMAP2    0x1A

#define STK8327_REG_INTCFG1    0x20
#define STK8327_REG_INTCFG2    0x21

#define STK8327_REG_SLOPEDLY    0x27
#define STK8327_REG_SLOPETHD    0x28
#define STK8327_REG_SIGMOT1     0x29
#define STK8327_REG_SIGMOT2     0x2A
#define STK8327_REG_SIGMOT3     0x2B

#define STK8327_REG_INTFCFG    0x34

#define STK8327_REG_FIFOCFG1    0x3D
#define STK8327_REG_FIFOCFG2    0x3E
#define STK8327_REG_FIFODATA    0x3F

int32_t stk8327_init(void);


int32_t skt8327_i2c_read(uint8_t reg_addr, uint8_t *data, uint8_t len);
int32_t skt8327_i2c_write(uint8_t reg_addr, uint8_t *data, uint8_t len);
#ifdef PRODUCT_PM136
void factory_get_stk8327_gsensor_data(int16_t *xyz_acc_data);
#endif
#ifdef __cplusplus
}
#endif

#endif

