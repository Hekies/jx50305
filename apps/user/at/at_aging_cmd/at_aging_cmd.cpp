/***************************************************************************
 *
 * Copyright 2023-2024 liwei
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
#ifdef AGING_TEST
#include <stdint.h>
#include "string.h"
#include "app_at.h"
#include "at_aging_cmd.h"
#include "system.h"
#include "audio_anc.h"
#include "ux_tone.h"
#include "user_audio.h"
#include "system_chip.h"

static void app_at_cmd_agingtest(uint8_t *buf, uint8_t len);

const factory_at_handle_t_p factory_aging_ux_cmd_handle_p[]=
{
#ifndef PRODUCT_BO1165
    {"AGINGTEST",                      app_at_cmd_agingtest},
#else
    {"^AGINGTEST",                      app_at_cmd_agingtest},
#endif
};

factory_at_function_handle_with_param at_aging_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_aging_ux_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_aging_ux_cmd_handle_p[i].string, strlen(factory_aging_ux_cmd_handle_p[i].string))==0 &&
           strstr(factory_aging_ux_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_aging_ux_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

void at_loop_tone_play(uint32_t id, uint8_t device_id)
{
    ux_tone_at_loop_tone();
    user_timer_ctrl_start(1100, (uint32_t)at_loop_tone_play, 0, 0, 0);
}

/*
AT指令：NT^AGINGTEST
*/
static void app_at_cmd_agingtest(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    uint32_t index = 0;
    uint8_t value1[20] = {0};
    uint8_t value2[20] = {0};

    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        memset(&value1, 0x00, sizeof(value1));
        memset(&value2, 0x00, sizeof(value2));
        strcpy((char *)value1,app_at_atoi_special_char((char *)buf, ',', &index));
        strcpy((char *)value2,app_at_atoi_special_char((char *)buf, ',', &index));
        mode = app_at_atoi((char *)buf + index);
        AT_TRACE(1, "rx mode:%d", mode);
        AT_TRACE(1, "value1 buff:%s", value1);
        AT_TRACE(1, "value2 buff:%s", value2);
        
        if(app_at_cmp((char *)value1, "audio", strlen((char *)value1)))
        {
            if(app_at_cmp((char *)value2, "micandspk", strlen((char *)value2)))
            {
                audio_anc_factory_test(USER_ANC_MODE_STRONG);
                user_timer_ctrl_stop((uint32_t)at_loop_tone_play);
                user_timer_ctrl_start(1100, (uint32_t)at_loop_tone_play, 0, 0, 0);
                at_audio_status_ctrl(true);
                at_power_status_ctrl(true);
                AT_TRACE(1, "%s enter micandspk", __func__);
            }
            else if(app_at_cmp((char *)value2, "mic", strlen((char *)value2)))
            {
                audio_anc_factory_test(USER_ANC_MODE_STRONG);
                at_power_status_ctrl(true);
                AT_TRACE(1, "%s enter mic", __func__);
            }
            else if(app_at_cmp((char *)value2, "spk", strlen((char *)value2)))
            {
                user_timer_ctrl_stop((uint32_t)at_loop_tone_play);
                user_timer_ctrl_start(1100, (uint32_t)at_loop_tone_play, 0, 0, 0);
                at_audio_status_ctrl(true);
                at_power_status_ctrl(true);
                AT_TRACE(1, "%s enter spk", __func__);
            }
            else if(app_at_cmp((char *)value2, "stop", strlen((char *)value2)))
            {
                user_timer_ctrl_stop((uint32_t)at_loop_tone_play);
                audio_anc_factory_test(USER_ANC_MODE_OFF);
                at_audio_status_ctrl(false);
                at_power_status_ctrl(false);
                AT_TRACE(1, "%s enter stop", __func__);
            }
            else
            {
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
            }

        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#endif