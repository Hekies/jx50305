#ifndef __AT_POWER_CMD_H__
#define __AT_POWER_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

factory_at_function_handle_with_param at_power_cmd_handle_check(const uint8_t *buf);

typedef enum
{
    AT_POWER_NULL = -1,
    AT_POWER_CALIB = 1,
} AT_POWER_MODE_T;

typedef enum
{
    AT_POWER_TCHRENABLE_NULL = -1,
    AT_POWER_TCHRENABLE_CLOSE = 0,
    AT_POWER_TCHRENABLE_OPEN = 1,
} AT_POWER_TCHRENABLE_MODE_T;

typedef enum
{
    AT_POWER_POWERSIMULATE_NULL = -1,
    AT_POWER_POWERSIMULATE_CLOSE = 0,
    AT_POWER_POWERSIMULATE_OPEN = 1,
} AT_POWER_POWERSIMULATE_MODE_T;

typedef enum
{
    AT_CURRENT_NULL = -1,
    AT_CURRENT_AUTO = 0,
    AT_CURRENT_LOW = 1,
    AT_CURRENT_HIGH = 2,
} AT_CURRENT_MODE_T;

#ifdef __cplusplus
}
#endif




#endif

