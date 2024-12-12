/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __BT_SERVICE_H__
#define __BT_SERVICE_H__

/*****************************header include********************************/
#include <stdint.h>

/*********************external declaration*************************/

/**********************private function declaration*************************/

/************************private macro defination***************************/
typedef enum
{
    // No error
    BT_SVC_ERROR_NO = 0,
    // State error
    BT_SVC_ERROR_STATE,
    // Parameter invalid
    BT_SVC_ERROR_PARAM_INVALID,
    // Operation prohibition
    BT_SVC_ERROR_OPER_PRO,
    // Insufficient resources
    BT_SVC_ERROR_INS_RESOURCES,
    // Role error
    BT_SVC_ERROR_ROLE,
} BT_SVC_ERROR_CODE_E;

/************************private variable defination************************/

void bt_svc_base_init(void);

void bt_svc_base_deinit(void);

#endif