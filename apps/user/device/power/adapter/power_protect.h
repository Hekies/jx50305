/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __POWER_PROTECT_H__
#define __POWER_PROTECT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "plat_types.h"

// 正常值区间是闭区间[]
// over volt protect
#define POWER_OVP_TRIGGER             (4500) // mv
#define POWER_OVP_TRIGGER_TIMEOUT     (15000) // ms
#define POWER_OVP_RECOVER             (4400) // mv
#define POWER_OVP_RECOVER_DURATION    (25000) // ms

// low volt protect
#define POWER_UVP_TRIGGER             (3100) // mv
#define POWER_UVP_TRIGGER_TIMEOUT     (10000) // ms
#define POWER_UVP_RECOVER             (3200) // mv
#define POWER_UVP_RECOVER_DURATION    (25000) // ms

// over temperature charge threshold
#ifdef PRODUCT_PM136
#define POWER_OTC_TRIGGER             (46) // ℃
#else
#define POWER_OTC_TRIGGER             (45) // ℃
#endif
#define POWER_OTC_TRIGGER_TIMEOUT     (5000) // ms
#define POWER_OTC_RECOVER             (43) // mv
#define POWER_OTC_RECOVER_DURATION    (10000) // ms

// low temperature charge threshold
#ifdef PRODUCT_PM136
#define POWER_UTC_TRIGGER             (-2) // ℃
#else
#define POWER_UTC_TRIGGER             (-8) // ℃
#endif
#define POWER_UTC_TRIGGER_TIMEOUT     (5000) // ms
#define POWER_UTC_RECOVER             (0) // ℃
#define POWER_UTC_RECOVER_DURATION    (10000) // ms

// over temperature protect
#ifdef PRODUCT_PM136
#define POWER_OTP_TRIGGER             (60) // ℃
#else
#define POWER_OTP_TRIGGER             (55) // ℃
#endif
#define POWER_OTP_TRIGGER_TIMEOUT     (5000) // ms
#define POWER_OTP_RECOVER             (58) // ℃
#define POWER_OTP_RECOVER_DURATION    (30000) // ms

// low temperature protect
#ifdef PRODUCT_PM136
#define POWER_UTP_TRIGGER             (-2) // ℃
#else
#define POWER_UTP_TRIGGER             (-10) // ℃
#endif
#define POWER_UTP_TRIGGER_TIMEOUT     (10000) // ms
#define POWER_UTP_RECOVER             (0) // ℃
#define POWER_UTP_RECOVER_DURATION    (30000) // ms

typedef enum {
    POWER_OVP = 0,
    POWER_UVP,
    POWER_OTC,
    POWER_UTC,
    POWER_OTP,
    POWER_UTP,
    POWER_PROTECT_MAX,
} POWER_PROTECT_TYPE_T;

typedef enum {
    POWER_PROTECT_INACTIVE = 0,
    POWER_PROTECT_ACTIVE,
} POWER_PROTECT_ACTIVE_T;

typedef union {
    uint8_t all;
    struct {
        uint8_t ovp : 1;
        uint8_t uvp : 1;
        uint8_t otc : 1;
        uint8_t utc : 1;
        uint8_t otp : 1;
        uint8_t utp : 1;
        uint8_t reserve : 2;
    };
} POWER_PROTECT_T;

typedef enum {
    POWER_PROTECT_NORMOL = 0,
    POWER_PROTECT_TRIGGER,
    POWER_PROTECT_PROTECT,
    POWER_PROTECT_RECOVER
} POWER_PROTECT_STATUS_T;

typedef struct {
    bool dirction;    // true:upper limit, false:lower limit
    int32_t trigger;
    uint16_t timeout;
    int32_t recover;
    uint32_t duration;
} POWER_PROTECT_CFG_T;

typedef struct {
    POWER_PROTECT_STATUS_T status;
    uint32_t time;
} POWER_PROTECT_DETECT_T;

POWER_PROTECT_ACTIVE_T power_protect_detct(POWER_PROTECT_TYPE_T type, int32_t value);

void power_protect_charging_init(void);

void power_protect_discharge_init(void);

#ifdef __cplusplus
}
#endif
#endif
