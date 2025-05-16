#include "stk8327.h"
#include "cmsis_os.h"
#include "i2c.h"
#include "soft_i2c.h"
#include "gpio_config.h"
#include "user_debug.h"
#include "gsensor.h"

#define GSENSOR_DEBUG_OPEN

#ifdef GSENSOR_DEBUG_OPEN
#define GSENSOR_TRACE(n, s, ...)    USER_TRACE(n, "[GSR]" s, ##__VA_ARGS__)
#else
#define GSENSOR_TRACE(...)
#endif

int32_t skt8327_i2c_read(uint8_t reg_addr, uint8_t *data, uint8_t len)
{
    int32_t ret = 0;
    //GSENSOR_TRACE(0, "skt8327_i2c_read ret:%d addr:0x%x\n", ret, reg_addr);
    //ret = i2c_read_data(STK8327_SLAVE_ADDR, reg_addr, data, len);
    ret = soft_i2c_read_data(STK8327_SLAVE_ADDR, reg_addr, data, len);
    //GSENSOR_TRACE(0, "skt8327_i2c_read1 ret:%d addr:0x%x\n", ret, reg_addr);
    if (ret != 0) {
        GSENSOR_TRACE(0, "skt8327_i2c_read fail ret:%d addr:0x%x\n", ret, reg_addr);
    }
    return ret;
}

int32_t skt8327_i2c_write(uint8_t reg_addr, uint8_t *data, uint8_t len)
{
    int32_t ret = 0;
    //GSENSOR_TRACE(0, "skt8327_i2c_write ret:%d addr:0x%x\n", ret, reg_addr);
    //ret = i2c_write_data(STK8327_SLAVE_ADDR, reg_addr, &data, 1);
    ret = soft_i2c_write_data(STK8327_SLAVE_ADDR, reg_addr, data, len);
    //GSENSOR_TRACE(0, "skt8327_i2c_write1 ret:%d addr:0x%x\n", ret, reg_addr);
    if (ret != 0) {
        GSENSOR_TRACE(0, "skt8327_i2c_write fail ret:%d addr:0x%x\n", ret, reg_addr);
    }
    return ret;
}

static bool skt8327_check_id(void)
{
    int32_t ret = 0;
    uint8_t chip_id = 0;
    uint8_t data = 0xb6;
    skt8327_i2c_write(STK8327_REG_SWRST, &data, 1); //software reset
    osDelay(30);

    for (uint8_t i = 0; i < 3; i++) {
        ret = skt8327_i2c_read(STK8327_REG_CHIPID, &chip_id, 1);
        if(ret == 0 && chip_id == STK8327_CHIPID) {
            return true;
        }
    }
    GSENSOR_TRACE(0, "stk8327 check_id fail ret=0x%x\n", ret);
    return false;
}

int32_t stk8327_init(void)
{
    gsensor_i2c_init();

    osDelay(100);

    if (skt8327_check_id()) {
        GSENSOR_TRACE(0, "stk8327 int success\n");
        return 1;
    }

    return 0;
}

int32_t stk8327_reset_interrupt(void)
{
    uint8_t data = 0x8f;
    return skt8327_i2c_write(STK8327_REG_INTCFG2, &data, 1); //reset & set latched again
}

GSENSOR_OPERATE_T gsensor_opt = {
    .init = NULL,
    .open = NULL,
    .close = NULL,
    .get_data = NULL,//stk8327_get_data,
    .get_state = NULL,
    .reset_interrupt = NULL,
    .get_tap_ratio = NULL,
};
