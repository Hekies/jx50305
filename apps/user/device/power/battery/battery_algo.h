#ifndef __BATTERY_ALGORITHM_H__
#define __BATTERY_ALGORITHM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "stdint.h"
#include "hal_trace.h"
#include "charge.h"

#define BATTERTY_TEMPERATURE_N20    (-20)
#define BATTERTY_TEMPERATURE_N5     (-5)
#define BATTERTY_TEMPERATURE_5      (5)
#define BATTERTY_TEMPERATURE_15     (15)
#define BATTERTY_TEMPERATURE_60     (60)

#define BATTERY_SOC_STEP       20
#define BATTERY_SOC_PERCENT    100

#define BATTERY_VOLT_TABLE_SIZE    102
#define BATTERY_SOC_COEFF    1000
#define BATTERY_SOC_MAX_STEP    1000
#define BATTERY_FULL_SOC    100
#define BATTERY_MIN_SOC    1

#define BATTERY_SOC_MIN    1000
#define BATTERY_SOC_MAX    100999

#define BATTERY_HOUR_TO_S    3600

#define BATTERY_RESISTANCE_TEMP_ENUM    3
#define BATTERY_RESISTANCE_TABLE_SIZE    (BATTERY_RESISTANCE_TEMP_ENUM * 2)
#define BATTERY_RESISTANCE_COEFF    1000
#define BATTERY_DISCHARGE_RESISTANCE_SIZE    21
#define BATTERY_DISCHARGE_RESISTANCE_TABLE_SIZE    (BATTERY_RESISTANCE_TEMP_ENUM * 22)

#define BATTERY_DSOC_FILTER_COEFF    (0.75)

#define BATTERY_SELF_CALIB_LEVEL_LIMIT  20 

#define BATTERY_FULL_VOLT_LOWER_LIMIT    4360    // mv

struct BATTERY_DATA {
    uint16_t full_volt;    // mv
    uint16_t capacity;    // mAh
    int32_t avg_res_table[BATTERY_RESISTANCE_TABLE_SIZE];    // mΩ
    int32_t discharge_res_table[BATTERY_DISCHARGE_RESISTANCE_TABLE_SIZE];    // mΩ
    int16_t ocv_table[];
};

typedef struct BATTERY_BASP {
    uint16_t cycle;
    uint16_t volt_reduce;
    float current_coeff;
    float soc_coeff;
} BATTERY_BASP_T;

typedef struct {
    uint16_t voltage;
    int16_t temperature;
    uint8_t dsoc;    // display soc Unit: %
    uint8_t soc;    // Unit: %
    uint16_t cycle;    // Unit: %
} BATTERY_MEASURE_DATA_T;

typedef enum {
    BATTERY_LOW,
    BATTERY_FULL,
} BATTERY_UPDATE_TYPE;

const struct BATTERY_DATA *battery_get_data(void);

const uint16_t *battery_get_soc_to_time_2c_array();

const uint16_t *battery_get_soc_to_time_05c_array();

void battery_algo_init(void);

void battery_get_measure_data(BATTERY_MEASURE_DATA_T *data, CHARGE_STATUS_T chargeState);

void battery_sync_voltage_soc(BATTERY_MEASURE_DATA_T *data);

void battery_update_soc(BATTERY_UPDATE_TYPE type, BATTERY_MEASURE_DATA_T *data);

#if (defined PRODUCT_PM136) || (defined PRODUCT_BO1165)
void ux_set_charge_full_state(bool state);
bool ux_get_charge_full_state(void);
uint8_t ux_get_charge_full_soc(void);
#endif

#ifdef __cplusplus
}
#endif

#endif

