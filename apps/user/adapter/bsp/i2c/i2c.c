/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <stdio.h>
#include <string.h>
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "hal_i2c.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "math.h"
#include "cmsis_os.h"
#include "gpio_config.h"

#define I2C_CHANNEL HAL_I2C_ID_4
#ifdef I2C_CHANNEL

static struct HAL_I2C_CONFIG_T i2c_config = {
    .mode = HAL_I2C_API_MODE_TASK,
    .use_dma = 0,
    .use_sync = 1,
    .speed = 100000,
    .as_master = 1,
    .rising_time_ns = 0,
    .addr_as_slave = 0,
};

#define BUFFER_SIZE_MAX         128
static uint8_t buffer[BUFFER_SIZE_MAX] = {0};

int i2c_reg_read_with_len(uint32_t device_addr, uint8_t reg, uint8_t *val, uint16_t len)
{
    int32_t ret = 0;
    if (len > BUFFER_SIZE_MAX)
    {
        len = BUFFER_SIZE_MAX;
    }

    // I2C open.
    ret = (int32_t)hal_i2c_open(I2C_CHANNEL, &i2c_config);
    if (ret)
    {
        TRACE(0, "[%s] I2C(%d) open failed. ret = %x.", __func__, I2C_CHANNEL, ret);
        return ret;
    }

    buffer[0] = reg;
    ret = hal_i2c_recv(I2C_CHANNEL, device_addr, buffer, 1, len, HAL_I2C_RESTART_AFTER_WRITE, 0, 0);
    if (ret)
    {
        TRACE(0, "%s:i2c recv failed, chn:%d dev:%d reg:%d ret = %x", __func__, I2C_CHANNEL, device_addr, reg, ret);
        hal_i2c_close(I2C_CHANNEL);
        return ret;
    }
    for (int i = 0; i < len; i++)
    {
        val[i] = buffer[i + 1];
    }

    hal_i2c_close(I2C_CHANNEL);
    return 0;
}


int i2c_reg_write_with_len(uint32_t device_addr, uint8_t reg, uint8_t *val, uint16_t len)
{
    int32_t ret = 0;

    buffer[0] = reg;

    if (len > BUFFER_SIZE_MAX)
    {
        len = BUFFER_SIZE_MAX;
    }

    for (int i = 0; i < len; i++)
    {
        buffer[i + 1] = val[i];
    }

    // I2C open.
    ret = (int32_t)hal_i2c_open(I2C_CHANNEL, &i2c_config);
    if (ret)
    {
        TRACE(TR_LEVEL_DEBUG, "[%s] I2C(%d) open failed. ret = %x.", __func__, I2C_CHANNEL, ret);
        return ret;
    }

    ret = hal_i2c_send(I2C_CHANNEL, device_addr, buffer, 1, len, 0, 0);
    if (ret)
    {
        TRACE(TR_LEVEL_DEBUG, "%s i2c send failed, ret = %x", __func__, ret);
        hal_i2c_close(I2C_CHANNEL);
        return ret;
    }
    hal_i2c_close(I2C_CHANNEL);
    return 0;
}

int i2c_write_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length)
{
    int32_t ret = 0;
    for(uint8_t i = 0; i < 5; i++)
    {
        ret = i2c_reg_write_with_len(add, reg, data, length);
        if(!ret)
        {
            return ret;
        }
        i2c_reset();
    }

    return ret;
}

int i2c_read_data(unsigned char add, unsigned char reg, unsigned char *data, unsigned char length)
{
    int32_t ret = 0;
    for(uint8_t i = 0; i < 5; i++)
    {
        ret = i2c_reg_read_with_len(add, reg, data, length);
        if(!ret)
        {
            return ret;
        }
        i2c_reset();
    }
    return ret;
}

#endif

#ifdef ANALOG_IIC
static const struct HAL_GPIO_I2C_CONFIG_T gpio_i2c = {
    .scl = HAL_IOMUX_PIN_P1_0,
    .sda = HAL_IOMUX_PIN_P1_1,
    .speed = 100
};

int gpio_i2c_open()
{
    return hal_gpio_i2c_open(&gpio_i2c);
}

uint32_t gpio_i2c_write_data(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t length)
{
    uint8_t buf[64] = {0};
    buf[0] = reg;
    memcpy(buf + 1, data, length);
    return hal_gpio_i2c_simple_send(&gpio_i2c, addr, buf, strlen((const char *)buf));
}

uint32_t gpio_i2c_read_data(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t length)
{
    return hal_gpio_i2c_simple_recv(&gpio_i2c, addr, &reg, 1, data, length);
}
#endif
