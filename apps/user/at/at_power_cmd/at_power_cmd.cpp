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
#include "at_power_cmd.h"
#include "device_adapter.h"
#include "ntc.h"
#ifdef PRODUCT_BO1165
#include "ux_main.h"
#endif

static void app_at_cmd_ntcvalue(uint8_t *buf, uint8_t len);
static void app_at_cmd_chargecurrent(uint8_t *buf, uint8_t len);
static void app_at_cmd_powerinfo(uint8_t *buf, uint8_t len);
static void app_at_cmd_power(uint8_t *buf, uint8_t len);
static void app_at_cmd_tchrenable(uint8_t *buf, uint8_t len);
static void app_at_cmd_powersimulate(uint8_t *buf, uint8_t len);
static void app_at_cmd_tbatlvl(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_BO1165
static void app_at_cmd_ntctmpr(uint8_t *buf, uint8_t len);
#endif

const factory_at_handle_t_p factory_at_power_cmd_handle_p[]=
{
#ifdef PRODUCT_PM136
    {"NTCVALUE",                    app_at_cmd_ntcvalue},
    {"CHARGECURRENT",               app_at_cmd_chargecurrent},
    {"POWERINFO",                   app_at_cmd_powerinfo}, 
    {"POWER",                       app_at_cmd_power},
    {"TCHRENABLE",                  app_at_cmd_tchrenable},
    {"POWERSIMULATE",               app_at_cmd_powersimulate},
    {"TBATLVL",                     app_at_cmd_tbatlvl},
#else
    {"^NTCVALUE",                    app_at_cmd_ntcvalue},
    {"^CHARGECURRENT",               app_at_cmd_chargecurrent},
    {"^POWERINFO",                   app_at_cmd_powerinfo}, 
    {"^POWER",                       app_at_cmd_power},
    {"^TCHRENABLE",                  app_at_cmd_tchrenable},
    {"^POWERSIMULATE",               app_at_cmd_powersimulate},
    {"^TBATLVL",                     app_at_cmd_tbatlvl},
    {"+B_NTC",                    app_at_cmd_ntctmpr},
    {"+B_BAT",                    app_at_cmd_tbatlvl},
#endif
};

factory_at_function_handle_with_param at_power_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_power_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_at_power_cmd_handle_p[i].string, strlen(factory_at_power_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_power_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_at_power_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

/*
AT指令：NT^NTCVALUE
*/
static void app_at_cmd_ntcvalue(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^NTC_ADC", ntc_get_adc_volt(), AT_CMD_REPLY_OK); 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^CHARGECURRENT
*/
static void app_at_cmd_chargecurrent(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^CHARGRMODE", power_cmd_charge_current_get(), AT_CMD_REPLY_OK); 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_CURRENT_AUTO:
                power_cmd_charge_current_ctrl(AT_CURRENT_AUTO);
                break;
            case AT_CURRENT_LOW:
                power_cmd_charge_current_ctrl(AT_CURRENT_LOW);
                break;
            case AT_CURRENT_HIGH:
                power_cmd_charge_current_ctrl(AT_CURRENT_HIGH);
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^POWERINFO
*/
static void app_at_cmd_powerinfo(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        sprintf(app_at_get_tx_reply_data(), "\r\nvolt:%d\r\n \
        \r\ntemp:%d\r\n\r\ndSoc:%d\r\n%s", power_get_data(POWER_BATTERY_VOLTAGE), power_get_data(POWER_BATTERY_TEMPERATURE), power_get_data(POWER_DSOC), AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^POWER
*/
static void app_at_cmd_power(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {

    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_POWER_CALIB:
                power_cmd_sync_soc();
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^TCHRENABLE
*/
static void app_at_cmd_tchrenable(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {

    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_POWER_TCHRENABLE_CLOSE:
                power_cmd_charge_ctrl(true);
                break;
            case AT_POWER_TCHRENABLE_OPEN:
                power_cmd_charge_ctrl(false);
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^POWERSIMULATE
*/
static void app_at_cmd_powersimulate(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    int soc_value = 0;
    uint32_t index = 0;
    uint8_t value[20] = {0};
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        sprintf(app_at_get_tx_reply_data(), "\r\nPOWERSIMULATE:%d\r\n \
        \r\nsoc:%d\r\n%s", power_cmd_get_enable_status(), power_cmd_get_soc_status(), AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);

        switch(mode) {
            case AT_POWER_POWERSIMULATE_CLOSE:
                power_cmd_soc_ctrl(0, 0);
                break;
            case AT_POWER_POWERSIMULATE_OPEN:
                memset(&value, 0x00, sizeof(value));
                strcpy((char *)value,app_at_atoi_special_char((char *)buf, ':', &index));
                soc_value = app_at_atoi((char *)buf + index);
                AT_TRACE(1, "soc_value:%d", soc_value);
                power_cmd_soc_ctrl(1, soc_value);
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^TBATLVL
*/
static void app_at_cmd_tbatlvl(uint8_t *buf, uint8_t len)
{
    int charge_state = 0;
    AT_TRACE(1, "%s enter", __func__);
#ifdef PRODUCT_BO1165
    u8 user = app_at_cmd_get_user();
#endif

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
#ifdef PRODUCT_BO1165
        if(user){
            APP_AT_CMD_RSP("\r\n%cbud_bat:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',power_get_data(POWER_DSOC));
            return;
        }
#endif
        switch(power_get_data(POWER_CHARGE_STATUS)) {  // 0:no charging; 1:pre charging; 2:charging 3:charge done
            case 0:   
                charge_state = 1;
                break;
            case 2:   
                charge_state = 0;
                break;
            case 3:
                charge_state = 2;
                break;
            default:
                charge_state = -2;
                break;
        }
        sprintf(app_at_get_tx_reply_data(), "\r\n^TBATLVL:%d,%d\r\n%s", charge_state, power_get_data(POWER_DSOC), AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#ifdef PRODUCT_BO1165

static void app_at_cmd_ntctmpr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:{
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{
            APP_AT_CMD_RSP("\r\n%cbud:%dT\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',power_get_data(POWER_BATTERY_TEMPERATURE));
        }
        break;
    }
}

#endif