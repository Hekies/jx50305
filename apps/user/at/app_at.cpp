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

#include "stdio.h"
#include "stdlib.h"
#include <string.h>
#include "at_analysis.h"
#include "app_at.h"
#include "app_at_flash.h"
#include "ux_box.h"
#include "spp.h"
#include "flash_config.h"

#include "at_system_cmd.h"
#include "at_bt_cmd.h"
#include "at_power_cmd.h"
#include "at_audio_cmd.h"
#include "at_ux_cmd.h"
#include "at_box_cmd.h"
#include "at_bsp_cmd.h"
#ifdef AGING_TEST
#include "at_aging_cmd.h"
#endif

uint8_t at_rx_receive_data[AT_MAX_RX_LEN];
uint8_t at_tx_reply_data[AT_MAX_TX_LEN];

char* app_at_get_tx_reply_data(void)
{
    return (char *)at_tx_reply_data;
}

void app_at_get_tx_reply_data_temp(uint8_t count, uint8_t value)
{
    at_tx_reply_data[count] = value;
}

void app_at_tx_reply_dump(void)
{
    int len = 0;
    while(strlen((char *)at_tx_reply_data) > (size_t)len)
    {
        DUMP8("%02x ", at_tx_reply_data + len, 80);
        len = len + 80;
    }
    //DUMP8("%0x ",at_tx_reply_data, strlen((char *)at_tx_reply_data));
}

void app_at_tx_reply_dump_hex(int len)
{
    DUMP8("%0x ",at_tx_reply_data, len);
}

uint16_t at_crc16(const uint8_t *buffer, uint32_t size)
{
    uint16_t crc = 0xFFFF;
    if(NULL != buffer && size > 0) {
        while(size--) {
            crc = (crc >> 8) | (crc << 8);
            crc ^= *buffer++;
            crc ^= ((unsigned char)crc) >> 4;
            crc ^= crc << 12;
            crc ^= (crc & 0xFF) << 5;
        }
    }
    return crc;
}

/*字符串转整形 */
// int app_at_atoi(char *str)
// {
//     if(str == NULL)
//     {
//         return 0;
//     }
//     return atoi(str);
// }

int app_at_atoi(char *str)
{
    int sign_t = 1;
    int num = 0;
    if(str == NULL)
    {
        return 0;
    }

    if(*str == '-')
    {
        sign_t = -1;
    }

    if(*str == '-' || *str == '+')
    {
        str++;
    }
    while(*str >= '0' && *str <= '9')
    {
        num = num * 10 + *str - '0';
        str++;
    }
    return num * sign_t;
}

void at_string_to_number(const char *str, uint8_t *out_buf)
{
    uint8_t len = strlen(str);
    uint8_t i = 0;

    for (i = 0; i < len / 2; i ++) {
        char hexPair[3] = {str[i * 2], str[i * 2 + 1], '\0'};
        out_buf[i] = (uint8_t)strtol(hexPair, NULL, 16);
        AT_TRACE(1, "out_buf %02x", out_buf[i]);
    }
}

#define STR_NUM 40
char str_num[STR_NUM] = {0};
char* app_at_atoi_special_char(const char *str, const char c, unsigned int * const index)
{
    uint32_t len = strlen(str);
    uint32_t i = 0;
    if((*index >= len)||(len > STR_NUM))
	{
		for(i = 0; i < STR_NUM; i++){
			str_num[i]='\0';
		}
		return str_num;
	}
    i = *index;
	for(i = *index; i< len + 1; i++)
	{
		if(str[i] != c){
			str_num[i - *index] = str[i];
		}
		else
			break;
	}

	str_num[i - *index]='\0';
	*index = i + 1;
	return str_num;
}

bool app_at_cmp(char *cmpbuf, const char *srcbuf, uint8_t len)
{
    if(strncmp((char*)cmpbuf, srcbuf, len) == 0)
    {
        return true;
    }
    return false;
}

/*目前只支持简单命令回复，例如单个参数回复 */
void app_at_read_cmd_str_reply(const char *cmd_str,const char *str, AT_REPLY_T ret)
{
    if(str == NULL)
    {
        if(ret == AT_CMD_REPLY_OK)
        {
            sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_OK);
        } 
    }
    else
    {
        if(ret == AT_CMD_REPLY_OK)
        {
            sprintf((char *)at_tx_reply_data, "%s%s:%s%s", AT_REPLY_LINE_BREAK, cmd_str, str, AT_REPLY_OK);
        }
    }
    if(ret == AT_CMD_REPLY_ERROR)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_ERROR);
    }
}

void app_at_read_cmd_int_reply(const char *cmd_str,const int data, AT_REPLY_T ret)
{

    if(ret == AT_CMD_REPLY_OK)
    {
        sprintf((char *)at_tx_reply_data, "%s%s:%d%s", AT_REPLY_LINE_BREAK, cmd_str, data, AT_REPLY_OK);
    }
    else if(ret == AT_CMD_REPLY_ERROR)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_ERROR);
    }
}

void app_at_write_cmd_reply(AT_REPLY_T ret)
{
    if(ret == AT_CMD_REPLY_OK)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_OK);
    }
    else if(ret == AT_CMD_REPLY_ERROR)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_ERROR);
    }
    else if(ret == AT_CMD_REPLY_PENDING)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_PENDING);
    }
    else if(ret == AT_CMD_REPLY_NO_FOUND)
    {
        sprintf((char *)at_tx_reply_data, "%s", AT_REPLY_NOFOUND);
    }
}

void factory_at_send_to_uart(uint8_t *data, uint16_t len)
{
    ux_send_to_box(data, len);
    AT_TRACE(1, "%s len is %d", __func__, len);
    app_at_tx_reply_dump();
}


void app_at_answer_cmd()
{
    if(app_at_cmd_get_source() == AT_SOURCE_PATH_UART)
    {
        factory_at_send_to_uart(at_tx_reply_data, strlen((const char *)at_tx_reply_data));
    }
    else if(app_at_cmd_get_source() == AT_SOURCE_PATH_SPP)
    {
        send_msg_to_spp(at_tx_reply_data, strlen((const char *)at_tx_reply_data));
    }
}

void app_at_answer_cmd_hex(int len)
{
    if(app_at_cmd_get_source() == AT_SOURCE_PATH_UART)
    {
        factory_at_send_to_uart(at_tx_reply_data, len);
    }
    else if(app_at_cmd_get_source() == AT_SOURCE_PATH_SPP)
    {
        send_msg_to_spp(at_tx_reply_data, len);
    }
}

uint8_t at_type = AT_CMD_NULL;
uint8_t app_at_cmd_get_write_read(void)
{
    return at_type;
}

void app_at_cmd_set_write_read(uint8_t type)
{
    at_type = type;
}

#ifdef PRODUCT_BO1165
static u8 at_user = 0;
u8 app_at_cmd_get_user (void)
{
    return at_user;
}

void app_at_cmd_set_user (u8 user)
{
    at_user = user;
}
#endif

AT_SOURCE_PATH_T at_source_type = AT_SOURCE_PATH_NULL;
AT_SOURCE_PATH_T app_at_cmd_get_source(void)
{
    return at_source_type;
}

void app_at_cmd_set_source(uint8_t type)
{
    at_source_type = (AT_SOURCE_PATH_T)type;
}

bool at_cmd_reply_need_delay = false;
bool app_at_cmd_get_reply_status(void)
{
    return at_cmd_reply_need_delay;
}

void app_at_cmd_set_reply_status(bool flag)
{
    at_cmd_reply_need_delay = flag;
}

factory_at_function_handle_with_param app_factory_at_find_uart_handle_with_param(const uint8_t *buf)
{
    factory_at_function_handle_with_param p = NULL;

#ifndef PRODUCT_BO1165
    if(at_audio_cmd_handle_check(buf))
    {
        p = at_audio_cmd_handle_check(buf);
        AT_TRACE(1, "Audio AT CMD");
    }
    else if(at_box_cmd_handle_check(buf))
    {
        p = at_box_cmd_handle_check(buf);
        AT_TRACE(1, "Box AT CMD");
    }
    else if(at_bt_cmd_handle_check(buf))
    {
        p = at_bt_cmd_handle_check(buf);
        AT_TRACE(1, "Bt AT CMD");
    }
    else if(at_power_cmd_handle_check(buf))
    {
        p = at_power_cmd_handle_check(buf);
        AT_TRACE(1, "Power AT CMD");
    }
    else if(at_system_cmd_handle_check(buf))
    {
        p = at_system_cmd_handle_check(buf);
        AT_TRACE(1, "System AT CMD");
    }
    else if(at_ux_cmd_handle_check(buf))
    {
        p = at_ux_cmd_handle_check(buf);
        AT_TRACE(1, "Ux AT CMD");
    }
#ifdef AGING_TEST
    else if(at_aging_cmd_handle_check(buf))
    {
        p = at_aging_cmd_handle_check(buf);
        AT_TRACE(1, "Aging AT CMD");
    }
#endif
    return p;
#else
    p = at_audio_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Audio AT CMD");
        return p;
    }
    p = at_box_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Box AT CMD");
        return p;
    }
    p = at_bt_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Bt AT CMD");
        return p;
    }
    p = at_power_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Power AT CMD");
        return p;
    }
    p = at_system_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "System AT CMD");
        return p;
    }
    p = at_ux_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Ux AT CMD");
        return p;
    }
#ifdef AGING_TEST
    p = at_aging_cmd_handle_check(buf);
    if(p){
        AT_TRACE(1, "Aging AT CMD");
        return p;
    }
#endif
    return p;
#endif
}

void app_factory_at_cmd_handler_with_param(const uint8_t *buf, uint8_t len)
{
    factory_at_function_handle_with_param handl_function = app_factory_at_find_uart_handle_with_param(buf);
    if(handl_function)
    {
        handl_function(at_rx_receive_data, len);
        if(!app_at_cmd_get_reply_status())
        {
            app_at_answer_cmd();
        }
        else
        {
            app_at_cmd_set_reply_status(false);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_NO_FOUND);
        app_at_answer_cmd();
        AT_TRACE(1, "can not find handle function");
    }
    return;
}

AT_ERROE_CODE_T app_at_cmd_receive(AT_SOURCE_PATH_T source, const uint8_t *data, uint8_t len)
{
    AT_ERROE_CODE_T ret = AT_CMD_OK;
    uint8_t cmd_value[AT_MAX_RX_LEN] = {0};
    uint8_t cmd_data[AT_MAX_RX_LEN] = {0};
    uint8_t data_len= 0;
    uint8_t head_len = 0;

    if (data == NULL)
    {
        AT_TRACE(1, "%s data is null", __func__);
        return AT_CMD_DATA_NULL;
    }
    
    AT_TRACE(1, "%s source is %d, data is %s len is %d", __func__, source, data, len);
    if (AT_SOURCE_PATH_NULL == source || AT_SOURCE_PATH_MAX <= source)
    {
        AT_TRACE(1, "%s source data error ", __func__);
        return AT_CMD_PATH_ERROR;
    }

    memcpy(cmd_data, data, len);

    app_at_cmd_set_source(source);
    ret = app_at_cmd_analysis(cmd_data, len, cmd_value, &data_len, &head_len);
    AT_TRACE(1, "%s cmd data len:%d, ret:%d head_len:%d", __func__, data_len, ret, head_len);
    if(ret == AT_CMD_OK)
    {
        memset(at_tx_reply_data, 0, AT_MAX_RX_LEN);
#ifdef PRODUCT_BO1165
        app_factory_at_cmd_handler_with_param(cmd_value + head_len-1, data_len);
#else
        app_factory_at_cmd_handler_with_param(cmd_value + head_len, data_len);
#endif
    }

    return ret;
}



