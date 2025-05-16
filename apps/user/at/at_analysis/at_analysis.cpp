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
#include "at_analysis.h"
#include "string.h"
#include "app_at.h"
#include "ux_main.h"



#ifdef PRODUCT_BO1165
static AT_ERROE_CODE_T sanuo_at_cmd_analysis (u8 *buff, u8 len, u8 *cmd_value, u8 *cmd_data_len, u8 *head_len)
{
    if (buff == NULL){
        AT_TRACE(1, "%s null", __func__);
        return AT_CMD_DATA_NULL;
    }

    if (len < 5 || buff[len-2] != '\r' || buff[len-1] !='\n'){
        AT_TRACE(1, "%s[%d] data is error", __func__,__LINE__);
        return AT_CMD_INVALID_DATA;
    }
    *head_len = strlen("AT+");
    if (strncmp((char*)buff, "AT+", *head_len)){
        AT_TRACE(1, "%s[%d] possible old protc", __func__,__LINE__);
        return AT_CMD_OLD;
    }

    if(len == 2 + *head_len){
        AT_TRACE(1, "%s[%d] data is error", __func__,__LINE__);
        return AT_CMD_INVALID_DATA;
    }
    buff[len-2] = 0;

    //type
    char *p = strstr((char *)buff, "=");
    if(p){
        if(!p[1]){
            AT_TRACE(1, "%s[%d] data is error", __func__,__LINE__);
            return AT_CMD_INVALID_DATA;
        }
        app_at_cmd_set_write_read(AT_CMD_WRITE);
        *p = 0;
        sprintf((char *)at_rx_receive_data, "%s", (char *)p+1);
        *cmd_data_len = strlen((char *)at_rx_receive_data);
    }
    else{
        p = strstr((char *)buff, "?");
        if(p){
            if(p[1]){
                AT_TRACE(1, "%s data is error, head or len error", __func__);
                return AT_CMD_INVALID_DATA;
            }
            app_at_cmd_set_write_read(AT_CMD_READ);
            *p = 0;
        }
        else{
            app_at_cmd_set_write_read(AT_CMD_EXE);
        }
    }
    sprintf((char *)cmd_value, "%s", (char *)buff);
    app_at_cmd_set_user(1);
    return AT_CMD_OK;
}
#endif

bool app_at_head_check(uint8_t *buff)
{
    if(strncmp((const char*)buff, L_AND_R_AT_CMD_HEAD, strlen(L_AND_R_AT_CMD_HEAD)) == 0 || 
        strncmp((const char*)buff, R_AT_CMD_HEAD, strlen(R_AT_CMD_HEAD)) == 0 ||
        strncmp((const char*)buff, L_AT_CMD_HEAD, strlen(L_AT_CMD_HEAD)) == 0)
    {
        return true;
    }
    else
    {
         return false;
    }
}

AT_ERROE_CODE_T app_at_cmd_analysis(uint8_t *buff, uint8_t len, uint8_t *cmd_value, uint8_t *cmd_data_len, uint8_t *head_len)
{
#ifdef PRODUCT_BO1165
    AT_ERROE_CODE_T snrs = sanuo_at_cmd_analysis(buff, len, cmd_value, cmd_data_len, head_len);
    if(snrs != AT_CMD_OLD)
        return snrs;
#endif

    uint8_t data_len = 0;
    uint8_t cmd_len = 0;
    char *p_cmd_param ;
    uint8_t set_cmd_param[AT_MAX_RX_LEN] = {0};
    bool eq_cmd_flag = false;
    uint8_t eq_cmd_data_len = 0;

    if (buff == NULL)
    {
        AT_TRACE(1, "%s data is null", __func__);
        return AT_CMD_DATA_NULL;
    }

    if (len < 3 || !app_at_head_check(buff))
    {
        AT_TRACE(1, "%s data is error, head or len error", __func__);
        return AT_CMD_INVALID_DATA;
    }

#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)  
    if(buff[0]=='N' && buff[1]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#else
    if(buff[0]=='A' && buff[1]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#endif
    {
        buff[len-2] = 0;
        buff[len-1] = 0;
        len -= 2; //去掉"\r\n"2个长度0D 0A
        data_len = len - strlen(L_AND_R_AT_CMD_HEAD) ;
#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
        if(strncmp((const char *)buff, (const char *)"NT^EQ", 5) == 0)
#else
        if(strncmp((const char *)buff, (const char *)"AT^EQ", 5) == 0)
#endif
        {
            eq_cmd_flag = true;
            eq_cmd_data_len = data_len;
        }
        *head_len = strlen(L_AND_R_AT_CMD_HEAD);
    }
#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
    else if(buff[0]=='R' && buff[1]=='N' && buff[2]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#else
    else if(buff[0]=='R' && buff[1]=='A' && buff[2]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#endif
    {
        buff[len-2] = 0;
        buff[len-1] = 0;
        len -= 2; //去掉"\r\n"2个长度0D 0A
        data_len = len - strlen(R_AT_CMD_HEAD) ;
#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
        if(strncmp((const char *)buff, (const char *)"RNT^EQ", 6) == 0)
#else
        if(strncmp((const char *)buff, (const char *)"RAT^EQ", 6) == 0)
#endif
        {
            eq_cmd_flag = true;
            eq_cmd_data_len = data_len;
        }
        *head_len = strlen(R_AT_CMD_HEAD);
        if(ux_get_ear_side() == UX_EAR_SIDE_LEFT)
        {
            AT_TRACE(1, "%s current ear is left", __func__);
            return AT_CMD_EAR_ERROR;
        }
    }
#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
    else if(buff[0]=='L' && buff[1]=='N' && buff[2]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#else
    else if(buff[0]=='L' && buff[1]=='A' && buff[2]=='T' && buff[len-2]=='\r' && buff[len-1]=='\n')
#endif
    {
        buff[len-2] = 0;
        buff[len-1] = 0;
        len -= 2; //去掉"\r\n"2个长度0D 0A
        data_len = len - strlen(L_AT_CMD_HEAD) ;
#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
        if(strncmp((const char *)buff, (const char *)"LNT^EQ", 6) == 0)
#else
        if(strncmp((const char *)buff, (const char *)"LAT^EQ", 6) == 0)
#endif
        {
            eq_cmd_flag = true;
            eq_cmd_data_len = data_len;
        }
        *head_len = strlen(L_AT_CMD_HEAD);
        if(ux_get_ear_side() == UX_EAR_SIDE_RIGHT)
        {
            AT_TRACE(1, "%s current ear is right", __func__);
            return AT_CMD_EAR_ERROR;
        }
    }
    else
    {
        AT_TRACE(1, "%s data is error !!!", __func__);
        return AT_CMD_INVALID_DATA;
    }
    AT_TRACE(1, "%s head_len is %d", __func__, *head_len);
    memset(cmd_value, 0, AT_MAX_RX_LEN);
    memset(at_rx_receive_data, 0, AT_MAX_RX_LEN);

    p_cmd_param = (char *)set_cmd_param;
    p_cmd_param = strstr((char *)buff, IS_SET_CMD); //NT^SN=1234567890ABCDEF

    if(p_cmd_param)
    {
        app_at_cmd_set_write_read(AT_CMD_WRITE);

        p_cmd_param = p_cmd_param + 1;
        data_len = strlen(p_cmd_param);

        if(eq_cmd_flag)
        {
            eq_cmd_flag = false;
            data_len = eq_cmd_data_len;
        }
        memcpy(at_rx_receive_data, p_cmd_param, data_len);
        AT_TRACE(2,"[%s] at_rx_receive_data data:%s , legth:%d", __func__, at_rx_receive_data, data_len);

        cmd_len = 0;
        while(cmd_len < AT_MAX_RX_LEN)
        {
            if( buff[cmd_len] == '=' )
            {
                break;
            }

            cmd_value[cmd_len] = buff[cmd_len] ;
            cmd_len++;
        }
    }
    else
    {
        p_cmd_param = strstr((char *)buff, IS_GET_CMD); //NT^SN?

        if(p_cmd_param)
        {
            p_cmd_param = p_cmd_param + 1;
            if(p_cmd_param[0] != 0)
            {
                return AT_CMD_INVALID_DATA;
            }
            app_at_cmd_set_write_read(AT_CMD_READ);

            cmd_len = 0;
            while(cmd_len < AT_MAX_RX_LEN)
            {
                if(buff[cmd_len] == '?')
                    break;

                cmd_value[cmd_len] = buff[cmd_len] ;
                cmd_len++;
            }
        }
        else
        {
            app_at_cmd_set_write_read(AT_CMD_NULL);
            AT_TRACE(1, "%s at cmd is error ", __func__);
            return AT_CMD_INVALID_DATA;
        }
    }
    *cmd_data_len = data_len;
#ifdef PRODUCT_BO1165
    app_at_cmd_set_user(0);
#endif
    return AT_CMD_OK;
}