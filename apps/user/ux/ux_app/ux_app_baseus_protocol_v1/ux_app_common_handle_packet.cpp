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
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_common_handle_packet.cpp*/
/*brief: 业务层用于处理数据包 主动处理（电量主动上报）和被动处理（app下发命令）*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_conn.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_public.h"
#include "ux_app_common_init.h"

static ux_app_module_data_t ux_app_module_data = {0};

bool ux_app_common_try_find_full_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length, uint8_t *out_buf, uint16_t *full_packet_len)
{
    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet \n");
    // DUMP8("0x%02x ", ptrData, length);

    // 基本参数检查
    if (ptrData == NULL || out_buf == NULL || full_packet_len == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet invalid parameters \n");
        return false;
    }

    // 贝思协议最小一包为2字节
    if (length < 2)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet length < 2, no full packet\n");
        return false;
    }

    // 检查前缀
    uint8_t prefix = ptrData[0];
    if (prefix == SOF_RECV_CMD)
    {

        // 将数据拷贝到 out_buf 得到完整一包数据 包含1字节sof/1字节command/不定长payload
        memcpy(out_buf, ptrData, length);
        *full_packet_len = length;

        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet found full packet total_len:%d\n", length);
        return true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet no sof match \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet no full packet\n");
    return false;
}

bool ux_app_common_calc_checksum(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t full_packet_len)
{
    APP_LOG_DBG(0, "ux_app_common_calc_checksum no need to do \n");
    return true;
}

bool ux_app_common_handle_business(bt_bdaddr_t remote, uint8_t *ptrData, uint16_t *full_packet_len)
{
    if (ptrData == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business invalid parameters\n");
        return false;
    }

    // 将数据还原为common_packet_format进行处理
    common_packet_format pkt;
    pkt.sof = ptrData[0];
    pkt.command = ptrData[1];
    pkt.payload_len = *full_packet_len - 2; // payload长度
    memcpy(pkt.payload, &ptrData[2], pkt.payload_len);

    APP_LOG_DBG(0, "ux_app_common_handle_business cmd:0x%02x \n", pkt.command);

    // 到module handler 根据command获取相关的data
    bool handled = false;
    cmd_params params;

    // 解析payload给到module handler
    for (size_t i = 0; i < ux_app_parse_payload_func_handle_size; i++)
    {
        if (pkt.command == ux_app_parse_payload_func_handle[i].command)
        {
            if(!ux_app_parse_payload_func_handle[i].parse_payload_func(pkt.payload, pkt.payload_len, &params))
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business parse payload error\n");
                return false;
            }
            handled = true;
        }
    }

    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business parse payload no handler for cmd:0x%02x\n", pkt.command);
        return false;
    }

    // 将params传递给module handle设置或者获取数据
    handled = false;
    for (size_t i = 0; i < ux_app_module_func_handle_size; i++)
    {
        if (pkt.command == ux_app_module_func_handle[i].event_id)
        {
            ux_app_module_func_handle[i].module_func_handle(remote, &params, &ux_app_module_data);
            handled = true;
            break;
        }
    }

    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business get data no handler for cmd:0x%02x\n", pkt.command);
        return false;
    }

    // DUMP8("0x%02x ", ux_app_module_data.module_data, ux_app_module_data.len);

    // 从module handler获取数据后，回到协议进行组包
    handled = false;
    for (size_t i = 0; i < ux_app_common_build_func_handle_size; i++)
    {
        if (pkt.command == ux_app_common_build_func_handle[i].event_id)
        {
            ux_app_common_build_func_handle[i].build_func_handle(remote, &pkt, &ux_app_module_data);
            handled = true;
            break;
        }
    }

    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business build packet no handler for cmd:0x%02x\n", pkt.command);
        return false;
    }

    // 将处理后的pkt写回ptrData，不计算CRC，在build_rsp时计算如果协议存在CRC计算

    ptrData[0] = pkt.sof;
    ptrData[1] = pkt.command;
    ptrData[2] = pkt.payload_len & 0xFF;        // 低字节
    ptrData[3] = (pkt.payload_len >> 8) & 0xFF; // 高字节

    *full_packet_len = pkt.payload_len + 4; // payload_len经过处理后可能会变化
    memcpy(&ptrData[4], pkt.payload, pkt.payload_len);

    APP_LOG_DBG(0, "ux_app_common_handle_business handled packet total_len:%d\n", *full_packet_len);
    // DUMP8("0x%02x ", ptrData, *full_packet_len);

    return true;
}

bool ux_app_common_build_rsp(bt_bdaddr_t remote, common_packet_format *ptrData, uint16_t *full_packet_len)
{
    if (ptrData == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp invalid parameters\n");
        return false;
    }

    common_packet_format *pkt = (common_packet_format *)ptrData;

    // 构建响应包
    uint8_t tempBuf[PAYLOAD_MAX_SIZE] = {0};
    tempBuf[0] = SOF_SEND_RSP;                           // sof
    tempBuf[1] = pkt->command;                           // command
    memcpy(&tempBuf[2], pkt->payload, pkt->payload_len); // payload
    *full_packet_len = pkt->payload_len + 2;             // 1字节SOF +1字节Cmd +变长Payload

    // 拷贝回ptrData
    memset(ptrData, 0, *full_packet_len);
    memcpy(ptrData, tempBuf, *full_packet_len);

    APP_LOG_DBG(0, "ux_app_common_build_rsp full_packet_len:%d \n", *full_packet_len);
    // DUMP8("0x%02x ", ptrData, *full_packet_len);

    return true;
}

void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bool ret = false;
    uint8_t full_packet[PAYLOAD_MAX_SIZE];
    uint16_t full_packet_len = 0;

    // 1.尝试找到完整的一包
    ret = ux_app_common_try_find_full_packet(remote, ptrData, length, full_packet, &full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet not found full packet\n");
        return;
    }

    // 2.检查checksum 传入length
    ret = ux_app_common_calc_checksum(remote, full_packet, full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet checksum error\n");
        return;
    }

    // 3.处理业务逻辑 具体的业务处理返回的长度不一
    ret = ux_app_common_handle_business(remote, full_packet, &full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet handle business error\n");
        return;
    }

    // 4.如果经过业务处理后没有填充payload 则不需要发送
    if (full_packet_len == 0)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet full_packet_len is 0\n");
        return;
    }

    // 5.构建响应包 主要是填充SOF和Command 有必要的话计算CRC
    ret = ux_app_common_build_rsp(remote, (common_packet_format *)full_packet, &full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet build response error\n");
        return;
    }

    // 6.发送整包数据
    ret = ux_app_protocol_manager_send_data(remote, full_packet, full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet send response error\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_common_parse_packet send response success \n");
}

bool ux_app_common_notify_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_battery_level \n");
    bt_bdaddr_t remote;
    uint16_t full_packet_len = 0;
    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        common_packet_format pkt;

        ux_app_module_handle_get_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_battery_level(remote, &pkt, &ux_app_module_data);
        ux_app_common_build_rsp(remote, &pkt, &full_packet_len);

        DUMP8("0x%02x ", (uint8_t *)&pkt, full_packet_len);
        return ux_app_protocol_manager_send_data(remote, (uint8_t *)&pkt, full_packet_len);
    } 
    else
    {
        return false;
    }
}

bool ux_app_common_notify_anc_mode(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_anc_mode \n");
    bt_bdaddr_t remote;
    uint16_t full_packet_len = 0;
    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        common_packet_format pkt;

        ux_app_module_handle_get_anc_mode(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_anc_mode(remote, &pkt, &ux_app_module_data);
        ux_app_common_build_rsp(remote, &pkt, &full_packet_len);

        DUMP8("0x%02x ", (uint8_t *)&pkt, full_packet_len);
        return ux_app_protocol_manager_send_data(remote, (uint8_t *)&pkt, full_packet_len);
    } 
    else
    {
        return false;
    }
}