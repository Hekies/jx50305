#ifndef __AT_AUDIO_CMD_H__
#define __AT_AUDIO_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AT_ENC_NULL = -1,
    AT_ENC_OPEN = 0,
    AT_ENC_OFF = 1,
} AT_ENC_MODE_T;

typedef enum
{
    AT_MIC_NULL = -1,
    AT_MIC_TALK = 1,
    AT_MIC_FF = 2,
    AT_MIC_FB = 3,
    AT_MIC_NORMAL = 4,
} AT_MIC_MODE_T;

typedef enum
{
    AT_ANC_NULL = -1,
    AT_ANC_OFF = 0,
    AT_ANC_OPEN = 1,
    AT_ANC_THROUGH = 2,
} AT_ANC_MODE_T;

typedef enum
{
    AT_ANC_STATUS_NULL = -1,
    AT_ANC_STATUS_OFF = 0,
    AT_ANC_STATUS_HIGH = 1,
    AT_ANC_STATUS_THROUGH = 2,
    AT_ANC_STATUS_MIDDLE = 3,
    AT_ANC_STATUS_LOW = 4,
} AT_ANC_STATUS_T;

typedef enum
{
    AT_AUDIO_MODE_NULL = -1,
    AT_AUDIO_MODE_VIRTUAL_BASS = 3,
    AT_AUDIO_MODE_DIRAC = 8,
} AT_AUDIO_MODE_T;

typedef enum
{
    AT_AUDIO_MODE_STATUS_NULL = -1,
    AT_AUDIO_MODE_STATUS_CLOSE = 1,
    AT_AUDIO_MODE_STATUS_OPEN = 2,
    AT_AUDIO_MODE_STATUS_QUERY = 3,
} AT_AUDIO_MODE_STATUS_T;

typedef enum
{
    AT_FIR_NULL = -1,
    AT_FIR_CLOSE = 0,
    AT_FIR_OPEN = 1,
} AT_FIR_MODE_T;

typedef enum
{
    AT_EQ_NULL = -1,
    AT_EQ_BALANCE = 0,
    AT_EQ_BYPASS = 9,
    AT_EQ_WRITE_CFG = 10,
    AT_EQ_READ_CFG = 11,
    AT_EQ_CFG_CLEAR = 12,
} AT_EQ_MODE_T;

typedef enum
{
    AT_LOOP_NULL = -1,
    AT_LOOP_OFF = 0,
    AT_LOOP_TALK = 1,
    AT_LOOP_FF = 2,
} AT_LOOP_MODE_T;

factory_at_function_handle_with_param at_audio_cmd_handle_check(const uint8_t *buf);

#ifdef __cplusplus
}
#endif




#endif

