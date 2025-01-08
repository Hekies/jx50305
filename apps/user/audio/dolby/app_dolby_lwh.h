#ifndef __APP_DOLBY_LWH_H__
#define __APP_DOLBY_LWH_H__

#include <stdbool.h>
#include <stdint.h>

#define INPUT_CHANNELS                (2u)
#define BLOCK_NUM                     (4u)
#define LWH_MAX_NUM_OUTPUT_CHANNELS   (2u)
#define SAMPLE_RATE                   (44100ul)
#define MAX_EXAMPLE_IO_CHANNELS       (LWH_MAX_NUM_OUTPUT_CHANNELS)

#define OUTPUT_MODE                   (LWH_OUTPUT_FORMAT_BINAURAL)
#define OUTPUT_CHANNELS               (2u)
#define SPEAKER_ANGLE                 (60)
#define REVERB_AMOUNT                 (10)
#define CENTER_REVERB_AMOUNT          (4)

typedef enum
{
    DOLBY_DISABLE = 0,         
    DOLBY_ENABLE,         
} DOLBY_STATE_t;

#ifdef __cplusplus
extern "C" {
#endif

void app_dolby_lwh_init(unsigned long sample_rate);
void app_dolby_algo_process(uint8_t *buf, uint32_t len);
void app_dolby_lwh_deinit(void);
void is_dolby_successed(void);
void app_set_dolby_lwh_state(DOLBY_STATE_t state);
DOLBY_STATE_t app_get_dolby_lwh_state(void);

#ifdef __cplusplus
    }
#endif

#endif

