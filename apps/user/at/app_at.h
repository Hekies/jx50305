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
#ifndef __APP_AT_H__
#define __APP_AT_H__

#include <stdio.h>
#include "user_debug.h"
#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif


extern uint8_t at_tx_reply_data[];
#ifdef PRODUCT_BO1165
#define APP_AT_CMD_RSP(fmt,...) sprintf((char *)at_tx_reply_data, (const char *)fmt, ##__VA_ARGS__)
#endif

#define AT_DEBUG_OPEN

#ifdef AT_DEBUG_OPEN
#define AT_TRACE(n, s, ...)      USER_TRACE(n, "[AT]" s, ##__VA_ARGS__)
#else
#define AT_TRACE(...)
#endif

#define AT_MAX_TX_LEN      512          
#define AT_MAX_RX_LEN      256 

extern uint8_t at_rx_receive_data[AT_MAX_RX_LEN];

typedef enum {
    AT_SOURCE_PATH_NULL = 0,
    AT_SOURCE_PATH_UART,
    AT_SOURCE_PATH_SPP,
    AT_SOURCE_PATH_MAX,
} AT_SOURCE_PATH_T;

#if defined(PRODUCT_NT24232) || defined(PRODUCT_NT24241)
#define L_AND_R_AT_CMD_HEAD      "NT^"                 // AT指令头
#define L_AT_CMD_HEAD            "LNT^"                // AT指令头
#define R_AT_CMD_HEAD            "RNT^"                // AT指令头
#else
#define L_AND_R_AT_CMD_HEAD      "AT^"                 // AT指令头
#define L_AT_CMD_HEAD            "LAT^"                // AT指令头
#define R_AT_CMD_HEAD            "RAT^"                // AT指令头
#endif
#define IS_SET_CMD       "="                //AT指令设置类
#define IS_GET_CMD        "?"                //AT指令获取类

#define AT_REPLY_OK           "\r\nOK\r\n"       
#define AT_REPLY_ERROR        "\r\nERROR\r\n"   
#define AT_REPLY_PENDING        "\r\nPENDING\r\n"  
#define AT_REPLY_NOFOUND        "\r\nNOFOUND\r\n"  

#define AT_REPLY_LINE_BREAK        "\r\n"  

typedef enum
{
    AT_CMD_NULL = 0,
    AT_CMD_READ,
    AT_CMD_WRITE,
#ifdef PRODUCT_BO1165
    AT_CMD_EXE,
#endif
} AT_OPERATE_T;

typedef enum
{
    AT_CMD_REPLY_OK = 0,
    AT_CMD_REPLY_ERROR,
    AT_CMD_REPLY_PENDING,
    AT_CMD_REPLY_NO_FOUND,
} AT_REPLY_T;

typedef enum
{
    AT_CMD_OK = 0,
    AT_CMD_INVALID_DATA,
    AT_CMD_PATH_ERROR,
    AT_CMD_EAR_ERROR,
    AT_CMD_DATA_NULL,
#ifdef PRODUCT_BO1165
    AT_CMD_LEN_LIMIT,
    AT_CMD_OLD,
#endif
} AT_ERROE_CODE_T;

typedef void (*factory_at_function_handle_with_param)(uint8_t *, unsigned char);
typedef struct
{
    const char* string;
    factory_at_function_handle_with_param function;
} factory_at_handle_t_p;


AT_ERROE_CODE_T app_at_cmd_receive(AT_SOURCE_PATH_T source, const uint8_t *data, uint8_t len);
void app_at_cmd_set_write_read(uint8_t type);
void app_at_write_cmd_reply(AT_REPLY_T ret);
uint8_t app_at_cmd_get_write_read(void);
void app_at_read_cmd_str_reply(const char *cmd_str,const char *str, AT_REPLY_T ret);
void app_at_read_cmd_int_reply(const char *cmd_str,const int data, AT_REPLY_T ret);
AT_SOURCE_PATH_T app_at_cmd_get_source(void);
int app_at_atoi(char *str);
char* app_at_get_tx_reply_data(void);
char* app_at_atoi_special_char(const char *str, const char c, unsigned int * const index);
bool app_at_cmp(char *cmpbuf, const char *srcbuf, uint8_t len);
void app_at_cmd_set_reply_status(bool flag);
void app_at_answer_cmd();
void app_at_answer_cmd_hex(int len);
uint16_t at_crc16(const uint8_t *buffer, uint32_t size);
void app_at_get_tx_reply_data_temp(uint8_t count, uint8_t value);
void app_at_tx_reply_dump(void);
void app_at_tx_reply_dump_hex(int len);
void at_string_to_number(const char *str, uint8_t *out_buf);
#ifdef BOX_V3_BASEUS
void app_at_cmd_set_source(uint8_t type);
#endif
#ifdef PRODUCT_BO1165
u8 app_at_cmd_get_user (void);
void app_at_cmd_set_user (u8 user);
#endif

#ifdef __cplusplus
}
#endif

#endif

