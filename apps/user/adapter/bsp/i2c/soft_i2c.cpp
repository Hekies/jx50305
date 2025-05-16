
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "cmsis.h"
#include "hal_timer.h"

#include "hal_i2c.h"
#include "hal_bootmode.h"
#include "hal_iomux_best1306p.h"
#include "gpio_config.h"

#include "soft_i2c.h"



extern uint8_t bt_addr[6];

/*****************************     I2C     **************************************/
//#define USE_I2C_CLK_400K

#ifdef USE_I2C_CLK_400K
#define ADA_DURATION_INIT_1     200
#define ADA_DURATION_INIT_2     200
#define ADA_DURATION_INIT_3     200

#define ADA_DURATION_START_1    200
#define ADA_DURATION_START_2    200
#define ADA_DURATION_START_3    200

#define ADA_DURATION_STOP_1     260
#define ADA_DURATION_STOP_2     200
#define ADA_DURATION_STOP_3     430

#define ADA_DURATION_HIGH       300
#define ADA_DURATION_LOW        200

#define ADA_RECOVERY_DELAY      500
#else
#define ADA_DURATION_INIT_1     600
#define ADA_DURATION_INIT_2     600
#define ADA_DURATION_INIT_3     600

#define ADA_DURATION_START_1    600
#define ADA_DURATION_START_2    600
#define ADA_DURATION_START_3    600

#define ADA_DURATION_STOP_1     800
#define ADA_DURATION_STOP_2     600
#define ADA_DURATION_STOP_3     1300

#define ADA_DURATION_HIGH       900
#define ADA_DURATION_LOW        600

#define ADA_RECOVERY_DELAY      1500
#endif

#define ADA_GPIO_I2C_DELAY(duration)    hal_sys_timer_delay_ns(duration);

__STATIC_FORCEINLINE void adaGpioInitIO(uint8_t port, uint8_t direction, uint8_t val_for_out)
{
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)port, (enum HAL_GPIO_DIR_T)direction, val_for_out);
}

__STATIC_FORCEINLINE void adaGpioWriteIO(uint8_t port, uint8_t data)
{
    if (data) {
        hal_gpio_pin_set((enum HAL_GPIO_PIN_T)port);
    } else {
        hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)port);
    }
}

__STATIC_FORCEINLINE uint8_t adaGpioReadIO(uint8_t port)
{
    return hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)port);
}

/*********************************************************************************
//handle:adaI2cStart
//input:i2c io cfg
//output:void
//function:Start i2c.
*********************************************************************************/
void adaI2cStart(const struct HAL_GPIO_I2C_CONFIG_T *cfg)
{
    adaGpioInitIO(cfg->sda, 1, 1);
    adaGpioWriteIO(cfg->sda, 1);
    adaGpioWriteIO(cfg->scl, 1);

    ADA_GPIO_I2C_DELAY(ADA_DURATION_START_1);
    adaGpioWriteIO(cfg->sda, 0);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_START_2);
    adaGpioWriteIO(cfg->scl, 0);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_START_3);
}

/*********************************************************************************
//handle:adaI2cStop
//input:i2c io cfg
//output:void
//function:Stop i2c.
*********************************************************************************/
void adaI2cStop(const struct HAL_GPIO_I2C_CONFIG_T *cfg)
{
    adaGpioWriteIO(cfg->scl, 0);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
    adaGpioInitIO(cfg->sda, 1, 0);
    adaGpioWriteIO(cfg->sda, 0);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_STOP_1);
    adaGpioWriteIO(cfg->scl, 1);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_STOP_2);
    adaGpioWriteIO(cfg->sda, 1);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_STOP_3);
}

/*********************************************************************************
//handle:adaGpioI2cTxByte
//input:i2c io cfg;tx data;
//output:void
//function:Gpio send data.
*********************************************************************************/
uint8_t adaGpioI2cTxByte(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t data)
{
    uint8_t i;
    uint8_t temp_value;

    for (i = 7; (i >= 0) && (i <= 7); i--) {
        adaGpioWriteIO(cfg->scl, 0); /* low */
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
        if (i == 7) {
            adaGpioInitIO(cfg->sda, 1, 0);
        }
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
        adaGpioWriteIO(cfg->sda, ((data >> i) & 0x01));
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW / 2);
        adaGpioWriteIO(cfg->scl, 1); /* high */
        ADA_GPIO_I2C_DELAY(ADA_DURATION_HIGH);
    }
    adaGpioWriteIO(cfg->scl, 0); /* low */
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
    adaGpioInitIO(cfg->sda, 0, 1);/* input  */
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW / 2);
    adaGpioWriteIO(cfg->scl, 1); /* high */
    ADA_GPIO_I2C_DELAY(ADA_DURATION_HIGH);
    temp_value = adaGpioReadIO(cfg->sda);
    adaGpioWriteIO(cfg->scl, 0); /* low */
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
    return temp_value;
}

/*********************************************************************************
//handle:adaGpioI2cRxByte
//input:i2c io cfg;tx data;
//output:void
//function:Gpio receive data.
*********************************************************************************/
void adaGpioI2cRxByte(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t *data, uint8_t ack)
{
    uint8_t i;
    uint8_t dataCache;

    dataCache = 0;
    for (i = 7; (i >= 0) && (i <= 7); i--) {
        adaGpioWriteIO(cfg->scl, 0);
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
        if (i == 7) {
            adaGpioInitIO(cfg->sda, 0, 1);
        }
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
        adaGpioWriteIO(cfg->scl, 1);
        ADA_GPIO_I2C_DELAY(ADA_DURATION_HIGH);
        dataCache |= (adaGpioReadIO(cfg->sda) << i);
        ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW / 2);
    }

    adaGpioWriteIO(cfg->scl, 0);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
    adaGpioInitIO(cfg->sda, 1, 1);
    adaGpioWriteIO(cfg->sda, ack);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW / 2);
    adaGpioWriteIO(cfg->scl, 1);
    ADA_GPIO_I2C_DELAY(ADA_DURATION_HIGH);
    adaGpioWriteIO(cfg->scl, 0); /* low */
    ADA_GPIO_I2C_DELAY(ADA_DURATION_LOW);
    *data = (uint8_t)dataCache;
}

/*********************************************************************************
//handle:adaI2cWriteByte
//input:void
//output:resault of i2c write
//function:Write byte.
*********************************************************************************/
uint8_t adaI2cWriteByte(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t devAddr, uint8_t regAddr, uint8_t writeData)
{
    uint8_t ack = 1;

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, (devAddr & 0x7F) << 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }

    ack = adaGpioI2cTxByte(cfg, regAddr);
    ack = adaGpioI2cTxByte(cfg, writeData);
    adaI2cStop(cfg);

    return ack;
}

/*********************************************************************************
//handle:adaI2cReadByte
//inputvoid
//output:resault of i2c read
//function:Read byte.
*********************************************************************************/
uint8_t adaI2cReadByte(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t devAddr, uint8_t regAddr, uint8_t *readData)
{
    uint8_t ack = 1;
    uint8_t tempdata;

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, (devAddr & 0x7F) << 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }
    ack = adaGpioI2cTxByte(cfg, regAddr);

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, ((devAddr & 0x7F) << 1) | 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }
    adaGpioI2cRxByte(cfg, &tempdata, 1);
    *readData = tempdata;
    adaI2cStop(cfg);

    return ack;

}

/*********************************************************************************
//handle:adaI2cWriteBuf
//input:void
//output:resault of i2c write
//function:Write some bytes.
*********************************************************************************/
uint8_t adaI2cWriteBuf(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t devAddr, uint8_t regAddr, uint8_t *writeData, uint32_t writeDataLen)
{
    uint8_t ack = 1;
    uint32_t i;

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, (devAddr & 0x7F) << 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }

    if(writeDataLen){
        ack = adaGpioI2cTxByte(cfg, regAddr);
    }

    for (i = 0; i < writeDataLen; i++, writeData++) {
        ack = adaGpioI2cTxByte(cfg, *writeData);
    }
    adaI2cStop(cfg);

    return ack;
}

/*********************************************************************************
//handle:adaI2cAddressLenWriteBuf
//input:void
//output:resault of i2c write
//function:Write some bytes no address.
*********************************************************************************/
uint8_t adaI2cAddressLenWriteBuf(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t devAddr, uint8_t regAddr, uint32_t regAddrLen, uint8_t *writeData, uint32_t writeDataLen)
{
    uint8_t ack = 1;
    uint32_t i;

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, (devAddr & 0x7F) << 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }

    if(regAddrLen){
        ack = adaGpioI2cTxByte(cfg, regAddr);
    }

    for (i = 0; i < writeDataLen; i++, writeData++) {
        ack = adaGpioI2cTxByte(cfg, *writeData);
    }
    adaI2cStop(cfg);

    return ack;
}

/*********************************************************************************
//handle:adaI2cReadBuf
//input:void
//output:resault of i2c read
//function:Read some bytes.
*********************************************************************************/
uint8_t adaI2cReadBuf(const struct HAL_GPIO_I2C_CONFIG_T *cfg, uint8_t devAddr, uint8_t *regAddr, uint32_t regAddrLen, uint8_t *readData, uint32_t readDataLen)
{
    uint8_t ack = 1;
    uint8_t tempdata;
    uint32_t i;

    if (regAddrLen) {
        adaI2cStart(cfg);
        ack = adaGpioI2cTxByte(cfg, (devAddr & 0x7F) << 1);
        if (ack) {
            adaI2cStop(cfg);
            return ack;
        }

        for (i = 0; i < regAddrLen; i++, regAddr++) {
            ack = adaGpioI2cTxByte(cfg, *regAddr);
        }
    }

    adaI2cStart(cfg);
    ack = adaGpioI2cTxByte(cfg, ((devAddr & 0x7F) << 1) | 1);
    if (ack) {
        adaI2cStop(cfg);
        return ack;
    }

    for (i = 0; i < readDataLen; i++, readData++) {
        adaGpioI2cRxByte(cfg, &tempdata, (i == readDataLen - 1));
        *readData = tempdata;
    }
    adaI2cStop(cfg);


    return ack;

}

const HAL_GPIO_I2C_CONFIG_T cfg = {
    HAL_GPIO_PIN_P1_0,
    HAL_GPIO_PIN_P1_1,
    100,
};

int soft_i2c_read_data(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t length)
{
    uint8_t regAddr = reg;
    adaI2cReadBuf(&cfg, addr, &regAddr, 1, data, length);
    return 0;
}

int soft_i2c_write_data(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t length)
{
    uint8_t regAddr = reg;
    adaI2cWriteBuf(&cfg, addr, regAddr, data, length);
    return 0;
}
