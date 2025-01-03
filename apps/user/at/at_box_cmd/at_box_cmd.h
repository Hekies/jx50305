#ifndef __AT_BOX_CMD_H__
#define __AT_BOX_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    AT_BOX_BLE_NULL = -1,
    AT_BOX_BLE_CLOSE = 0,
    AT_BOX_BLE_OPEN = 1,
} AT_BOX_BLE_MODE_T;

factory_at_function_handle_with_param at_box_cmd_handle_check(const uint8_t *buf);

#ifdef __cplusplus
}
#endif




#endif

