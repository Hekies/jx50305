#ifndef __AT_BT_CMD_H__
#define __AT_BT_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    AT_ATETESTMODE_NULL = -1,
    AT_ATETESTMODE_OFF = 0,
    AT_ATETESTMODE_ON = 1,
} AT_ATETESTMODE_T;

typedef enum
{
    AT_ADVSWITCH_NULL = -1,
    AT_ADVSWITCH_OFF = 0,
    AT_ADVSWITCH_ON = 1,
} AT_ADVSWITCH_T;

typedef enum
{
    AT_TBTENABLE_NULL = -1,
    AT_TBTENABLE_REBOOT = 0,
    AT_TBTENABLE_DUT = 1,
    AT_TBTENABLE_NO_DUT_TX = 2,
    AT_TBTENABLE_FREEMAN = 3,
} AT_TBTENABLE_MODE_T;

typedef enum
{
    AT_CALIB_NULL = -1,
    AT_SET_CALIB = 0,
    AT_SAVE_CALIB = 1,
} AT_CALIB_T;

typedef enum
{
    AT_BTCONNECT_NULL = -1,
    AT_BTCONNECT_RECONNECT = 1,
    AT_BTCONNECT_DISCONNECT = 2,
} AT_BTCONNECT_MODE_T;

factory_at_function_handle_with_param at_bt_cmd_handle_check(const uint8_t *buf);

#ifdef __cplusplus
}
#endif




#endif

