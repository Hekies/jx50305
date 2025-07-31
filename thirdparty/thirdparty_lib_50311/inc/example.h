#ifndef EXAMPLE_H
#define EXAMPLE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>


enum{
    DOLBY_MODE_DEFAULT = 0,
    DOLBY_MODE_NATUAL,
    DOLBY_MODE_MOVIE,

    DOLBY_MODE_MAX
};

typedef enum
{
    DOLBY_DISABLE = 0,
    DOLBY_ENABLE,
} DOLBY_STATE_t;

void dolby_audio_init(uint32_t sample_rate);
//void dolby_lwh_onoff(uint8_t sta);
void dolby_audio_alog_process(uint8_t* buf, uint32_t len);
void dolby_mode_set(uint8_t mode);
//void dolby_audio_free(void);
void dolby_lwh_init(void);
void dolby_audio_deinit(void);
bool audio_get_dolby_init_state(void);

void app_set_dolby_lwh_state(DOLBY_STATE_t state);
DOLBY_STATE_t app_get_dolby_lwh_state(void);
#if defined(SDK_WITH_USER_PROGRAM) && (defined(PRODUCT_PM136) || defined(PRODUCT_BO1165))
void example_set_dolby_mode_cfg(uint8_t mode);
void user_set_dolby_device(bool support);
#endif

#ifdef __cplusplus
}
#endif

#endif