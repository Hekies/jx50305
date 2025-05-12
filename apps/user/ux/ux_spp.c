/***************************************************************************
 *
 * Copyright 2023-2024 
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#include "stdio.h"
#include "ux_spp.h"
#include <string.h>
#include "spp.h"
#include "charge.h"
#include "device_adapter.h"
#include "ux_main.h"
#include "ux_spp_analysis.h"
#include "system.h"
#include "bt.h"
#include "user_debug.h"
#include "system_chip.h"
#include "user_audio.h"
#include "app_at.h"
#include "ux_box.h"

#define SPP_DEBUG_OPEN 1

#ifdef SPP_DEBUG_OPEN
#define SPP_TRACE(n, s, ...)      USER_TRACE(n, "[SPP]" s, ##__VA_ARGS__)
#else
#define SPP_TRACE(...)
#endif

static bool spp_cmd_handle(SPP_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    switch(receive_cmd.cmd) {
         case FACTORY_SPP_SET_TALK_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_TALK);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_SPP_SET_FF_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_FF);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_SPP_SET_FB_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_FB);
            *data = 0x7d;
            *len = 1;
            break;
        default:
            return false;
            break;
    }
    return true;
}

void ux_receive_from_spp(uint8_t *data, uint8_t lenth)
{
    AT_ERROE_CODE_T ret = app_at_cmd_receive(AT_SOURCE_PATH_SPP, data, lenth);
#ifdef BOX_V3_BASEUS  
    ux_receive_from_box(data,lenth);
#endif
    if(ret != AT_CMD_OK)
    {
        SPP_ANALYSIS_TYPE_T receive_spp;
        SPP_ANALYSIS_TYPE_T send_spp;
        uint8_t buf[20];
        uint8_t pdata[20];
        uint8_t len = 0;
        bool result = false; 

        receive_spp = ux_spp_data_decode_handle(data, lenth);
        send_spp.cmd = receive_spp.cmd;
        send_spp.side = (ux_get_ear_side() == UX_EAR_SIDE_LEFT) ? SIDE_LEFT : SIDE_RIGHT;
        send_spp.len = 0;
        send_spp.data = pdata;

        if (receive_spp.side != send_spp.side && receive_spp.side != SIDE_BOTH) {
            return;
        }
        
        SPP_TRACE(0, "[%s] 0x%x, 0x%x, 0x%x", __func__, receive_spp.cmd, receive_spp.side, receive_spp.len);
        USER_DUMP8("%02X ", data, lenth);
        if (receive_spp.side == 0 || receive_spp.cmd == 0) {
            return;
        }
        
        if (receive_spp.cmd >= FACTORY_SPP_CMD_START && receive_spp.cmd <= FACTORY_SPP_CMD_END) {
            result = spp_cmd_handle(receive_spp, send_spp.data, &send_spp.len);
        }

        if (result == false) {
            return;
        }
        ux_spp_data_code_handle(buf, &len, send_spp);
        send_msg_to_spp(buf, len);
    }
}

void ux_spp_init(void)
{
    SPP_OPERATE_T spp_op;
    spp_op.rx = ux_receive_from_spp;
    spp_init(spp_op);
}
