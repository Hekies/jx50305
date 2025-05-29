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

#ifdef PRODUCT_PM136
void factory_get_stk8327_gsensor_data(int16_t *xyz_acc_data) 
{
    uint8_t RegReadValue[8] = {0};
    int16_t xyz_acc_lsb[3] = {0};
    
    RegReadValue[0] = STK8327_CHIPID;
    RegReadValue[1] = stk8327_init(); // 假设 stk8327_init 返回初始化状态

    // 读取 X 轴加速度数据（寄存器 XOUT1 和 XOUT2）
    skt8327_i2c_read(STK8327_REG_XOUT1, &RegReadValue[2], 1);
    skt8327_i2c_read(STK8327_REG_XOUT2, &RegReadValue[3], 1);
    xyz_acc_lsb[0] = (int16_t)(RegReadValue[3] << 8 | RegReadValue[2]);

    // 读取 Y 轴加速度数据（寄存器 YOUT1 和 YOUT2）
    skt8327_i2c_read(STK8327_REG_YOUT1, &RegReadValue[4], 1);
    skt8327_i2c_read(STK8327_REG_YOUT2, &RegReadValue[5], 1);
    xyz_acc_lsb[1] = (int16_t)(RegReadValue[5] << 8 | RegReadValue[4]);

    // 读取 Z 轴加速度数据（寄存器 ZOUT1 和 ZOUT2）
    skt8327_i2c_read(STK8327_REG_ZOUT1, &RegReadValue[6], 1);
    skt8327_i2c_read(STK8327_REG_ZOUT2, &RegReadValue[7], 1);
    xyz_acc_lsb[2] = (int16_t)(RegReadValue[7] << 8 | RegReadValue[6]);

    // 数据分辨率处理 0.061 mg/LSB
    xyz_acc_data[0] = (int16_t)(xyz_acc_lsb[0] * 0.061);
    xyz_acc_data[1] = (int16_t)(xyz_acc_lsb[1] * 0.061);
    xyz_acc_data[2] = (int16_t)(xyz_acc_lsb[2] * 0.061);

    GSENSOR_TRACE(0,"STK8327_CHIP_ID=0x%02X, init=%d, X=%d, Y=%d, Z=%d",
                           RegReadValue[0], RegReadValue[1],
                           xyz_acc_data[0], xyz_acc_data[1], xyz_acc_data[2]);

}
#endif