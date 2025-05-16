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
#include <stdint.h>
#include "string.h"
#include "app_at.h"
#include "at_box_cmd.h"
#include "ux_main.h"

static void app_at_cmd_boxble(uint8_t *buf, uint8_t len);
static void app_at_cmd_direction(uint8_t *buf, uint8_t len);
static void app_at_cmd_inbox(uint8_t *buf, uint8_t len);

const factory_at_handle_t_p factory_at_box_cmd_handle_p[]=
{
#ifndef PRODUCT_BO1165  
    {"BOXBLE",                      app_at_cmd_boxble},
    {"DIRECTION",                   app_at_cmd_direction},
    {"INBOX",                       app_at_cmd_inbox},
#else /*SANUO*/
    {"^BOXBLE",                      app_at_cmd_boxble},
    {"^DIRECTION",                   app_at_cmd_direction},
    {"^INBOX",                       app_at_cmd_inbox},
#endif
};

factory_at_function_handle_with_param at_box_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_box_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_at_box_cmd_handle_p[i].string, strlen(factory_at_box_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_box_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_at_box_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

/*
AT指令：NT^BOXBLE
*/
static void app_at_cmd_boxble(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        switch(mode) {
            case AT_BOX_BLE_CLOSE:

                break;
            case AT_BOX_BLE_OPEN:

                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
    }
    else
    {
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^DIRECTION
*/
static void app_at_cmd_direction(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        if(app_at_cmp((char *)buf, "B", strlen((char *)buf)))
        {

        }
        else if(app_at_cmp((char *)buf, "L", strlen((char *)buf)))
        {

        }
        else if(app_at_cmp((char *)buf, "R", strlen((char *)buf)))
        {

        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^INBOX
*/
static void app_at_cmd_inbox(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(!ux_get_ear_inbox_local_state() && !ux_get_ear_inbox_peer_state())
        {
            app_at_read_cmd_int_reply("^INBOX", 0, AT_CMD_REPLY_OK);
        }
        else if(ux_get_ear_inbox_local_state() && !ux_get_ear_inbox_peer_state())
        {
            if(ux_get_ear_side() == UX_EAR_SIDE_LEFT)
            {
                app_at_read_cmd_int_reply("^INBOX", 1, AT_CMD_REPLY_OK);
            }
            else if(ux_get_ear_side() == UX_EAR_SIDE_RIGHT)
            {
                app_at_read_cmd_int_reply("^INBOX", 2, AT_CMD_REPLY_OK);
            }
        }  
        else if(!ux_get_ear_inbox_local_state() && ux_get_ear_inbox_peer_state())
        {
            if(ux_get_ear_side() == UX_EAR_SIDE_RIGHT)
            {
                app_at_read_cmd_int_reply("^INBOX", 1, AT_CMD_REPLY_OK);
            }
            else if(ux_get_ear_side() == UX_EAR_SIDE_LEFT)
            {
                app_at_read_cmd_int_reply("^INBOX", 2, AT_CMD_REPLY_OK);
            }
        } 
        else if(ux_get_ear_inbox_local_state() && ux_get_ear_inbox_peer_state())
        {
            app_at_read_cmd_int_reply("^INBOX", 3, AT_CMD_REPLY_OK);
        } 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        AT_TRACE(0, "%s error", __func__);
    }
}
