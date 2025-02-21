#ifndef __GPIO_CONFIG_H__
#define __GPIO_CONFIG_H__

#include "hal_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef PRODUCT_PM136
enum USER_GPIO_IRQ_POLARITY_T{
    USER_GPIO_IRQ_POLARITY_LOW_FALLING = HAL_GPIO_IRQ_POLARITY_LOW_FALLING,
    USER_GPIO_IRQ_POLARITY_HIGH_RISING = HAL_GPIO_IRQ_POLARITY_HIGH_RISING,
};
#endif

uint32_t i2c_reset(void);

typedef void (*gpio_irq_callback_t)(void);
void gpio_charger_irq_int(gpio_irq_callback_t charger_irq_handler);
uint8_t get_vbus_status(void);
uint8_t get_side_with_gpio(void);
void gpio_ntc_pwr_set(uint8_t put_out);

#ifdef PRODUCT_PM136
void gsensor_i2c_init(void);
void gsensor_irq_init(void);
void gsensor_irq_set(gpio_irq_callback_t gpio_irq_handler, enum USER_GPIO_IRQ_POLARITY_T polarity);
#endif

#ifdef __cplusplus
}
#endif

#endif


