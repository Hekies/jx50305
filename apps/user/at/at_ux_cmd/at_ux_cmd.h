#ifndef __AT_UX_CMD_H__
#define __AT_UX_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    AT_FTYRESET_NULL = -1,
    AT_FTYRESET_CLEAR_ALL_RECORD_ENTER_SHIPPING = 4,
    AT_FTYRESET_CLEAR_AG_RECORD = 5,
} AT_FTYRESET_MODE_T;

typedef enum
{
    AT_CLEARANCE_MODE_NULL = -1,
    AT_CLEARANCE_MODE_WEAR = 1,
    AT_CLEARANCE_MODE_TOUCH = 2,
} AT_CLEARANCE_MODE_T;

typedef enum
{
    AT_KEY_CLICK_MODE_NULL = -1,
    AT_KEY_CLICK_MODE = 1,
    AT_KEY_DOUBLECLICK_MODE = 2,
    AT_KEY_TRIPLECLICK_MODE = 3,
    AT_KEY_LONGPRESS_MODE = 4,
} AT_KEY_CLICK_MODE_T;

typedef enum
{
    AT_CMD_CTR_BOX_MODE_NULL = -1,
    AT_CMD_CTR_BOX_MODE_DISENABLE = 0,
    AT_CMD_CTR_BOX_MODE_ENABLE = 1,
} AT_CMD_CTR_BOX_MODE_T;

factory_at_function_handle_with_param at_ux_cmd_handle_check(const uint8_t *buf);

#ifdef __cplusplus
}
#endif




#endif

