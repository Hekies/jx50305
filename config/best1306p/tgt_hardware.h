/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __TGT_HARDWARE__
#define __TGT_HARDWARE__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_key.h"
#include "hal_aud.h"

#ifdef PRODUCT_BO1165
#define HW_EQ_CFG_NUM (20) // 无论app传多少段，协议层都会补齐20段下发
typedef enum {
    HW_EQ_DEFAULT_MODE = 0,
    HW_EQ_BASS_BOOST_MODE,
    HW_EQ_BASS_IS_ATTENUATED_MODE,
    HW_EQ_ELECTRONIC_MODE,
    HW_EQ_POP_MODE,
    HW_EQ_CLASSICAL_MODE,
    HW_EQ_ROCK_MODE,
    HW_EQ_BALLAD_MODE,
    HW_EQ_TREBLE_BOOST_MODE,
    HW_EQ_CUSTOM_MODE,
} AUDIO_HW_EQ_MODE;
#endif

//config hwardware codec iir.
#ifndef PRODUCT_BO1165
#if defined(PRODUCT_PM136)
#define EQ_HW_DAC_IIR_LIST_NUM              3
#else
#define EQ_HW_DAC_IIR_LIST_NUM              2
#endif
#else
#define EQ_HW_DAC_IIR_LIST_NUM              10
#endif
#define EQ_HW_ADC_IIR_LIST_NUM              1
#define EQ_HW_IIR_LIST_NUM                  1
#ifdef SDK_WITH_USER_PROGRAM
#define EQ_SW_IIR_LIST_NUM                  (12)
#define EQ_SW_IIR_LIST_APP_CUSTOM_NUM       (12)
#else
#define EQ_SW_IIR_LIST_NUM                  1
#endif
#define EQ_HW_FIR_LIST_NUM                  3

#ifdef __TENCENT_VOICE__
extern const char *BT_FIRMWARE_VERSION;
#endif

//pwl
#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
#define CFG_HW_PWL_NUM (0)
#else
#define CFG_HW_PWL_NUM (0)
#endif

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_pinmux_pwl[CFG_HW_PWL_NUM];
#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_ibrt_indication_pinmux_pwl[3];
#endif

#ifdef __KNOWLES
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_pinmux_uart[2];
#endif

//adckey define
#define CFG_HW_ADCKEY_NUMBER 0
#define CFG_HW_ADCKEY_BASE 0
#define CFG_HW_ADCKEY_ADC_MAXVOLT 1000
#define CFG_HW_ADCKEY_ADC_MINVOLT 0
#define CFG_HW_ADCKEY_ADC_KEYVOLT_BASE 130
extern const uint16_t CFG_HW_ADCKEY_MAP_TABLE[CFG_HW_ADCKEY_NUMBER];

#define BTA_AV_CO_SBC_MAX_BITPOOL  39
#define MAX_AAC_BITRATE (256*1024)

//gpiokey define
#ifdef IS_MULTI_AI_ENABLED
#define CFG_HW_GPIOKEY_NUM (3)
#elif BES_AUDIO_DEV_Main_Board_9v0
#define CFG_HW_GPIOKEY_NUM (6)
#else
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
#ifdef PRODUCT_PM136
#define CFG_HW_GPIOKEY_NUM (1)
#else
#define CFG_HW_GPIOKEY_NUM (0)
#endif
#else
#define CFG_HW_GPIOKEY_NUM (3)
#endif /* PRODUCT_PM136 */
#endif

extern const struct HAL_KEY_GPIOKEY_CFG_T cfg_hw_gpio_key_cfg[CFG_HW_GPIOKEY_NUM];

// Notes: the real CFG_ADC_DC_CALIB_CH_NUM need be equal to the real calibrate mic number!!!
#define CFG_ADC_DC_CALIB_MIC_DEV           (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#define CFG_ADC_DC_CALIB_CH_NUM            (AUD_CHANNEL_NUM_2)

// ANC function key
#define ANC_FUNCTION_KEY                    HAL_KEY_CODE_PWR

// ANC coefficient curve number
#ifdef VOICE_ASSIST_ADA_IIR
#define ANC_COEF_NUM                        (2)
#else
#define ANC_COEF_NUM                        (1)
#endif

#define PSAP_COEF_LIST_NUM                  (1)

#define HWLIMITER_PARA_LIST_NUM             (1)
//#define ANC_TALK_THROUGH

#ifdef ANC_TALK_THROUGH
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM + 1)
#else
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM)
#endif

//tws ff_l:ch0 fb_l:ch1 , stereo ff_l:ch0 ff_r:ch1
#define ANC_FF_MIC_CH_L                     AUD_CHANNEL_MAP_CH0
#define ANC_FF_MIC_CH_R                     0
#define ANC_FB_MIC_CH_L                     AUD_CHANNEL_MAP_CH1
#define ANC_FB_MIC_CH_R                     0

/**
 * NOTE:
 *  1. TT can work with FF, which means two FF channels.
 *  2. PSAP use TT channel, which means PSAP can not work with TT
 **/
#define ANC_TT_MIC_CH_L                     AUD_CHANNEL_MAP_CH2
#define ANC_TT_MIC_CH_R                     0

#define ANC_TALK_MIC_CH_L                   AUD_CHANNEL_MAP_CH0
#define ANC_TALK_MIC_CH_R                   0

#define ANC_REF_MIC_CH_L                    AUD_CHANNEL_MAP_ECMIC_CH0
#define ANC_REF_MIC_CH_R                    0

#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC2)

// audio codec
#if defined(SDK_WITH_USER_PROGRAM)
#define CFG_HW_AUD_INPUT_PATH_NUM           (8)
#else
#define CFG_HW_AUD_INPUT_PATH_NUM           (6)
#endif
extern const struct AUD_IO_PATH_CFG_T cfg_audio_input_path_cfg[CFG_HW_AUD_INPUT_PATH_NUM];

//tws&stereo select : tws use ch0 , stereo use ch0|ch1
#if defined(FREEMAN_ENABLED_STERO)
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#ifdef SDK_WITH_USER_PROGRAM
#ifndef PRODUCT_BO1165
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 )
#endif /*SANUO*/
#else /*n SDK_WITH_USER_PROGRAM*/
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 )
#endif /*SDK_WITH_USER_PROGRAM*/
#endif

#define CFG_HW_AUD_SIDETONE_MIC_DEV         (AUD_CHANNEL_MAP_CH0)
#define CFG_HW_AUD_SIDETONE_GAIN_DBVAL      (-20)

//bt config
extern const char *BT_LOCAL_NAME;
extern const char *BLE_DEFAULT_NAME;
#ifdef SDK_WITH_USER_PROGRAM
extern const char *BT_USER_NAME;
extern const char *BLE_USER_NAME;
#endif
extern uint8_t ble_global_addr[6];
extern uint8_t bt_global_addr[6];

#ifdef PRODUCT_PM136
#define CODEC_SADC_VOL (1)
#else
#define CODEC_SADC_VOL (12)
#endif

extern const struct CODEC_DAC_VOL_T codec_dac_vol[TGT_VOLUME_LEVEL_QTY];
extern const struct CODEC_DAC_VOL_T codec_dac_a2dp_vol[TGT_VOLUME_LEVEL_QTY];
extern const struct CODEC_DAC_VOL_T codec_dac_hfp_vol[TGT_VOLUME_LEVEL_QTY];

#define CFG_AUD_EQ_IIR_NUM_BANDS (4)

//battery info
#ifdef SDK_WITH_USER_PROGRAM
#define APP_BATTERY_MIN_MV (2800)
#define APP_BATTERY_PD_MV   (2800)
#define APP_BATTERY_MAX_MV (4500)
#else
#define APP_BATTERY_MIN_MV (3200)
#define APP_BATTERY_PD_MV   (3100)

#define APP_BATTERY_MAX_MV (4200)
#endif

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_enable_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_detecter_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_indicator_cfg;

#ifdef SDK_WITH_USER_PROGRAM
typedef struct
{
    bool repeat_event_no_keep_voice_assist;

#ifdef CYWEE_ALGO
    int cywee_security_state;
#endif
} APP_COMMON_VALUE;

extern APP_COMMON_VALUE user_best_ibrt_struct;
#endif
#ifdef __cplusplus
}
#endif

#endif
