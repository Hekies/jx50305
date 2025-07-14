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
#include "at_system_cmd.h"
#include "system_chip.h"
#include "system.h"
#include "ux_main.h"
#include "device_adapter.h"
#include "app_at_flash.h"
#include "app_user.h"
#ifdef CYWEE_ALGO
#include "cwm_port.h"
#endif

static void app_at_cmd_sn(uint8_t *buf, uint8_t len);
static void app_at_cmd_tmode(uint8_t *buf, uint8_t len);
static void app_at_cmd_version(uint8_t *buf, uint8_t len);
static void app_at_cmd_market(uint8_t *buf, uint8_t len);
static void app_at_cmd_earcolor(uint8_t *buf, uint8_t len);
static void app_at_cmd_earside(uint8_t *buf, uint8_t len);
static void app_at_cmd_btpowerontime(uint8_t *buf, uint8_t len);
static void app_at_cmd_faclog(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_BO1165
#ifdef CYWEE_ALGO
static void app_at_cmd_gsr(uint8_t *buf, uint8_t len);
#endif
static void app_at_cmd_sleep(uint8_t *buf, uint8_t len);
static void app_at_cmd_softrst(uint8_t *buf, uint8_t len);
static void app_at_cmd_poweroff(uint8_t *buf, uint8_t len);
static void app_at_cmd_ship(uint8_t *buf, uint8_t len);
#endif

const factory_at_handle_t_p factory_at_system_cmd_handle_p[]=
{
#ifdef PRODUCT_PM136
    {"SN",                          app_at_cmd_sn},
    {"TMODE",                       app_at_cmd_tmode},
    {"VERSION",                     app_at_cmd_version},
    {"MARKET",                      app_at_cmd_market},
    {"EARCOLOR",                    app_at_cmd_earcolor},
    {"EARSIDE",                     app_at_cmd_earside},
    {"BTPOWERONTIME",               app_at_cmd_btpowerontime},
    {"FACTORYLOG",                  app_at_cmd_faclog},
#else /*SANUO*/
    {"^SN",                          app_at_cmd_sn},
    {"^TMODE",                       app_at_cmd_tmode},
    {"^VERSION",                     app_at_cmd_version},
    {"^MARKET",                      app_at_cmd_market},
    {"^EARCOLOR",                    app_at_cmd_earcolor},
    {"^EARSIDE",                     app_at_cmd_earside},
    {"^BTPOWERONTIME",               app_at_cmd_btpowerontime},
    {"^FACTORYLOG",                  app_at_cmd_faclog},
#ifdef CYWEE_ALGO
    {"^GSENSOR",                     app_at_cmd_gsr},
    {"+B_GSENSOR",                     app_at_cmd_gsr},
#endif
    {"+B_TREST",                     app_at_cmd_sleep},
    {"+B_TSRST",                     app_at_cmd_softrst},
    {"+B_SHUTDN",                    app_at_cmd_poweroff},
    {"+B_SHIP",                      app_at_cmd_ship},
    {"+B_SN",                        app_at_cmd_sn},
    {"+B_VER",                       app_at_cmd_version},
    {"+B_COLOR",                    app_at_cmd_earcolor},
    {"+B_ZONE",                     app_at_cmd_market},
#endif
};

factory_at_function_handle_with_param at_system_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_system_cmd_handle_p); i++)
    {
#ifdef PRODUCT_BO1165
        if(!strncmp((char*)buf, factory_at_system_cmd_handle_p[i].string, strlen(factory_at_system_cmd_handle_p[i].string)))
#else
        if(strncmp((char*)buf, factory_at_system_cmd_handle_p[i].string, strlen(factory_at_system_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_system_cmd_handle_p[i].string, (char*)buf))
#endif
        {
            return factory_at_system_cmd_handle_p[i].function;
        }
    }
    return NULL;
}


#ifdef PRODUCT_BO1165

static void app_at_cmd_sn(uint8_t *buf, uint8_t len)
{
    char bsn_buff[SN_LENTH+1] = {0};
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
                APP_AT_CMD_RSP("\r\nOp no support\r\n");
            break;
        case AT_CMD_READ:{            
            at_sn_read_to_flash((uint8_t *)bsn_buff);
            AT_TRACE(1, "bsn_buff:%s", bsn_buff);
            APP_AT_CMD_RSP("\r\n%cbud:%s\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',bsn_buff);
        }
        break;
        case AT_CMD_WRITE:{
            at_sn_write_to_flash(buf);
            at_sn_read_to_flash((uint8_t *)bsn_buff);
            AT_TRACE(1, "bsn_buff:%s", bsn_buff);
            if(strcmp((char*)bsn_buff, (char*)buf))
                APP_AT_CMD_RSP("\r\n%cbud fail\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
            else
                APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}
#else
/*
AT指令：NT^SN
*/
static void app_at_cmd_sn(uint8_t *buf, uint8_t len)
{
#ifdef PRODUCT_PM136
    char bsn_buff[17] = {'0'};

    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        at_sn_read_to_flash((uint8_t *)bsn_buff);

        AT_TRACE(1, "bsn_buff:%s", bsn_buff);

        app_at_read_cmd_str_reply("^SN", (const char*)bsn_buff, AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        at_sn_write_to_flash(buf);

        at_sn_read_to_flash((uint8_t *)bsn_buff);
        AT_TRACE(1, "rx bsn_buff:%s", bsn_buff);

        if(strcmp((char*)bsn_buff, (char*)buf) == 0)
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
#else
    char bsn_buff[SN_LENTH+1] = {0};
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    u8 user = app_at_cmd_get_user();
    switch(app_at_cmd_get_write_read()){
        default:{
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{         
            if(user){
                at_sn_read_to_flash((uint8_t *)bsn_buff);
                AT_TRACE(1, "bsn_buff:%s", bsn_buff);
                APP_AT_CMD_RSP("\r\n%cbud:%s\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',bsn_buff);
                break;
            }            
            at_sn_read_to_flash((uint8_t *)bsn_buff);
            APP_AT_CMD_RSP("\r\n^SN:%s\r\nOK\r\n",bsn_buff);
        }
        break;
        case AT_CMD_WRITE:{
            at_sn_write_to_flash(buf);
            at_sn_read_to_flash((uint8_t *)bsn_buff);
            AT_TRACE(1, "bsn_buff:%s", bsn_buff);
            if(strcmp((char*)bsn_buff, (char*)buf)){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
            }
            else{
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
                else
                    APP_AT_CMD_RSP(AT_REPLY_OK);
            }
        }
        break;
    }
#endif
}
#endif
/*
AT指令：NT^TMODE
*/
static void app_at_cmd_tmode(uint8_t *buf, uint8_t len)
{
    int tmode = AT_TMODE_NULL;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_str_reply(NULL, NULL, AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
        app_at_cmd_set_reply_status(true);
        app_at_answer_cmd();

        tmode = app_at_atoi((char *)buf);
        switch(tmode) {
            case AT_TMODE_REBOOT:
                ux_power_reset(AT_CMD_RESET);
                break;
            case AT_TMODE_POWEROFF:
                ux_power_off(AT_CMD_POWER_OFF);
                break;
            case AT_TMODE_SHIPPING:
                power_cmd_tmode(POWER_ENTER_SHIPMODE);
                break;
            case AT_TMODE_STANDBY:

                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^VERSION
*/
static void app_at_cmd_version(uint8_t *buf, uint8_t len)
{
#ifdef PRODUCT_PM136
    uint8_t sw_version[4]={0};
    char hw_version[10]={0};
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        system_sw_version_get(sw_version);
        system_hw_version_get(hw_version);
        sprintf(app_at_get_tx_reply_data(), "\r\n^VERSION:INTS:%d.%d.%d%d\r\n \
        \r\n^VERSION:INTH:%s\r\n%s", sw_version[0], sw_version[1], sw_version[2], sw_version[3],hw_version, AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
#else
    u8 sw_version[4]={0};
    char hw_version[10]={0};
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    u8 user = app_at_cmd_get_user();
    switch(app_at_cmd_get_write_read()){
        default:
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                AT_TRACE(0, "%s error", __func__);
            break;
        case AT_CMD_READ:{
            system_sw_version_get(sw_version);
            system_hw_version_get(hw_version);
            if(user)
                APP_AT_CMD_RSP("\r\n%cbud:<soft>%d.%d.%d%d<pcb>%s\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                    sw_version[0], sw_version[1], sw_version[2], sw_version[3],hw_version);
            else
                APP_AT_CMD_RSP("\r\n^VERSION:INTS:%d.%d.%d%d\r\n\r\n^VERSION:INTH:%s\r\n%s", 
                    sw_version[0], sw_version[1], sw_version[2], sw_version[3],hw_version, AT_REPLY_OK);
        }
        break;
    }
#endif
}

/*
AT指令：NT^MARKET
*/
static void app_at_cmd_market(uint8_t *buf, uint8_t len)
{
#ifdef PRODUCT_PM136
    uint8_t mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        sprintf(app_at_get_tx_reply_data(), "^MARKET:%02X\r\n%s", at_market_region_read_to_flash(), AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        mode = app_at_atoi((char *)buf);
#ifndef PRODUCT_PM136
        at_market_region_write_to_flash(mode);
#endif
        if(mode == at_market_region_read_to_flash())
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
#else
    u8 region ;
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    u8 user = app_at_cmd_get_user();
    switch(app_at_cmd_get_write_read()){
        default:{
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{
            if(user){
                APP_AT_CMD_RSP("\r\n%cbud:%02x\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',at_market_region_read_to_flash());
                break;
            }
            APP_AT_CMD_RSP("\r\n^EARCOLOR:%02X\r\n%s", at_market_region_read_to_flash(), AT_REPLY_OK);
        }
        break;
        case AT_CMD_WRITE:{
            region = app_at_atoi((char *)buf);
#ifndef PRODUCT_PM136
            at_market_region_write_to_flash(region);
#endif
            if(region != at_market_region_read_to_flash()){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
            }
            else{
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
                else
                    APP_AT_CMD_RSP(AT_REPLY_OK);
            }
        }
        break;
    }
#endif
}

/*
AT指令：NT^EARCOLOR
*/
static void app_at_cmd_earcolor(uint8_t *buf, uint8_t len)
{
#ifdef PRODUCT_PM136
    uint8_t mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        sprintf(app_at_get_tx_reply_data(), "^EARCOLOR:%02X\r\n%s", at_ear_color_read_to_flash(), AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        mode = app_at_atoi((char *)buf);
        at_ear_color_write_to_flash(mode);

        if(mode == at_ear_color_read_to_flash())
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
#else
    u8 color ;
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    u8 user = app_at_cmd_get_user();
    switch(app_at_cmd_get_write_read()){
        default:{
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{
            if(user){
                APP_AT_CMD_RSP("\r\n%cbud:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',at_ear_color_read_to_flash());
                break;
            }
            APP_AT_CMD_RSP("\r\n^EARCOLOR:%02X\r\n%s", at_ear_color_read_to_flash(), AT_REPLY_OK);
        }
        break;
        case AT_CMD_WRITE:{
            color = app_at_atoi((char *)buf);
            at_ear_color_write_to_flash(color);
            if(color != at_ear_color_read_to_flash()){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
            }
            else{
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
                else
                    APP_AT_CMD_RSP(AT_REPLY_OK);
            }
        }
        break;
    }
#endif
}

/*
AT指令：NT^EARSIDE
*/
static void app_at_cmd_earside(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_get_ear_side() == UX_EAR_SIDE_LEFT)
        {
            app_at_read_cmd_int_reply("^EARSIDE", 1, AT_CMD_REPLY_OK); 
        }
        else
        {
            app_at_read_cmd_int_reply("^EARSIDE", 2, AT_CMD_REPLY_OK); 
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTPOWERONTIME
*/
static void app_at_cmd_btpowerontime(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^BTPOWERONTIME", system_time_ms_get()/1000, AT_CMD_REPLY_OK); 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

static void app_at_cmd_faclog(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    uint8_t mode;
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        sprintf(app_at_get_tx_reply_data(), "^FACTORYLOG:%s\r\n%s", app_user_flash_faclog_get() ? "open" : "close", AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        mode = app_at_atoi((char *)buf);
        if (mode == 1) {
            app_user_flash_faclog_set(true);
        } else {
            app_user_flash_faclog_set(false);
        }
        sprintf(app_at_get_tx_reply_data(), "^FACTORYLOG:%s\r\n%s", app_user_flash_faclog_get() ? "open" : "close", AT_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#ifdef PRODUCT_BO1165
#ifdef CYWEE_ALGO
static void app_at_cmd_gsr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    u8 user = app_at_cmd_get_user();
    switch(app_at_cmd_get_write_read()){
        default:
                    APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_WRITE:{
            cwm_avg_ag_value_en();
            if(user)            
                APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
            else
                APP_AT_CMD_RSP(AT_REPLY_OK);
        }
        break;
        case AT_CMD_READ:{
            s16 xyz[3];
            s32 rs = customio_extr_getdata(xyz);
            if(rs){
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud:%d %d %d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                        xyz[0],xyz[1],xyz[2]);
                else
                    APP_AT_CMD_RSP("\r\n^GSENSOR:%d %d %d\r\nOK\r\n",
                        xyz[0],xyz[1],xyz[2]);
            }
            else{
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
            }
        }
        break;
    }
}

#endif

static void app_at_cmd_sleep(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_EXE:{
            system_event_send(UX_CLOSE_BOX_EVENT);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_softrst(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_EXE:{
            ux_power_reset(AT_CMD_RESET);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_poweroff(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_EXE:{
            ux_power_off(AT_CMD_POWER_OFF);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_ship(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_EXE:{
            power_cmd_tmode(POWER_ENTER_SHIPMODE);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

#endif

