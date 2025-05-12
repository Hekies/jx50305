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
#include "math.h"
#include "charge.h"
#include "gpio_config.h"
#include "hal_gpio.h"
#include "bes1306p_chg.h"
#include "hal_iomux.h"
#include "pmu.h"
#include "hal_trace.h"

static struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_charge_enable_cfg = {
    HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE
};

static struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_charge_status = {
    HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};

#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_charge_cfg0 = {
    HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL
};
#endif

struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_charge_cfg1 = {
    HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL
};

struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_shipmode_cfg = {
	HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE
};

static uint32_t bes1306p_chg_init(void)
{
    if (gpio_charge_enable_cfg.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_enable_cfg, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_enable_cfg.pin, HAL_GPIO_DIR_OUT, 0);
    }
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    if (gpio_charge_cfg0.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg0, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg0.pin, HAL_GPIO_DIR_OUT, 0);
    }
#endif
    if (gpio_charge_cfg1.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg1, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg1.pin, HAL_GPIO_DIR_OUT, 0);
    }

    if (gpio_charge_status.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_status, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_status.pin, HAL_GPIO_DIR_IN, 0);
    }

    if (gpio_shipmode_cfg.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_shipmode_cfg, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_shipmode_cfg.pin, HAL_GPIO_DIR_OUT, 0);
    }
    return 0;
}

static uint32_t bes1306p_chg_set_params(CHARGE_PARAMS_T *charge_params)
{
    if (charge_params->enable == false) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_enable_cfg.pin, HAL_GPIO_DIR_OUT, 1);
        TRACE(0,"bes1306 chg disenable.\n");
        return 0;
    }

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_enable_cfg.pin, HAL_GPIO_DIR_OUT, 0);
    
    if (charge_params->current < 30) {
        TRACE(0,"bes1306 chg 0.5c.\n");
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg0, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg0.pin, HAL_GPIO_DIR_IN, 0);
#endif
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg1, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg1.pin, HAL_GPIO_DIR_IN, 0);
    } else if (charge_params->current < 65) {
        TRACE(0,"bes1306 chg 1.1c.\n");
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg0, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg0.pin, HAL_GPIO_DIR_IN, 0);
#endif
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg1, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg1.pin, HAL_GPIO_DIR_OUT, 0);
    } else {
        TRACE(0,"bes1306 chg 2c.\n");
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg1, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg1.pin, HAL_GPIO_DIR_OUT, 0);
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_charge_cfg0, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_charge_cfg0.pin, HAL_GPIO_DIR_OUT, 0);
#endif
    }
    return 0;
}

static uint32_t bes1306p_chg_get_status(CHARGER_STATUS_T *charger_status)
{
    unsigned char value = 0;
    enum PMU_CHARGER_STATUS_T vbus;

    value = hal_gpio_pin_get_val(HAL_IOMUX_PIN_LED2);
    charger_status->plug_inout = value ? CHARGER_PLUGIN : CHARGER_PLUGOUT;

    vbus = pmu_charger_get_status();
    charger_status->power_status = (vbus == PMU_CHARGER_PLUGIN) ? CHARGER_POWER_GOOD : CHARGER_POWER_FAIL;

    value = hal_gpio_pin_get_val(HAL_IOMUX_PIN_P2_1);
    if (charger_status->power_status == CHARGER_POWER_GOOD) {
        charger_status->charge_status = value ? CHARGE_DISCHARGE : CHARGE_CHARGING;
    } else {
        charger_status->charge_status = CHARGE_DISCHARGE;
    }

    return 0;
}

static uint32_t bes1306p_sm_ShipModeEnter(void)
{
    if (gpio_shipmode_cfg.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_shipmode_cfg, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_shipmode_cfg.pin, HAL_GPIO_DIR_OUT, 1);
    }
    return 0;
}

CHARGER_OPERATE_T charger_opt = {
    .init = bes1306p_chg_init,
    .get_charge_params = NULL,
    .set_charge_params = bes1306p_chg_set_params,
    .get_state = bes1306p_chg_get_status,
    .enter_shipmode = bes1306p_sm_ShipModeEnter,
    .feed_wtd = NULL,
    .pass_through = NULL,
};


