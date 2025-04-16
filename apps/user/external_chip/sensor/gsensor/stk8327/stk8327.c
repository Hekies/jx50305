#include "stk8327.h"
#include "cmsis_os.h"
#include "i2c.h"
#include "gpio_config.h"
#include "user_debug.h"
#include "gsensor.h"

#define GSENSOR_DEBUG_OPEN

#ifdef GSENSOR_DEBUG_OPEN
#define GSENSOR_TRACE(n, s, ...)    USER_TRACE(n, "[GSR]" s, ##__VA_ARGS__)
#else
#define GSENSOR_TRACE(...)
#endif

#define skt8327_abs(x) (((x) > 0) ? (x) : (-(x)))

int32_t skt8327_i2c_read(uint8_t reg_addr, uint8_t *data, uint8_t len)
{
    int32_t ret = 0;
    ret = i2c_read_data(STK8327_SLAVE_ADDR, reg_addr, data, len);
    if (ret != 0) {
        GSENSOR_TRACE(0, "stk8327_i2c_read fail ret:%d addr:0x%x\n", ret, reg_addr);
    }
    return ret;
}

int32_t skt8327_i2c_write(uint8_t reg_addr, uint8_t data)
{
    int32_t ret = 0;
    ret = i2c_write_data(STK8327_SLAVE_ADDR, reg_addr, &data, 1);
    if (ret != 0) {
        GSENSOR_TRACE(0, "stk8327_i2c_write fail ret:%d addr:0x%x\n", ret, reg_addr);
    }
    return ret;
}

static bool skt8327_check_id(void)
{
    int32_t ret = 0;
    uint8_t chip_id = 0;
    skt8327_i2c_write(STK8327_REG_SWRST, 0xB6); //software reset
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

static int32_t stk8327_init(void)
{
    gsensor_i2c_init();

    osDelay(100);

    if (skt8327_check_id()) {
        GSENSOR_TRACE(0, "stk8327 int success\n");
    }

    return 0;
}

#if 0
static int32_t stk8327_open(void)
{
    uint8_t reg_val = 0;

    skt8327_i2c_read(STK8327_REG_POWMODE, &reg_val, 1);
    if (reg_val & 0x80) {
        reg_val &= 0x7F;
        skt8327_i2c_write(STK8327_REG_POWMODE, reg_val); //active mode
    }
    return 0;
}

static int32_t stk8327_close(void)
{
    return skt8327_i2c_write(STK8327_REG_POWMODE, 0x80); //suspend mode
}

static int32_t stk8327_get_data(int16_t *xyz_data, int16_t len)
{
    uint8_t reg_val[6] = {0};

    skt8327_i2c_read(STK8327_REG_XOUT1, &reg_val[0], 1);
    skt8327_i2c_read(STK8327_REG_XOUT2, &reg_val[1], 1);
    xyz_data[0] = ((int16_t)(reg_val[1] << 8 | reg_val[0])) >> 4;

    skt8327_i2c_read(STK8327_REG_YOUT1, &reg_val[2], 1);
    skt8327_i2c_read(STK8327_REG_YOUT2, &reg_val[3], 1);
    xyz_data[1] = ((int16_t)(reg_val[3] << 8 | reg_val[2])) >> 4;

    skt8327_i2c_read(STK8327_REG_ZOUT1, &reg_val[4], 1);
    skt8327_i2c_read(STK8327_REG_ZOUT2, &reg_val[5], 1);
    xyz_data[2] = ((int16_t)(reg_val[5] << 8 | reg_val[4])) >> 4;

    GSENSOR_TRACE(0,"stk8327 x=%d y=%d z=%d", xyz_data[0], xyz_data[1], xyz_data[2]);
    return 0;
}
#endif

static int32_t stk8327_reset_interrupt(void)
{
    return skt8327_i2c_write(STK8327_REG_INTCFG2, 0x8F); //reset & set latched again
}

#if 0
#define FIFO_LEVEL    48
#define FRONT_BACK_BOUNDARY    (FIFO_LEVEL / 2)
static int32_t skt8327_get_tap_ratio(void)
{
    uint8_t reg_val[2];
    int32_t ratio, temp;
    int32_t max_front = 0;
    int32_t max_back = 0;
    int32_t fifo_data[FIFO_LEVEL] = {0};    // unit:mg
    int32_t data_delta[FIFO_LEVEL] = {0};

    for (uint8_t i = 0; i < FIFO_LEVEL; i++) {
        skt8327_i2c_read(STK8327_REG_FIFODATA, reg_val, 2);
        fifo_data[i] = (int16_t)((reg_val[1] << 8) | reg_val[0]) >> 4;
    }

    for (uint8_t i = 0; i < FIFO_LEVEL - 1; i++) {
        data_delta[i] = fifo_data[i] - fifo_data[i + 1];
    }

    for (uint8_t i = 0; i < FRONT_BACK_BOUNDARY; i++) {
        temp = skt8327_abs(data_delta[i]);
        if (temp > max_front) {
            max_front = temp;
        }
    }

    for (uint8_t i = FRONT_BACK_BOUNDARY; i < FIFO_LEVEL - 1; i++) {
        temp = skt8327_abs(data_delta[i]);
        if (temp > max_back) {
            max_back = temp;
        }
    }

    if (max_back != 0 && max_front >= 0) {
        ratio = max_front / max_back;
    } else {
        ratio = 0;
    }

    return ratio;
}
#endif

GSENSOR_OPERATE_T gsensor_opt = {
    .init = stk8327_init,
    .open = NULL,
    .close = NULL,
    .get_data = NULL,
    .get_state = NULL,
    .reset_interrupt = stk8327_reset_interrupt,
    .get_tap_ratio = NULL,
};
