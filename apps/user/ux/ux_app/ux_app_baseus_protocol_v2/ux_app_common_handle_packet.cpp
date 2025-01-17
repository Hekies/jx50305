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
#include "ux_sdk_adapt.h"
#include "system.h"
#include "ux_key.h"
#include "ux_bt.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

static const uint16_t common_crc16_tab_ccmp[256] = {0X0000, 0XC0C1, 0XC181, 0X0140, 0XC301, 0X03C0, 0X0280, 0XC241,
                                                    0XC601, 0X06C0, 0X0780, 0XC741, 0X0500, 0XC5C1, 0XC481, 0X0440, 0XCC01, 0X0CC0, 0X0D80, 0XCD41, 0X0F00, 0XCFC1,
                                                    0XCE81, 0X0E40, 0X0A00, 0XCAC1, 0XCB81, 0X0B40, 0XC901, 0X09C0, 0X0880, 0XC841, 0XD801, 0X18C0, 0X1980, 0XD941,
                                                    0X1B00, 0XDBC1, 0XDA81, 0X1A40, 0X1E00, 0XDEC1, 0XDF81, 0X1F40, 0XDD01, 0X1DC0, 0X1C80, 0XDC41, 0X1400, 0XD4C1,
                                                    0XD581, 0X1540, 0XD701, 0X17C0, 0X1680, 0XD641, 0XD201, 0X12C0, 0X1380, 0XD341, 0X1100, 0XD1C1, 0XD081, 0X1040,
                                                    0XF001, 0X30C0, 0X3180, 0XF141, 0X3300, 0XF3C1, 0XF281, 0X3240, 0X3600, 0XF6C1, 0XF781, 0X3740, 0XF501, 0X35C0,
                                                    0X3480, 0XF441, 0X3C00, 0XFCC1, 0XFD81, 0X3D40, 0XFF01, 0X3FC0, 0X3E80, 0XFE41, 0XFA01, 0X3AC0, 0X3B80, 0XFB41,
                                                    0X3900, 0XF9C1, 0XF881, 0X3840, 0X2800, 0XE8C1, 0XE981, 0X2940, 0XEB01, 0X2BC0, 0X2A80, 0XEA41, 0XEE01, 0X2EC0,
                                                    0X2F80, 0XEF41, 0X2D00, 0XEDC1, 0XEC81, 0X2C40, 0XE401, 0X24C0, 0X2580, 0XE541, 0X2700, 0XE7C1, 0XE681, 0X2640,
                                                    0X2200, 0XE2C1, 0XE381, 0X2340, 0XE101, 0X21C0, 0X2080, 0XE041, 0XA001, 0X60C0, 0X6180, 0XA141, 0X6300, 0XA3C1,
                                                    0XA281, 0X6240, 0X6600, 0XA6C1, 0XA781, 0X6740, 0XA501, 0X65C0, 0X6480, 0XA441, 0X6C00, 0XACC1, 0XAD81, 0X6D40,
                                                    0XAF01, 0X6FC0, 0X6E80, 0XAE41, 0XAA01, 0X6AC0, 0X6B80, 0XAB41, 0X6900, 0XA9C1, 0XA881, 0X6840, 0X7800, 0XB8C1,
                                                    0XB981, 0X7940, 0XBB01, 0X7BC0, 0X7A80, 0XBA41, 0XBE01, 0X7EC0, 0X7F80, 0XBF41, 0X7D00, 0XBDC1, 0XBC81, 0X7C40,
                                                    0XB401, 0X74C0, 0X7580, 0XB541, 0X7700, 0XB7C1, 0XB681, 0X7640, 0X7200, 0XB2C1, 0XB381, 0X7340, 0XB101, 0X71C0,
                                                    0X7080, 0XB041, 0X5000, 0X90C1, 0X9181, 0X5140, 0X9301, 0X53C0, 0X5280, 0X9241, 0X9601, 0X56C0, 0X5780, 0X9741,
                                                    0X5500, 0X95C1, 0X9481, 0X5440, 0X9C01, 0X5CC0, 0X5D80, 0X9D41, 0X5F00, 0X9FC1, 0X9E81, 0X5E40, 0X5A00, 0X9AC1,
                                                    0X9B81, 0X5B40, 0X9901, 0X59C0, 0X5880, 0X9841, 0X8801, 0X48C0, 0X4980, 0X8941, 0X4B00, 0X8BC1, 0X8A81, 0X4A40,
                                                    0X4E00, 0X8EC1, 0X8F81, 0X4F40, 0X8D01, 0X4DC0, 0X4C80, 0X8C41, 0X4400, 0X84C1, 0X8581, 0X4540, 0X8701, 0X47C0,
                                                    0X4680, 0X8641, 0X8201, 0X42C0, 0X4380, 0X8341, 0X4100, 0X81C1, 0X8081, 0X4040};

uint16_t ux_app_common_calc_crc16(const uint8_t *buf, uint32_t len)
{
    uint16_t cksum = 0xFFFF;
    uint8_t nTemp;
    while (len--)
    {
        nTemp = *buf++ ^ cksum;
        cksum >>= 8;
        cksum ^= common_crc16_tab_ccmp[nTemp];
    }
    return cksum;
}

bool ux_app_common_try_find_full_packet(const uint8_t *ptrData, uint16_t length, uint8_t *out_buf, uint16_t *full_packet_len)
{
    if (!ptrData || !out_buf || !full_packet_len)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet invalid param");
        return false;
    }

    // 最小包 Header (2) + Total Length (2) + Feature (1) + Function Code (1) + Block_len(1) + Target(1)  + CRC (2) = 10字节
    if (length < 10)
    {
        return false;
    }

    if (ptrData[0] == BASEUS_HEADER_1 && ptrData[1] == BASEUS_HEADER_2)
    {
        // 解析总长度(2Byte, 大端格式）
        uint16_t total_len = (ptrData[2] << 8) | ptrData[3];
        if (total_len > PAYLOAD_MAX_SIZE)
        {
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet packet too large (%d bytes)\n", total_len);
            return false;
        }

        // 检查本次接收到的数据是否足够这一个包
        if (length < total_len)
        {
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet not enough need %d, but have %d", total_len, length);
            return false;
        }

        // 如果足够，把整包拷贝出来
        memcpy(out_buf, ptrData, total_len);
        *full_packet_len = total_len;
        return true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet no sof match \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet not found full packet \n");
    return false;
}

bool ux_app_common_calc_checksum(const uint8_t *ptrData, uint16_t full_packet_len)
{
    if (!ptrData)
    {
        APP_LOG_DBG(0, "ux_app_common_calc_checksum invalid param");
        return false;
    }
    // CRC-16/MODBUS从 协议头(0x78,0x9C) 开始算, 直到 CRC 前2字节 小端传输
    uint16_t crc_index = full_packet_len - 2;

#if 0 // reserved
    uint16_t pktCRC = (ptrData[crc_index] | (ptrData[crc_index + 1] << 8)); //CRC-16(Modbus)
#endif
    uint16_t pktCRC = (ptrData[crc_index + 1] | (ptrData[crc_index] << 8)); // CRC-16(MSB-LSB)

    uint16_t calCRC = ux_app_common_calc_crc16(ptrData, crc_index); // 不含CRC本身
    if (calCRC != pktCRC)
    {
        APP_LOG_DBG(0, "ux_app_common_calc_checksum fail pktCRC=0x%04X calCRC=0x%04X", pktCRC, calCRC);
        return false;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_calc_checksum success pktCRC=0x%04X calCRC=0x%04X", pktCRC, calCRC);
        return true;
    }
}

bool ux_app_common_parse_blocks(common_packet_format *pkt, const uint8_t *ptrData)
{
    if (!pkt)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_blocks invalid param");
        return false;
    }

    memset(pkt, 0, sizeof(common_packet_format));

    // 解析头部 6字节
    pkt->header[0] = ptrData[0];                     // header[0] = 0x78
    pkt->header[1] = ptrData[1];                     // header[1] = 0x9C
    pkt->total_len = (ptrData[2] << 8) | ptrData[3]; // 数据总长度
    pkt->feature = ptrData[4];                       // 特征
    pkt->func_code = ptrData[5];                     // 功能码

    // 解析块
    pkt->block_count = 0;
    uint16_t offset = 6;                  // 从第一个块开始
    uint16_t endPos = pkt->total_len - 2; // 减去CRC

    while (offset < endPos)
    {
        // 防止块溢出
        if (pkt->block_count >= MAX_BLOCK_COUNT)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_blocks parse block exceed max!");
            break;
        }

        // 确保还有足够的字节来解析下一个块
        if ((offset + 1) > endPos)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_blocks parse block exceed!");
            break;
        }

        uint8_t blk_len = ptrData[offset++];
        if (offset + blk_len > endPos)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_blocks parse block length exceed!");
            break;
        }

        pkt->blocks[pkt->block_count].block_len = blk_len;
        pkt->blocks[pkt->block_count].target = ptrData[offset++];
        // set命令的value不为0 get命令的value为0
        pkt->blocks[pkt->block_count].value_len = (blk_len > 1) ? (blk_len - 1) : 0; // 块长度减去target长度就是value长度

        // 如果块内有数据，则复制到块的值字段
        if (pkt->blocks[pkt->block_count].value_len > 0)
        {
            memcpy(pkt->blocks[pkt->block_count].value,
                   &ptrData[offset],
                   pkt->blocks[pkt->block_count].value_len);
        }
        offset += pkt->blocks[pkt->block_count].value_len;

        // 打印每块的数据
        APP_LOG_DBG(0, "ux_app_common_parse_blocks block[%d] blk_len=%d target=0x%02x val_len=%d",
                    pkt->block_count, pkt->blocks[pkt->block_count].block_len, pkt->blocks[pkt->block_count].target, pkt->blocks[pkt->block_count].value_len);

        pkt->block_count++;
    }

    // 检查是否解析到预期的块数
    if (pkt->block_count == 0)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_blocks no block parsed!");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_common_parse_blocks parsed %d blocks", pkt->block_count);
    return true;
}

bool ux_app_common_handle_business(bt_bdaddr_t remote, common_packet_format *pkt)
{
    if (!pkt)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business invalid param");
        return false;
    }

    // 对pkt的每个块进行处理,根据每个块中的target和value进行处理
    bool handled = false;
    cmd_params params;
    ux_app_module_data_t ux_app_module_data;

    // 处理0XFF会修改pkt->block_count，所以需要保存原始的block_count
    uint8_t original_block_count = pkt->block_count;

    // 遍历每个块
    for (uint8_t i = 0; i < original_block_count; i++)
    {
        memset(&params, 0, sizeof(cmd_params));
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        // 解析payload给到module handler
        for (size_t j = 0; j < ux_app_parse_payload_func_handle_size; j++)
        {
            if (pkt->blocks[i].target == ux_app_parse_payload_func_handle[j].command)
            {
                if (!ux_app_parse_payload_func_handle[j].parse_payload_func(pkt->blocks[i].value, pkt->blocks[i].value_len, &params))
                {
                    APP_LOG_DBG(0, "ux_app_common_handle_business parse payload error\n");
                    return false;
                }
                handled = true;
            }
        }

        if (!handled)
        {
            APP_LOG_DBG(0, "ux_app_common_handle_business parse payload no handler for target:0x%02x\n", pkt->blocks[i].target);
            return false;
        }

        // 将params传递给module handle设置或者获取数据
        handled = false;
        for (size_t j = 0; j < ux_app_module_func_handle_size; j++)
        {
            if (pkt->blocks[i].target == ux_app_module_func_handle[j].event_id)
            {
                ux_app_module_func_handle[j].module_func_handle(remote, &params, &ux_app_module_data);
                handled = true;
                break;
            }
        }

        if (!handled)
        {
            APP_LOG_DBG(0, "ux_app_common_handle_business get data no handler for target:0x%02x\n", pkt->blocks[i].target);
            return false;
        }

        // 从module handler获取数据后，回到协议进行组包，这里可能存在多个块或者一个块
        handled = false;
        for (size_t j = 0; j < ux_app_common_build_func_handle_size; j++)
        {
            if (pkt->blocks[i].target == ux_app_common_build_func_handle[j].event_id)
            {
                ux_app_common_build_func_handle[j].build_func_handle(remote, pkt, &ux_app_module_data);
                handled = true;
                break;
            }
        }

        if (!handled)
        {
            APP_LOG_DBG(0, "ux_app_common_handle_business build rsp no handler for target:0x%02x\n", pkt->blocks[i].target);
            return false;
        }
    }

    return true;
}

bool ux_app_common_build_rsp(common_packet_format *pkt, uint8_t *out_buf, uint16_t *response_len)
{
    if (pkt == NULL || out_buf == NULL || response_len == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp invalid parameters\n");
        return false;
    }

    // 构建响应包
    uint8_t tempBuf[PAYLOAD_MAX_SIZE] = {0};
    uint16_t total_len = 0;

    // 1. 设置协议头
    tempBuf[0] = BASEUS_HEADER_1; // 0x78
    tempBuf[1] = BASEUS_HEADER_2; // 0x9C

    // 2. 暂时留出位置设置 Total Length，后续填入
    tempBuf[2] = 0x00;
    tempBuf[3] = 0x00;

    // 3. 设置 Feature 和 Function Code
    tempBuf[4] = pkt->feature;   // 特征
    tempBuf[5] = pkt->func_code; // 功能码

    // 4. 拷贝数据块，从第6个字节开始
    uint16_t offset = 6;

    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        if (offset + 2 + pkt->blocks[i].value_len > PAYLOAD_MAX_SIZE)
        {
            APP_LOG_DBG(0, "ux_app_common_build_rsp block %d offset:%d value_len:%d exceeds PAYLOAD_MAX_SIZE\n", i, offset, pkt->blocks[i].value_len);
            return false;
        }

        tempBuf[offset++] = pkt->blocks[i].block_len;
        tempBuf[offset++] = pkt->blocks[i].target;
        if (pkt->blocks[i].value_len > 0)
        {
            memcpy(&tempBuf[offset], pkt->blocks[i].value, pkt->blocks[i].value_len);
            offset += pkt->blocks[i].value_len;
        }
    }

    // 5. 计算 Total Length
    // Total Length = Header (2) + Total Length (2) + Feature (1) + Function Code (1) + Blocks + CRC (2)
    total_len = 2 + 2 + 1 + 1 + (offset - 6) + 2;

    // 填入 Total Length (大端格式)
    tempBuf[2] = (uint8_t)((total_len >> 8) & 0xFF);
    tempBuf[3] = (uint8_t)(total_len & 0xFF);

    // 6. 计算 CRC
    // CRC 计算范围：从协议头 (包含) 到数据块结束 (不包含 CRC)
    uint16_t crc = ux_app_common_calc_crc16(tempBuf, offset);
    if (offset + 2 > PAYLOAD_MAX_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp CRC exceeds PAYLOAD_MAX_SIZE\n");
        return false;
    }

#if 0 // reserved
    // CRC-16(Modbus)
    tempBuf[offset++] = (uint8_t)(crc & 0xFF);
    tempBuf[offset++] = (uint8_t)((crc >> 8) & 0xFF);
#endif
    // CRC-16(MSB-LSB)
    tempBuf[offset++] = (uint8_t)((crc >> 8) & 0xFF);
    tempBuf[offset++] = (uint8_t)(crc & 0xFF);

    // 7. 拷贝到out_buf
    *response_len = total_len;
    memcpy(out_buf, tempBuf, *response_len);

    APP_LOG_DBG(0, "ux_app_common_build_rsp response_len:%d block_count:%d\n", *response_len, pkt->block_count);
    return true;
}

void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bool ret = false;
    uint8_t full_packet[PAYLOAD_MAX_SIZE];
    uint8_t response_packet[PAYLOAD_MAX_SIZE];
    uint16_t full_packet_len = 0;
    uint16_t response_len = 0;
    common_packet_format pkt;

    // 1. 尝试找到完整的一包
    ret = ux_app_common_try_find_full_packet(ptrData, length, full_packet, &full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet not found full packet\n");
        return;
    }

    // 2. 检查checksum
    ret = ux_app_common_calc_checksum(full_packet, full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet checksum error\n");
        return;
    }

    // 3. 解析块
    ret = ux_app_common_parse_blocks(&pkt, full_packet);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet parse blocks error\n");
        return;
    }

    // 4. 处理业务逻辑
    ret = ux_app_common_handle_business(remote, &pkt);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet handle business error\n");
        return;
    }

    // 5. 构建响应包
    ret = ux_app_common_build_rsp(&pkt, response_packet, &response_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet build response error\n");
        return;
    }

    // 6. 发送整包数据
    ret = ux_app_protocol_manager_send_data(remote, response_packet, response_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet send response error\n");
        return;
    }
}

bool ux_app_common_notify_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_battery_level \n");
    bt_bdaddr_t remote;
    uint16_t full_packet_len = 0;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        common_packet_format pkt;
        ux_app_module_data_t ux_app_module_data;

        pkt.block_count = 1;

        ux_app_module_handle_get_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_battery_level(remote, &pkt, &ux_app_module_data);

        uint8_t response_packet[PAYLOAD_MAX_SIZE];
        ux_app_common_build_rsp(&pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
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
        ux_app_module_data_t ux_app_module_data;

        pkt.block_count = 1;

        ux_app_module_handle_get_anc_mode(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_anc_mode(remote, &pkt, &ux_app_module_data);

        uint8_t response_packet[PAYLOAD_MAX_SIZE];
        ux_app_common_build_rsp(&pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

// 关闭助眠模式
void ux_app_common_stop_sleep_mode(void)
{
    APP_LOG_DBG(0, "ux_app_common_stop_sleep_mode \n");

    uint8_t device_id = ux_bt_audio_get_device_for_user_action();
    struct BT_DEVICE_T *curr_device = ux_bt_get_device(device_id);

    if (curr_device->a2dp_play_pause_flag)
    {
        ux_a2dp_handleKey(AVRCP_KEY_PAUSE);
    }
}
