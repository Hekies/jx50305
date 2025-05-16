#include <stdio.h>
#include <string.h>
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "hal_i2c.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "math.h"
#include "cmsis_os.h"
#include "hal_gpadc.h"
#include "system.h"
#include "gpio_config.h"
#include "pmu.h"

void gpio_charger_irq_int(gpio_irq_callback_t gpio_irq_handler)
{
	static const struct HAL_IOMUX_PIN_FUNCTION_MAP hal_gpio_cfg[] = {
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

	struct HAL_GPIO_IRQ_CFG_T gpiocfg;
    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = false;
    gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
    gpiocfg.irq_handler = (HAL_GPIO_PIN_IRQ_HANDLER)gpio_irq_handler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;

    hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)hal_gpio_cfg[0].pin, &gpiocfg);
}

struct HAL_IOMUX_PIN_FUNCTION_MAP ldo_gpio_cfg = {
    HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};

const struct HAL_IOMUX_PIN_FUNCTION_MAP scl_gpio_cfg = {
    HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};

const struct HAL_IOMUX_PIN_FUNCTION_MAP sda_gpio_cfg = {
    HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};

#ifdef PRODUCT_PM136

struct GPIO_I2C_INFO_T {
    enum HAL_I2C_ID_T i2c_id;
    struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_scl;
    struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_sda;
};

static const struct GPIO_I2C_INFO_T gpio_i2c[] = {
    [0] = {
        .i2c_id = HAL_I2C_ID_0,
        .gpio_scl = {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        .gpio_sda = {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    },
    [1] = {
        .i2c_id = HAL_I2C_ID_4,
        .gpio_scl = {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        .gpio_sda = {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    }
};

void i2c_init(void)
{
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_i2c[0].gpio_scl, 1);
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gpio_i2c[0].gpio_sda, 1);

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_i2c[0].gpio_scl.pin, HAL_GPIO_DIR_OUT, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gpio_i2c[0].gpio_sda.pin, HAL_GPIO_DIR_OUT, 1);
    osDelay(5);
}

uint32_t i2c_get_id(void)
{
    return (uint32_t)gpio_i2c[0].i2c_id;
}

void gsensor_i2c_init(void)
{
    TRACE(0,"i2c_init");
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&scl_gpio_cfg, 1);
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&sda_gpio_cfg, 1);

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)scl_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)sda_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 1);

    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&ldo_gpio_cfg, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)ldo_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 1);
    i2c_init();
}

const struct HAL_IOMUX_PIN_FUNCTION_MAP gsensor_irq_gpio_cfg = {
    HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL
};

void gsensor_irq_init(void)
{
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&gsensor_irq_gpio_cfg, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)gsensor_irq_gpio_cfg.pin, HAL_GPIO_DIR_IN, 1);
}

void gsensor_irq_set(gpio_irq_callback_t gpio_irq_handler, enum USER_GPIO_IRQ_POLARITY_T polarity)
{
    struct HAL_GPIO_IRQ_CFG_T gpiocfg;
    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = true;
    if (polarity == USER_GPIO_IRQ_POLARITY_LOW_FALLING) {
        gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
    } else if (polarity == USER_GPIO_IRQ_POLARITY_HIGH_RISING) {
        gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    }
    gpiocfg.irq_handler = (HAL_GPIO_PIN_IRQ_HANDLER)gpio_irq_handler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;

    hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)gsensor_irq_gpio_cfg.pin, &gpiocfg);
}

#endif

uint32_t i2c_reset(void)
{
	uint32_t ret = 0;
	
    TRACE(0,"i2c_rest");
    for(int i = 0; i < 10; i++)
    {
        if (scl_gpio_cfg.pin != HAL_IOMUX_PIN_NUM)
        {
            ret |= hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&scl_gpio_cfg, 1);
            hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)scl_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 1);
        }

        if (sda_gpio_cfg.pin != HAL_IOMUX_PIN_NUM)
        {
            ret |= hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&sda_gpio_cfg, 1);
            hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)sda_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 1);
        }
        
        osDelay(1);
        if (scl_gpio_cfg.pin != HAL_IOMUX_PIN_NUM)
        {
            ret |= hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&scl_gpio_cfg, 1);
            hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)scl_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 0);
        }

        if (sda_gpio_cfg.pin != HAL_IOMUX_PIN_NUM)
        {
            ret |= hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&sda_gpio_cfg, 1);
            hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)sda_gpio_cfg.pin, HAL_GPIO_DIR_OUT, 0);
        }
        osDelay(1);
    }
    return ret;
}

uint8_t get_side_with_gpio(void)
{
    uint8_t ret = 0;
    struct HAL_IOMUX_PIN_FUNCTION_MAP app_left_right_recog = {
        HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
    };
    if (app_left_right_recog.pin != HAL_IOMUX_PIN_NUM) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_left_right_recog, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_left_right_recog.pin, HAL_GPIO_DIR_IN, 1);
    }


    if (hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)app_left_right_recog.pin)) {
		ret = true;
    } else {
		ret = false;
    }

    app_left_right_recog.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_left_right_recog, 1);
    return ret;
}

void gpio_ntc_pwr_set(uint8_t put_out)
{
    const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ntc_pwr_cfg = {
        HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
    };
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_battery_ntc_pwr_cfg, 1);
    if (put_out) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_battery_ntc_pwr_cfg.pin, HAL_GPIO_DIR_OUT, 1);
    } else {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_battery_ntc_pwr_cfg.pin, HAL_GPIO_DIR_OUT, 0);
    }
    
}
/**********************ADC**************************/

void adc_capture_start(enum HAL_GPADC_CHAN_T channel, enum HAL_GPADC_ATP_T atp, HAL_GPADC_EVENT_CB_T cb)
{
    hal_gpadc_open(channel, atp, cb);
}

uint8_t get_vbus_status(void)
{
    if(pmu_charger_get_status() == PMU_CHARGER_PLUGIN) {
        return true;
    } else {
        return false;
    }
}

