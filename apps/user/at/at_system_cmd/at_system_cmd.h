#ifndef __AT_SYSTEM_CMD_H__
#define __AT_SYSTEM_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    AT_TMODE_NULL = -1,
    AT_TMODE_REBOOT = 3,
    AT_TMODE_POWEROFF = 4,
    AT_TMODE_SHIPPING = 7,
    AT_TMODE_STANDBY = 8,
} AT_TMODE_T;

factory_at_function_handle_with_param at_system_cmd_handle_check(const uint8_t *buf);

#ifdef __cplusplus
}
#endif




#endif

