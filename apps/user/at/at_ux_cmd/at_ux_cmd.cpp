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
#include "at_ux_cmd.h"
#include "capsensor.h"
#include "ux_bt.h"
#include "system.h"
#include "ux_key.h"
#include "ux_main.h"
#include "device_adapter.h"
#ifdef PRODUCT_BO1165
#include "cwm_port.h"
#endif
#ifdef USER_CAPSENSOR_CFG
#include "capsensor_factory_cal.h"
#endif
#ifdef PRODUCT_PM136
#include "stk8327.h"
#endif

static void app_at_cmd_keystatus(uint8_t *buf, uint8_t len);
static void app_at_cmd_fiyreset(uint8_t *buf, uint8_t len);
#ifdef USER_CAPSENSOR_CFG
static void app_at_cmd_clearance(uint8_t *buf, uint8_t len);
static void app_at_cmd_diff(uint8_t *buf, uint8_t len);
static void app_at_cmd_touchtest(uint8_t *buf, uint8_t len);
static void app_at_cmd_wearnoisetest(uint8_t *buf, uint8_t len);
#endif
#ifdef PRODUCT_PM136
static void app_at_cmd_gsensortest(uint8_t *buf, uint8_t len);
#endif
static void app_at_cmd_uxtest(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_BO1165
static void app_at_cmd_cl_device(uint8_t *buf, uint8_t len);
static void app_at_cmd_cap_clr(uint8_t *buf, uint8_t len);
static void app_at_cmd_cap_diff(uint8_t *buf, uint8_t len);
#endif

const factory_at_handle_t_p factory_at_ux_cmd_handle_p[]=
{
#ifdef PRODUCT_PM136
    //产测指令
    {"KEYSTATUS",                   app_at_cmd_keystatus},
    {"FTYRESET",                    app_at_cmd_fiyreset},
#ifdef USER_CAPSENSOR_CFG
    {"CLEARANCE",                   app_at_cmd_clearance},
    {"DIFF",                        app_at_cmd_diff},
    {"TOUCHTEST",                   app_at_cmd_touchtest},
    {"WEARNOISETEST",               app_at_cmd_wearnoisetest},
#endif
#ifdef PRODUCT_PM136
    {"GSENSORTEST",                 app_at_cmd_gsensortest},
#endif
    {"UXTEST",                      app_at_cmd_uxtest},
#else /*SANUO*/
    //产测指令
    {"^KEYSTATUS",                   app_at_cmd_keystatus},
    {"^FTYRESET",                    app_at_cmd_fiyreset},
#ifdef USER_CAPSENSOR_CFG
    {"^CLEARANCE",                   app_at_cmd_clearance},
    {"^DIFF",                        app_at_cmd_diff},
    {"^TOUCHTEST",                   app_at_cmd_touchtest},
    {"^WEARNOISETEST",               app_at_cmd_wearnoisetest},
    {"+B_CAP_CLR",                   app_at_cmd_cap_clr},
    {"+B_CAP_DIFF",                   app_at_cmd_cap_diff},
#endif
    {"^UXTEST",                      app_at_cmd_uxtest},
    {"+B_CLEAR",                    app_at_cmd_cl_device},
#endif
};

factory_at_function_handle_with_param at_ux_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_ux_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_at_ux_cmd_handle_p[i].string, strlen(factory_at_ux_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_ux_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_at_ux_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

/*
AT指令：NT^KEYSTATUS
*/
static void app_at_cmd_keystatus(uint8_t *buf, uint8_t len)
{
    uint8_t key = 0;
    AT_TRACE(1, "%s enter", __func__);
  
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(hal_key_read_status(HAL_KEY_CODE_FN1)==HAL_KEY_EVENT_DOWN)
        {
            key = 1;
        }
        sprintf(app_at_get_tx_reply_data(), "^KEY:%d\r\n%s",key,AT_REPLY_OK);   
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
AT指令：NT^FTYRESET
*/
static void app_at_cmd_fiyreset(uint8_t *buf, uint8_t len)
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
        switch(mode) {
            case AT_FTYRESET_CLEAR_ALL_RECORD_ENTER_SHIPPING:
                ux_bt_clear_reset_event();
                break;
            case AT_FTYRESET_CLEAR_AG_RECORD:
                ux_bt_clear_mobile_device_record();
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

#ifdef USER_CAPSENSOR_CFG
AT_CLEARANCE_MODE_T at_cmd_clearance_mode = AT_CLEARANCE_MODE_NULL;
static AT_CLEARANCE_MODE_T app_at_clearance_mode_get(void)
{
    return at_cmd_clearance_mode;
}

static void app_at_clearance_mode_set(AT_CLEARANCE_MODE_T mode)
{
    at_cmd_clearance_mode = mode;
}

/*
AT指令：NT^CLEARANCE
*/
static void app_at_cmd_clearance(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    CAPSENSOR_WEAR_CLEARANCE_DATA_T wear_data_buf = {0};
    AT_TRACE(1, "%s enter", __func__);
#ifdef PRODUCT_BO1165    
    u8 user = app_at_cmd_get_user();
#endif
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(user_cal_id_product_mode_get_val() == CAL_ID_PRODUCT_TEST_MODE_FINISH)
        {
            if(app_at_clearance_mode_get() == AT_CLEARANCE_MODE_WEAR)
            {
                cap_get_wear_clearance_data(&wear_data_buf);
                AT_TRACE(4, "cap_get_wear_clearance_data: %d  %d  %d  %d", wear_data_buf.wear_clearance_data[0], wear_data_buf.wear_clearance_data[1],
                            wear_data_buf.wear_clearance_data[2], wear_data_buf.wear_clearance_data[3]);
#ifdef PRODUCT_BO1165
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud:\r\n^CLEARANCE:DETECT0:%d\r\n \
                    \r\n^CLEARANCE:REFERENCE0:%d\r\n\r\n^CLEARANCE:DETECT1:%d\r\n \
                    \r\n^CLEARANCE:REFERENCE1:%d\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                    wear_data_buf.wear_clearance_data[1], wear_data_buf.wear_clearance_data[0],
                    wear_data_buf.wear_clearance_data[3], wear_data_buf.wear_clearance_data[2]);
                else
#endif
                sprintf(app_at_get_tx_reply_data(), "\r\n^CLEARANCE:DETECT0:%d\r\n \
                \r\n^CLEARANCE:REFERENCE0:%d\r\n\r\n^CLEARANCE:DETECT1:%d\r\n \
                \r\n^CLEARANCE:REFERENCE1:%d\r\n%s", wear_data_buf.wear_clearance_data[1], wear_data_buf.wear_clearance_data[0],
                wear_data_buf.wear_clearance_data[3], wear_data_buf.wear_clearance_data[2], AT_REPLY_OK);
            }
#ifdef CAPSENSOR_TOUCH
            else if(app_at_clearance_mode_get() == AT_CLEARANCE_MODE_TOUCH)
            {
#ifdef PRODUCT_BO1165
                if(user)
                    APP_AT_CMD_RSP("\r\n%cbud:\r\n^CLEARANCE:SLIDE:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',cap_get_touch_clearance_data());
                else
#endif
                app_at_read_cmd_int_reply("^CLEARANCE:SLIDE", cap_get_touch_clearance_data(), AT_CMD_REPLY_OK); 
            }
#endif
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_PENDING);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_CLEARANCE_MODE_WEAR:
                cap_wear_clearance_test();
                app_at_clearance_mode_set(AT_CLEARANCE_MODE_WEAR);
                break;
            case AT_CLEARANCE_MODE_TOUCH:
                cap_touch_clearance_test();
                app_at_clearance_mode_set(AT_CLEARANCE_MODE_TOUCH);
                break;
            default:
                app_at_clearance_mode_set(AT_CLEARANCE_MODE_NULL);
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
#ifdef PRODUCT_BO1165
        if(user)
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        else
#endif
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^DIFF
*/
static void app_at_cmd_diff(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    CAPSENSOR_WEAR_DIFF_DATA_T diff_buff = {0};
    AT_TRACE(1, "%s enter", __func__);
#ifdef PRODUCT_BO1165    
    u8 user = app_at_cmd_get_user();
#endif

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(user_cal_id_product_mode_get_val() == CAL_ID_PRODUCT_TEST_MODE_FINISH)
        {
            cap_get_wear_diff_data(&diff_buff);
#ifdef PRODUCT_BO1165
            if(user)
                APP_AT_CMD_RSP("\r\n%cbud:\r\n^DIFF:OFFSET0:%d\r\n \
                    \r\n^DIFF:OFFSET1:%d\r\n\r\n^DIFF:NOISE0:%d\r\n\r\n^DIFF:NOISE1:%d\r\n \
                    \r\n^DIFF:DIFF0:%d\r\n\r\n^DIFF:DIFF1:%d\r\n\r\n^DIFF:SNR0:%d\r\n   \
                    \r\n^DIFF:SNR1:%d\r\n\r\n^DIFF:DETECT0:%d\r\n\r\n^DIFF:DETECT1:%d\r\n   \
                    \r\n^DIFF:REFERENCE0:%d\r\n\r\n^DIFF:REFERENCE1:%d\r\n\r\n^DIFF:SNR_RESULT:%d\r\n   \
                    \r\n^DIFF:DIFF_RESULT:%d\r\n\r\n^DIFF:BASELINE_P:%d,%d,%d,%d,%d,%d,%d,%d\r\n   \
                    \r\n^DIFF:BASELINE_N:%d,%d,%d,%d\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                    diff_buff.wear_diff_data.wear_offset0, diff_buff.wear_diff_data.wear_offset1,
                    diff_buff.wear_diff_data.wear_noise0, diff_buff.wear_diff_data.wear_noise1, diff_buff.wear_diff_data.wear_diff0,
                    diff_buff.wear_diff_data.wear_diff1, diff_buff.wear_diff_data.wear_snr0, diff_buff.wear_diff_data.wear_snr1,
                    diff_buff.cap_wear_fac_data[1], diff_buff.cap_wear_fac_data[3], diff_buff.cap_wear_fac_data[0], diff_buff.cap_wear_fac_data[2],
                    diff_buff.wear_diff_data.wear_snr_result, diff_buff.wear_diff_data.wear_diff_result, diff_buff.baseline_value_p[0],
                    diff_buff.baseline_value_p[1], diff_buff.baseline_value_p[2], diff_buff.baseline_value_p[3], diff_buff.baseline_value_p[4],
                    diff_buff.baseline_value_p[5], diff_buff.baseline_value_p[6], diff_buff.baseline_value_p[7], diff_buff.baseline_value_n[0],
                    diff_buff.baseline_value_n[1], diff_buff.baseline_value_n[2], diff_buff.baseline_value_n[3]);
                else
#endif
            sprintf(app_at_get_tx_reply_data(), "\r\n^DIFF:OFFSET0:%d\r\n \
            \r\n^DIFF:OFFSET1:%d\r\n\r\n^DIFF:NOISE0:%d\r\n\r\n^DIFF:NOISE1:%d\r\n \
            \r\n^DIFF:DIFF0:%d\r\n\r\n^DIFF:DIFF1:%d\r\n\r\n^DIFF:SNR0:%d\r\n   \
            \r\n^DIFF:SNR1:%d\r\n\r\n^DIFF:DETECT0:%d\r\n\r\n^DIFF:DETECT1:%d\r\n   \
            \r\n^DIFF:REFERENCE0:%d\r\n\r\n^DIFF:REFERENCE1:%d\r\n\r\n^DIFF:SNR_RESULT:%d\r\n   \
            \r\n^DIFF:DIFF_RESULT:%d\r\n\r\n^DIFF:BASELINE_P:%d,%d,%d,%d,%d,%d,%d,%d\r\n   \
            \r\n^DIFF:BASELINE_N:%d,%d,%d,%d\r\n%s", diff_buff.wear_diff_data.wear_offset0, diff_buff.wear_diff_data.wear_offset1,
            diff_buff.wear_diff_data.wear_noise0, diff_buff.wear_diff_data.wear_noise1, diff_buff.wear_diff_data.wear_diff0,
            diff_buff.wear_diff_data.wear_diff1, diff_buff.wear_diff_data.wear_snr0, diff_buff.wear_diff_data.wear_snr1,
            diff_buff.cap_wear_fac_data[1], diff_buff.cap_wear_fac_data[3], diff_buff.cap_wear_fac_data[0], diff_buff.cap_wear_fac_data[2],
            diff_buff.wear_diff_data.wear_snr_result, diff_buff.wear_diff_data.wear_diff_result, diff_buff.baseline_value_p[0],
            diff_buff.baseline_value_p[1], diff_buff.baseline_value_p[2], diff_buff.baseline_value_p[3], diff_buff.baseline_value_p[4],
            diff_buff.baseline_value_p[5], diff_buff.baseline_value_p[6], diff_buff.baseline_value_p[7], diff_buff.baseline_value_n[0],
            diff_buff.baseline_value_n[1], diff_buff.baseline_value_n[2], diff_buff.baseline_value_n[3], AT_REPLY_OK);         
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_PENDING);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);
        if(mode)
        {
            cap_wear_diff_test();
#ifdef PRODUCT_BO1165
            if(user)
                APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
            else
#endif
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
}

/*
AT指令：NT^TOUCHTEST
*/
static void app_at_cmd_touchtest(uint8_t *buf, uint8_t len)
{
    int mode = -1;
#ifdef CAPSENSOR_TOUCH
    CAPSENSOR_TOUCH_DIFF_DATA_T touch_buff = {0};
#endif
    AT_TRACE(1, "%s enter", __func__);
#ifdef PRODUCT_BO1165    
    u8 user = app_at_cmd_get_user();
#endif

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(user_cal_id_product_mode_get_val() == CAL_ID_PRODUCT_TEST_MODE_FINISH)
        {
#ifdef CAPSENSOR_TOUCH
            cap_get_touch_diff_data(&touch_buff);
#ifdef PRODUCT_BO1165
            if(user)
                APP_AT_CMD_RSP("\r\n%cbud ok\r\n^TOUCHTEST:DIFF:%d\r\n \
                \r\n^TOUCHTEST:NOISE:%d\r\n\r\n^TOUCHTEST:SNR:%d\r\n\r\n^TOUCHTEST:SILDE:%d\r\n \
                \r\n^TOUCHTEST:SNR_RESULT:%d\r\n\r\n^TOUCHTEST:DIFF_RESULT:%d\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                touch_buff.touch_diff_data.touch_diff0,
                touch_buff.touch_diff_data.touch_noise0, touch_buff.touch_diff_data.touch_snr0, touch_buff.slide_channel_data,
                touch_buff.touch_diff_data.touch_snr_result, touch_buff.touch_diff_data.touch_diff_result);
            else
#endif
            sprintf(app_at_get_tx_reply_data(), "\r\n^TOUCHTEST:DIFF:%d\r\n \
            \r\n^TOUCHTEST:NOISE:%d\r\n\r\n^TOUCHTEST:SNR:%d\r\n\r\n^TOUCHTEST:SILDE:%d\r\n \
            \r\n^TOUCHTEST:SNR_RESULT:%d\r\n\r\n^TOUCHTEST:DIFF_RESULT:%d\r\n%s", touch_buff.touch_diff_data.touch_diff0,
            touch_buff.touch_diff_data.touch_noise0, touch_buff.touch_diff_data.touch_snr0, touch_buff.slide_channel_data,
            touch_buff.touch_diff_data.touch_snr_result, touch_buff.touch_diff_data.touch_diff_result,
            AT_REPLY_OK);
#endif
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_PENDING);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);
        if(mode)
        {
            cap_touch_diff_test();
#ifdef PRODUCT_BO1165
            if(user)
                APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
            else
#endif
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
}

/*
AT指令：NT^WEARNOISETEST
*/
static void app_at_cmd_wearnoisetest(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(user_cal_id_product_mode_get_val() == CAL_ID_PRODUCT_TEST_MODE_FINISH)
        {
                AT_TRACE(1, "wear_noise: %d",wear_cal_data.wear_noise0);
                sprintf(app_at_get_tx_reply_data(), "\r\n^WEAR_NOISE:%d\r\n%s", wear_cal_data.wear_noise0, AT_REPLY_OK);    
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_PENDING);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        if(mode)
        {
            cap_wear_clearance_test();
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
}
#endif

#ifdef PRODUCT_PM136
/*
AT指令：NT^GSENSORTEST
*/
static void app_at_cmd_gsensortest(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    int16_t xyz_acc_data[3] = {0};
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        factory_get_stk8327_gsensor_data(xyz_acc_data);
        sprintf(app_at_get_tx_reply_data(), "\r\n^ACC_X:%d\r\n\r\n^ACC_Y:%d\r\n\r\n^ACC_Z:%d\r\n%s", xyz_acc_data[0], xyz_acc_data[1], xyz_acc_data[2], AT_REPLY_OK);  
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
#endif

/*
AT指令：NT^UXTEST
*/
static void app_at_cmd_uxtest(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    int key_value = -1;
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
        
        if(app_at_cmp((char *)value1, "sensor", strlen((char *)value1)))
        {
            if(app_at_cmp((char *)value2, "cmdctrbox", strlen((char *)value2)))
            {
                if(mode == AT_CMD_CTR_BOX_MODE_DISENABLE)
                {
                    at_box_status_ctrl(false);
                }
                else if(mode == AT_CMD_CTR_BOX_MODE_ENABLE)
                {
                    at_box_status_ctrl(true);
                }
                AT_TRACE(1, "%s enter UX_PUT_IN_EVENT", __func__);
            }
            else if(app_at_cmp((char *)value2, "inbox", strlen((char *)value2)))
            {
                system_event_send(UX_PUT_IN_EVENT);
                AT_TRACE(1, "%s enter UX_PUT_IN_EVENT", __func__);
            }
            else if(app_at_cmp((char *)value2, "outbox", strlen((char *)value2)))
            {
                system_event_send(UX_PUT_OUT_EVENT);
                AT_TRACE(1, "%s enter UX_PUT_OUT_EVENT", __func__);
            }
            else if(app_at_cmp((char *)value2, "inear", strlen((char *)value2)))
            {
                system_event_send(UX_WEAR_ON_EVENT);
                AT_TRACE(1, "%s enter UX_WEAR_ON_EVENT", __func__);
            }
            else if(app_at_cmp((char *)value2, "outear", strlen((char *)value2)))
            {
                system_event_send(UX_WEAR_OFF_EVENT);
                AT_TRACE(1, "%s enter UX_WEAR_OFF_EVENT", __func__);
            }
            else if(app_at_cmp((char *)value2, "click", strlen((char *)value2)))
            {
#ifdef MODULE_UX_KEY
                AT_TRACE(1, "%s enter key", __func__);
                switch(mode) {
                    case AT_KEY_CLICK_MODE:
                        key_value = KEY_CLICK_EVENT;
                        break;
                    case AT_KEY_DOUBLECLICK_MODE:
                        key_value = KEY_DOUBLECLICK_EVENT;
                        break;
                    case AT_KEY_TRIPLECLICK_MODE:
                        key_value = KEY_TRIPLECLICK_EVENT;
                        break;
                    case AT_KEY_LONGPRESS_MODE:
                        key_value = KEY_LONGPRESS_EVENT;
                        break;
                    default:
                        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                        return;
                        break;
                }
                user_timer_ctrl_stop((uint32_t)at_user_key_handle);
                user_timer_ctrl_start(300, (uint32_t)at_user_key_handle, key_value, 0, 0);
#endif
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

#ifdef PRODUCT_BO1165
static void app_at_cmd_cl_device(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_EXE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        ux_bt_clear_mobile_device_record();
        APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

static void app_at_cmd_cap_clr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    if(app_at_cmd_get_write_read() == AT_CMD_EXE)
    {        
        u8 dlen = sprintf((char *)at_tx_reply_data,"\r\n%cbud:\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        u8 olen = dlen;
#ifdef CYWEE_ALGO
        // cwm_algo_close(E_ALGO_IDX_TAP);
#endif
        factory_cap_get_wear_clearance_data(at_tx_reply_data + olen-2, &dlen);
        olen += dlen;
        at_tx_reply_data[olen-1] = '\r';
        at_tx_reply_data[olen] = '\n';
    }
    else{
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

static void app_at_cmd_cap_diff(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    if(app_at_cmd_get_write_read() == AT_CMD_EXE)
    {        
        u8 dlen = sprintf((char *)at_tx_reply_data,"\r\n%cbud:\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        u8 olen = dlen;
#ifdef CYWEE_ALGO
        // cwm_algo_close(E_ALGO_IDX_TAP);
#endif
        factory_cap_get_wear_diff_data(at_tx_reply_data + olen-2, &dlen);
        olen += dlen;
        at_tx_reply_data[olen-1] = '\r';
        at_tx_reply_data[olen] = '\n';
    }
    else{
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#endif

