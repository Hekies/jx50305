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
#include "app_ibrt_customif_cmd.h"
#include "adapter_audio.h"
#include "bts_tws_if.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"
#if defined(PRODUCT_PM136)
#include "ux_main.h"
#endif
static bool g_validator_inited = false;
static common_receive_queue_t common_receive_queue = {0};
static uint8_t g_response_temp_buf[PAYLOAD_MAX_SIZE];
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

// 清空队列
void ux_app_common_queue_clear(void)
{
    common_receive_queue.head = 0;
    common_receive_queue.tail = 0;
    common_receive_queue.size = 0;
}

// 从队列中移除数据
void ux_app_common_queue_remove_data(uint16_t length)
{
    if (length > common_receive_queue.size)
    {
        length = common_receive_queue.size; // 防止溢出
    }

    common_receive_queue.head = (common_receive_queue.head + length) % RECEIVE_QUEUE_SIZE;
    common_receive_queue.size -= length;

    APP_LOG_DBG(0, "ux_app_common_queue_remove_data Removed %d bytes from queue, remaining: %d", length, common_receive_queue.size);
}

// 添加数据到队列
bool ux_app_common_queue_add_data(const uint8_t *data, uint16_t length)
{
    // 检查输入参数
    if (data == NULL || length == 0)
    {
        APP_LOG_DBG(0, "ux_app_common_queue_add_data Invalid input parameters");
        return false;
    }

    // 检查队列空间是否足够
    if (common_receive_queue.size + length > RECEIVE_QUEUE_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_queue_add_data Queue overflow: %d + %d > %d", common_receive_queue.size, length, RECEIVE_QUEUE_SIZE);

        // OTA模式下请求重传
        if (g_ota_info.is_ota_transfer)
        {
            /* 修改部分: 保留最后处理的包信息不变，只清理一部分队列数据 */
            uint16_t keep_size = RECEIVE_QUEUE_SIZE / 4;
            if (common_receive_queue.size > keep_size)
            {
                uint16_t remove_size = common_receive_queue.size - keep_size;
                ux_app_common_queue_remove_data(remove_size);
                APP_LOG_DBG(0, "ux_app_common_queue_add_data Partially cleared queue during OTA: removed %d bytes, preserved %d bytes", remove_size, keep_size);
            }

            ux_app_common_ota_transfer_fail();
            APP_LOG_DBG(0, "ux_app_common_queue_add_data OTA transfer in progress, requesting retransmission due to queue overflow");
            return false;
        }
        else
        {
            // 非OTA模式下清空整个队列
            ux_app_common_queue_clear();
            APP_LOG_DBG(0, "ux_app_common_queue_add_data Cleared entire queue (not in OTA mode)");
            return false;
        }
    }

    // 将数据添加到队列
    for (uint16_t i = 0; i < length; i++)
    {
        common_receive_queue.buffer[common_receive_queue.tail] = data[i];
        common_receive_queue.tail = (common_receive_queue.tail + 1) % RECEIVE_QUEUE_SIZE;
    }

    common_receive_queue.size += length;
    APP_LOG_DBG(0, "ux_app_common_queue_add_data Added %d bytes to queue, total size: %d", length, common_receive_queue.size);
    return true;
}

// 从队列中读取数据但不移除
bool ux_app_common_queue_peek_data(uint8_t *buffer, uint16_t offset, uint16_t length)
{
    if (offset + length > common_receive_queue.size)
    {
        // 请求的数据超出队列大小
        APP_LOG_DBG(0, "ux_app_common_queue_peek_data Requested data exceeds queue size: %d + %d > %d", offset, length, common_receive_queue.size);
        return false;
    }

    uint16_t read_pos = (common_receive_queue.head + offset) % RECEIVE_QUEUE_SIZE;
    for (uint16_t i = 0; i < length; i++)
    {
        buffer[i] = common_receive_queue.buffer[read_pos];
        read_pos = (read_pos + 1) % RECEIVE_QUEUE_SIZE;
    }

    return true;
}

bool ux_app_common_try_find_full_packet(const uint8_t *ptrData, uint16_t length, uint8_t *out_buf, uint16_t *full_packet_len)
{
    if (!out_buf || !full_packet_len)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Invalid parameters");
        return false;
    }

    uint16_t queue_offset = 0;
    uint8_t temp_buf[4];

    // 队列中的数据不足以构成一个最小包(10字节)
    if (common_receive_queue.size < 10)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Queue no more data quit loop: %d bytes", common_receive_queue.size);
        return false;
    }

    while (queue_offset < common_receive_queue.size - 1)
    {
        if (!ux_app_common_queue_peek_data(temp_buf, queue_offset, 2))
        {
            break;
        }

        if (temp_buf[0] == BASEUS_HEADER_1 && temp_buf[1] == BASEUS_HEADER_2)
        {
            // 找到包头，检查是否有完整的长度字段
            if (queue_offset + 4 > common_receive_queue.size)
            {
                // 长度字段不完整
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Found header but length field incomplete");
                return false;
            }

            // 获取包长度
            ux_app_common_queue_peek_data(temp_buf, queue_offset + 2, 2);
            uint16_t packet_len = (temp_buf[0] << 8) | temp_buf[1];

            // 验证包长度的合理性
            if (packet_len < 10 || packet_len > (11 + OTA_BUFFER_SIZE_MAX))
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Invalid packet length: %d", packet_len);

                // 移除这个无效包头，继续寻找
                queue_offset += 2;
                continue;
            }

            // 检查队列中是否有足够的数据
            if (queue_offset + packet_len > common_receive_queue.size)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Incomplete packet: %d/%d bytes", common_receive_queue.size - queue_offset, packet_len);
                return false;
            }

            // 在等待重传3秒期间 不断检查接收到的包是否是期望的包
            if (g_ota_info.is_need_resend)
            {
                uint8_t func_code = 0;
                uint8_t is_left_side = 0;
                uint8_t packet_num_h = 0;
                uint8_t packet_num_l = 0;

                // 确保数据长够解析包头和包号
                if (queue_offset + 9 <= common_receive_queue.size)
                {
                    ux_app_common_queue_peek_data(&func_code, queue_offset + 5, 1);

                    if (func_code == FUNC_CODE_OTA)
                    {
                        ux_app_common_queue_peek_data(&is_left_side, queue_offset + 6, 1);
                        ux_app_common_queue_peek_data(&packet_num_h, queue_offset + 7, 1);
                        ux_app_common_queue_peek_data(&packet_num_l, queue_offset + 8, 1);

                        uint16_t current_packet_num = (packet_num_h << 8) | packet_num_l;
                        uint16_t expected_packet_num = (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l;
                        expected_packet_num++;

                        // 判断这个包是否是我们期望的
                        if (current_packet_num != expected_packet_num || is_left_side != g_ota_info.is_left_side)
                        {
                            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Ignoring unexpected OTA packet: got=%d, expected=%d", current_packet_num, expected_packet_num);

                            // 跳过这个包，继续查找
                            queue_offset += packet_len;
                            continue;
                        }
                        else
                        {
                            // 找到了期望的包，取消超时重传
                            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Found expected OTA packet: %d", current_packet_num);
                            user_timer_ctrl_stop((uint32_t)ux_app_common_ota_retransmit_timeout);
                            g_ota_info.is_need_resend = false;
                        }
                    }
                }
            }

            // 从队列中提取完整包
            ux_app_common_queue_peek_data(out_buf, queue_offset, packet_len);
            *full_packet_len = packet_len;

            // 检查CRC
            uint16_t crc_index = packet_len - 2;
            uint16_t crc_in_packet = (out_buf[crc_index + 1]) | (out_buf[crc_index] << 8); // CRC-16(MSB-LSB)
            uint16_t calc_crc = ux_app_common_calc_crc16(out_buf, packet_len - 2);
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet crc_in_packet: 0x%04X calc_crc: 0x%04X", crc_in_packet, calc_crc);

            // 模拟第4包CRC错误触发重传
#if TEST_RETRANSMIT
            static bool test_enabled = true;
            static bool packet4_failed = false;

            // 检查是否是OTA包
            bool is_ota_packet = (out_buf[5] == FUNC_CODE_OTA);
            uint16_t packet_num = 0;

            if (is_ota_packet && packet_len > 8)
            {
                uint8_t packet_num_h = out_buf[7];
                uint8_t packet_num_l = out_buf[8];
                packet_num = (packet_num_h << 8) | packet_num_l;

                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Processing OTA packet %d", packet_num);
            }

            if (test_enabled && is_ota_packet && packet_num == 3 && !packet4_failed)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet TEST: Simulating CRC fail for packet 00 03");
                packet4_failed = true;

                if (g_ota_info.is_ota_transfer && !g_ota_info.is_need_resend)
                {
                    ux_app_common_ota_transfer_fail();
                    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet TEST: Requested for packet 00 03");
                }

                ux_app_common_queue_remove_data(queue_offset + packet_len); // 将这个包从队列中移除
                return false;
            }
#endif

            if (crc_in_packet != calc_crc)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet CRC check failed: 0x%04X != 0x%04X", crc_in_packet, calc_crc);

                // OTA过程中如遇CRC错误，请求重传
                if (out_buf[5] == FUNC_CODE_OTA && g_ota_info.is_ota_transfer)
                {
                    ux_app_common_ota_transfer_fail();
                    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet OTA packet CRC failed, requesting retransmission");
                }

                // 从队列中移除这个损坏的包
                ux_app_common_queue_remove_data(queue_offset + packet_len);
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Removed corrupted packet from queue, length: %d", packet_len);
                queue_offset = 0; // 重置偏移量以从新的队列头开始

                continue;
            }

#if TEST_RETRANSMIT
            if (is_ota_packet && packet_num == 3 && packet4_failed)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet TEST: Retransmitted packet 00 03 passed CRC check");
                test_enabled = false; // 模拟第4包校验失败测试完成
            }
#endif

            // 找到有效包，从队列中移除
            ux_app_common_queue_remove_data(queue_offset + packet_len);
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Successfully extracted packet: %d bytes", packet_len);
            return true;
        }

        // 未找到包头，继续查找
        queue_offset++;
    }

    // 未找到完整包
    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet No complete packet found in queue");

    if (common_receive_queue.size > RECEIVE_QUEUE_SIZE / 2)
    {
        // 移除一部分数据，防止队列积压
        ux_app_common_queue_remove_data(RECEIVE_QUEUE_SIZE / 4);
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet Discarded queue data to prevent overflow");
    }
    return false;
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
        // 表示是ota升级数据包 特殊处理
        if (pkt->func_code == 0x1B)
        {
#if 0 // reserved 用于调试
            // dump原始数据
            if (ptrData[8] <= 4)
            {
                APP_LOG_DBG(0, "ux_app_common_parse_blocks First packet data (first 512 bytes):");

                // 计算要dump的实际大小（不超过512字节，不超过实际数据长度）
                uint32_t dump_size = pkt->total_len;

                // 每16字节为一组进行dump
                for (uint32_t offset = 0; offset < dump_size; offset += 16)
                {
                    uint32_t line_size = ((offset + 16) <= dump_size) ? 16 : (dump_size - offset);
                    APP_LOG_DBG(0, "ux_app_common_parse_blocks Data[%03d-%03d]:", offset, offset + line_size - 1);
                    DUMP8("%02x ", &ptrData[offset], line_size);
                }
            }
#endif

            memcpy(pkt->ota_buffer, &ptrData[offset], endPos - offset);
            pkt->ota_buffer_len = endPos - offset;

            pkt->blocks[pkt->block_count].block_len = 0; // ota升级数据包固定长度
            pkt->blocks[pkt->block_count].target = 0x1B;
            memset(pkt->blocks[pkt->block_count].value, 0, BLOCK_LEN_MAX);
            pkt->blocks[pkt->block_count].value_len = 0;

            pkt->block_count++;

            APP_LOG_DBG(0, "ux_app_common_parse_blocks ota upgrade packet ota_buffer_len:%d \n", pkt->ota_buffer_len);

            break;
        }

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

//app下发数据耳机进行接收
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

        // 从耳直接忽略OTA升级流程，状态和数据包均等待主耳同步
        if ((pkt->blocks[i].target == SEND_FIRMWARE_SIZE_VERSION_EVENT ||
             pkt->blocks[i].target == FIRMWARE_TRANSFER_PROGRESS_EVENT ||
             pkt->blocks[i].target == FIRMWARE_TRANSFER_FINISH_EVENT) &&
            bt_get_tws_role() == TWS_SLAVE_ROLE)
        {
            APP_LOG_DBG(0, "OTA_MGR Slave ear ignoring direct OTA message from SPP/GATT: %d", pkt->blocks[i].target);
            return true;
        }

        memset(&params, 0, sizeof(cmd_params));
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        // 解析payload给到module handler
        for (size_t j = 0; j < ux_app_parse_payload_func_handle_size; j++)
        {
            if (pkt->blocks[i].target == ux_app_parse_payload_func_handle[j].command)
            {
                // 单独处理0x1b的ota升级数据包
                if (pkt->blocks[i].target == 0x1B)
                {

                    if (!ux_app_parse_payload_func_handle[j].parse_payload_func(pkt->ota_buffer, pkt->ota_buffer_len, &params))
                    {
                        APP_LOG_DBG(0, "ux_app_common_handle_business parse payload error\n");
                        return false;
                    }
                    handled = true;
                    break;
                }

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

        // 如果耳机可以执行OTA升级，不需要马上回复APP；如果不能执行，则必须回复APP
        if (pkt->blocks[i].target == SEND_FIRMWARE_SIZE_VERSION_EVENT)
        {
            ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)ux_app_module_data.module_data;

            if (ota_info->is_success && !ota_info->need_reply_app)
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business skip reply for SEND_FIRMWARE_SIZE_VERSION, can execute OTA");
                return false;
            }

            APP_LOG_DBG(0, "ux_app_common_handle_business need reply for SEND_FIRMWARE_SIZE_VERSION, cannot execute OTA");
        }

        // 对于OTA传输包，需要根据need_reply_app字段判断是否需要回复 正常处理的包不回复可以加快处理速度 减小发包间隔
        if (pkt->blocks[i].target == FIRMWARE_TRANSFER_PROGRESS_EVENT)
        {
            ux_app_ota_info_t *ota_info = (ux_app_ota_info_t *)ux_app_module_data.module_data;

            if (!ota_info->need_reply_app)
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business skip reply for OTA packet=%d", (ota_info->packet_num_h << 8) | ota_info->packet_num_l);
                return true;
            }
        }

        // 对于SET_DEVICE_CONNECT_STATE_EVENT，根据need_reply字段判断是否需要回复
        if (pkt->blocks[i].target == SET_DEVICE_CONNECT_STATE_EVENT)
        {
            ux_app_device_connect_state_t *device_connect_state = (ux_app_device_connect_state_t *)ux_app_module_data.module_data;

            if (!device_connect_state->need_reply)
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business skip reply for SET_DEVICE_CONNECT_STATE %d",
                            device_connect_state->operation_type);
                return true;
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business need reply for SET_DEVICE_CONNECT_STATE %d",
                            device_connect_state->operation_type);
            }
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

    if (pkt->block_count > MAX_BLOCK_COUNT)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp: Too many blocks: %d", pkt->block_count);
        return false;
    }

    uint16_t estimated_size = 6;
    for (uint8_t i = 0; i < pkt->block_count; i++)
    {
        estimated_size += 2 + pkt->blocks[i].value_len;
    }
    estimated_size += 2;

    if (estimated_size > PAYLOAD_MAX_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp: Estimated size too large: %d", estimated_size);
        return false;
    }

    // 构建响应包
    // uint8_t tempBuf[PAYLOAD_MAX_SIZE] = {0};
    uint8_t *tempBuf = g_response_temp_buf;//使用全局变量，减少内存占用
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
        // 单独处理0x1b的ota升级数据包
        if (pkt->blocks[i].target == 0x1B)
        {
            memcpy(&tempBuf[offset], pkt->blocks[i].value, pkt->blocks[i].value_len);
            offset += pkt->blocks[i].value_len;
            break;
        }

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
    uint16_t full_packet_len = 0;
    common_packet_format pkt;
    uint8_t response_packet[PAYLOAD_MAX_SIZE];
    uint16_t response_len = 0;

    // 1.将接收到的数据添加到队列
    ret = ux_app_common_queue_add_data(ptrData, length);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet Failed to add data to queue");
        return;
    }

    // 2.循环处理队列中的所有完整包
    while (ux_app_common_try_find_full_packet(NULL, 0, full_packet, &full_packet_len))
    {
        // 3.解析包块结构
        ret = ux_app_common_parse_blocks(&pkt, full_packet);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet Failed to parse packet blocks");
            continue; // 继续处理下一个包
        }

        // 4.处理业务逻辑
        ret = ux_app_common_handle_business(remote, &pkt);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet Failed to handle business logic");
            continue;
        }

        // 5.检查是否是OTA数据包且不需要回复
        if (pkt.blocks[0].target == FIRMWARE_TRANSFER_PROGRESS_EVENT && pkt.func_code == FUNC_CODE_OTA)
        {
            if (!g_ota_info.need_reply_app)
            {
                APP_LOG_DBG(0, "ux_app_common_parse_packet Skipping reply for OTA packet=%d", (g_ota_info.packet_num_h << 8) | g_ota_info.packet_num_l);
                continue;
            }
        }

        if (pkt.blocks[0].target == FIRMWARE_TRANSFER_FINISH_EVENT)
        {
            if (!g_ota_info.need_reply_app)
            {
                APP_LOG_DBG(0, "ux_app_common_parse_packet master wait for slave result \n");
                continue;
            }
        }

        // 检查是否是SET_DEVICE_CONNECT_STATE事件且不需要回复
        if (pkt.blocks[0].target == SET_DEVICE_CONNECT_STATE_EVENT)
        {
            if (!g_device_connect_state.need_reply)
            {
                APP_LOG_DBG(0, "ux_app_common_parse_packet Skipping reply for SET_DEVICE_CONNECT_STATE %d",
                            g_device_connect_state.operation_type);
                continue;
            }
        }

        // 6.构建响应
        ret = ux_app_common_build_rsp(&pkt, response_packet, &response_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet Failed to build response");
            continue;
        }

        // 7.发送响应
        ret = ux_app_protocol_manager_send_data(remote, response_packet, response_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet Failed to send response");
        }
        else
        {
            if (pkt.blocks[0].target == SET_LOW_LATENCY_SWITCH_EVENT)
            {
                // 特殊处理:等待set事件发送完成 后主推get事件
                ux_app_protocol_manager_notify_low_latency_switch();
            }
            else if (pkt.blocks[0].target == SET_WEAR_CHECK_SWITCH_EVENT)
            {
                ux_app_protocol_manager_notify_wear_check_switch();
            }
            else if (pkt.blocks[0].target == SET_BATTERY_SAVER_MODE_EVENT)
            {
                ux_app_protocol_manager_notify_battery_saver_mode();
            }
        }
    }
}

bool ux_app_common_notify_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_battery_level \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_battery_level(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_box_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_box_battery_level \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_box_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_box_battery_level(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_left_battery_level(void)
{
    return true;
}

bool ux_app_common_notify_right_battery_level(void)
{
    return true;
}

bool ux_app_common_notify_anc_mode(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_anc_mode \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_anc_mode(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_anc_mode(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_spatial_sound(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_spatial_sound \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_spatial_sound(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_spatial_sound(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_eq_mode(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_eq_mode \n");
    bt_bdaddr_t remote;
    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_eq_mode(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_eq_mode(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_dynamic_sound(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_dynamic_sound \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_dynamic_sound(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_dynamic_sound(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

// 主劝上报pdl
bool ux_app_common_notify_paired_list(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_paired_list \n");
    bt_bdaddr_t remote;
    uint16_t full_packet_len = 0;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        // 定义精简版 packet 结构，不包含OTA 缓冲区
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[50]; // 每个块最多50字节 12字节基本数据+32字节名称
                uint8_t value_len;
            } blocks[MAX_BLOCK_COUNT];
        } slim_packet_t;

        slim_packet_t slim_pkt;
        memset(&slim_pkt, 0, sizeof(slim_packet_t));

        common_packet_format *pkt = (common_packet_format *)&slim_pkt;
        ux_app_module_data_t ux_app_module_data;

        ux_app_module_handle_get_paired_list(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_paired_list(remote, pkt, &ux_app_module_data);

        uint8_t response_buffer[PAYLOAD_MIN_SIZE];
        ux_app_common_build_rsp(pkt, response_buffer, &full_packet_len);
        return ux_app_protocol_manager_send_data(remote, response_buffer, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success)
{
    APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state with addr %02x:%02x:%02x:%02x:%02x:%02x",
                addr->address[0], addr->address[1], addr->address[2],
                addr->address[3], addr->address[4], addr->address[5]);

    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_device_connect_state_t device_connect_state = {0};
        device_connect_state.operation_type = UX_APP_DEVICE_CONNECT;
        memcpy(device_connect_state.mac_addr, addr->address, sizeof(device_connect_state.mac_addr));
        device_connect_state.state_type = is_success ? UX_APP_STATETYPE_SUCCESS : UX_APP_STATETYPE_FAILED;
        device_connect_state.is_operation_success = true;
        device_connect_state.need_reply = true; // 主动上报需要发送

        memcpy(ux_app_module_data.module_data, &device_connect_state, sizeof(device_connect_state));
        ux_app_module_data.len = sizeof(device_connect_state);

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_SET; // 特殊使用SET
        pkt->block_count = 1;
        pkt->blocks[0].target = SET_DEVICE_CONNECT_STATE_EVENT;

        ux_app_common_build_set_device_connect_state(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }

    return false;
}

bool ux_app_common_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success)
{
    APP_LOG_DBG(0, "ux_app_common_notify_device_disconnected_state with addr %02x:%02x:%02x:%02x:%02x:%02x",
                addr->address[0], addr->address[1], addr->address[2],
                addr->address[3], addr->address[4], addr->address[5]);

    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_device_connect_state_t device_connect_state = {0};
        device_connect_state.operation_type = UX_APP_DEVICE_DISCONNECT;
        memcpy(device_connect_state.mac_addr, addr->address, sizeof(device_connect_state.mac_addr));
        device_connect_state.state_type = is_success ? UX_APP_STATETYPE_SUCCESS : UX_APP_STATETYPE_FAILED;
        device_connect_state.is_operation_success = true;
        device_connect_state.need_reply = true; // 主动上报需要发送

        memcpy(ux_app_module_data.module_data, &device_connect_state, sizeof(device_connect_state));
        ux_app_module_data.len = sizeof(device_connect_state);

        pkt->feature = FEATURE_VALUE;
        pkt->func_code = FUNC_CODE_SET; // 特殊使用SET
        pkt->blocks[0].target = SET_DEVICE_CONNECT_STATE_EVENT;

        ux_app_common_build_set_device_connect_state(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }

    return false;
}

bool ux_app_common_notify_multipoint_switch(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_multipoint_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_multipoint_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_multipoint_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_device_mac(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_device_mac \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_device_mac(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_device_mac(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_low_latency_switch(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_low_latency_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_low_latency_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_low_latency_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_ldac_switch(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_ldac_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_ldac_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_ldac_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_button(key_event gesture)
{
    APP_LOG_DBG(0, "ux_app_protocol_manager_notify_button gesture:%d\n", gesture);
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        cmd_params params;
        memset(&params, 0, sizeof(cmd_params));
        params.custom_key.ear_configs[LEFT_KEY].gesture = gesture;
        params.custom_key.ear_configs[RIGHT_KEY].gesture = gesture;

        ux_app_module_handle_get_button(remote, &params, &ux_app_module_data);
        ux_app_common_build_get_button(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_factory_reset(void)
{
    if (!app_user_get_factory_rest_need_notify())
    {
        APP_LOG_DBG(0, "ux_app_common_notify_factory_reset no need to notify \n");
        return false;
    }

    APP_LOG_DBG(0, "ux_app_common_notify_factory_reset \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 0;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_factory_reset_t factory_reset = {0};
        factory_reset.is_reset_success = true;

        memcpy(ux_app_module_data.module_data, &factory_reset, sizeof(factory_reset));
        ux_app_module_data.len = sizeof(factory_reset);

        ux_app_common_build_set_factory_reset(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        bool send_result = ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
        if (send_result)
        {
            app_user_set_factory_rest_need_notify(false); // 发送成功才清除
            APP_LOG_DBG(0, "ux_app_common_notify_factory_reset sent successfully");
        }
        else
        {
            APP_LOG_DBG(0, "ux_app_common_notify_factory_reset failed, will retry on next connection");
        }

        return send_result;
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_bt_state(bool is_connected)
{
    APP_LOG_DBG(0, "ux_app_common_notify_bt_state is_connected:%d\n", is_connected);
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_bt_state(remote, NULL, &ux_app_module_data);

        if (ux_app_module_data.len == sizeof(ux_app_device_mac_t))
        {
            ux_app_device_mac_t *device_mac = (ux_app_device_mac_t *)ux_app_module_data.module_data;
            device_mac->is_bt_connected = is_connected;

            APP_LOG_DBG(0, "ux_app_common_notify_bt_state update is_bt_connected to %d\n", is_connected);
        }

        ux_app_common_build_get_bt_state(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        bool result = ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);

        APP_LOG_DBG(0, "ux_app_common_notify_bt_state send result:%d\n", result);
        return result;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_notify_bt_state app not connected\n");
        return false;
    }
}

bool ux_app_common_notify_wear_check_switch(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_wear_check_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_wear_check_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_wear_check_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_adaptive_switch(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_adaptive_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_adaptive_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_adaptive_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_call_switch(void)
{
     APP_LOG_DBG(0, "ux_app_common_notify_call_switch \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_call_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_call_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_battery_saver_mode(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_battery_saver_mode \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        ux_app_module_handle_get_battery_saver_mode(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_battery_saver_mode(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

// OTA从耳失败 主耳主动通知APP
void ux_app_common_notify_ota_failed(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_ota_failed \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        // 设置传输失败标志
        g_ota_info.is_need_resend = true;
        g_ota_info.is_transfer_success = false;

        ux_app_module_handle_firmware_transfer_progress(remote, (cmd_params *)&g_ota_info, &ux_app_module_data);
        ux_app_common_build_firmware_transfer_progress(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
        ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }

    ux_app_protocol_manager_ota_reset_all_env();
    ux_app_protocol_manager_reset();
}

bool ux_app_common_notify_send_firmware_size_version(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_send_firmware_size_version\n");
    bt_bdaddr_t remote;

    if (!ux_app_protocol_manager_is_app_connected(&remote))
    {
        APP_LOG_DBG(0, "ux_app_common_notify_send_firmware_size_version APP not connected\n");
        return false;
    }

    typedef struct
    {
        uint8_t header[2];
        uint16_t total_len;
        uint8_t feature;
        uint8_t func_code;
        uint8_t block_count;
        struct
        {
            uint8_t block_len;
            uint8_t target;
            uint8_t value[128];
            uint8_t value_len;
        } blocks[1];
    } slim_common_packet_format_t;

    slim_common_packet_format_t slim_common_packet_format;
    common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
    memset(pkt, 0, sizeof(slim_common_packet_format_t));

    ux_app_module_data_t ux_app_module_data;
    memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

    pkt->block_count = 1;
    pkt->feature = FEATURE_VALUE;
    pkt->func_code = FUNC_CODE_SET;
    pkt->blocks[0].target = SEND_FIRMWARE_SIZE_VERSION_EVENT;

    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
    memcpy(ux_app_module_data.module_data, &g_ota_info, size_without_buffer);
    ux_app_module_data.len = size_without_buffer;
    ux_app_common_build_send_firmware_size_version(remote, pkt, &ux_app_module_data);

    uint16_t full_packet_len = 0;
    uint8_t response_packet[PAYLOAD_MIN_SIZE];
    ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
    bool ret = ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    APP_LOG_DBG(0, "ux_app_common_notify_send_firmware_size_version send result:%d\n", ret);
    return ret;
}

void ux_app_common_notify_ota_transfer_finish(bool success)
{
    APP_LOG_DBG(0, "ux_app_common_notify_ota_transfer_finish success=%d", success);

    bt_bdaddr_t remote;
    if (!ux_app_protocol_manager_is_app_connected(&remote))
    {
        APP_LOG_DBG(0, "ux_app_common_notify_ota_transfer_finish APP not connected");
        return;
    }

    typedef struct
    {
        uint8_t header[2];
        uint16_t total_len;
        uint8_t feature;
        uint8_t func_code;
        uint8_t block_count;
        struct
        {
            uint8_t block_len;
            uint8_t target;
            uint8_t value[128];
            uint8_t value_len;
        } blocks[1];
    } slim_common_packet_format_t;

    slim_common_packet_format_t slim_common_packet_format;
    memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

    common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
    ux_app_module_data_t ux_app_module_data;
    memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

    pkt->block_count = 1;
    uint16_t full_packet_len = 0;
    uint8_t response_packet[PAYLOAD_MIN_SIZE];

    g_ota_info.is_success = success;
    g_ota_info.need_reply_app = true;

    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
    memcpy(ux_app_module_data.module_data, &g_ota_info, size_without_buffer);
    ux_app_module_data.len = size_without_buffer;

    ux_app_common_build_firmware_transfer_finish(remote, pkt, &ux_app_module_data);
    ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
    ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);

    if (!success)
    {
        ux_app_protocol_manager_ota_reset_all_env();
        ux_app_protocol_manager_reset();
    }
}

// OTA传输失败组包
void ux_app_common_ota_transfer_fail(void)
{
    APP_LOG_DBG(0, "ux_app_common_ota_transfer_fail Starting retransmission request");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        // 设置重传标志
        g_ota_info.is_need_resend = true;
        g_ota_info.is_transfer_success = true; // 重传置true以便持续传输

        // 计算期望的包号
        uint16_t expected_packet_num = (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l;
        expected_packet_num++; // 期望下一个包

        APP_LOG_DBG(0, "ux_app_common_ota_transfer_fail Last processed packet=%d wait for packet=%d", (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l, expected_packet_num);

        ux_app_module_handle_firmware_transfer_progress(remote, (cmd_params *)&g_ota_info, &ux_app_module_data);
        ux_app_common_build_firmware_transfer_progress(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
        ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);

        // 启动超时定时器 - 3秒后触发
        user_timer_ctrl_start(OTA_RETRANSMIT_TIMEOUT, (uint32_t)ux_app_common_ota_retransmit_timeout, 0, 0, 0);
    }
}

// OTA重传超时处理函数
void ux_app_common_ota_retransmit_timeout(void)
{
    uint16_t expected_packet_num = (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l;
    expected_packet_num++;
    APP_LOG_DBG(0, "ux_app_common_ota_retransmit_timeout timeout occurred, expected packet=%d", expected_packet_num);

    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        typedef struct
        {
            uint8_t header[2];
            uint16_t total_len;
            uint8_t feature;
            uint8_t func_code;
            uint8_t block_count;
            struct
            {
                uint8_t block_len;
                uint8_t target;
                uint8_t value[128];
                uint8_t value_len;
            } blocks[1];
        } slim_common_packet_format_t;

        slim_common_packet_format_t slim_common_packet_format;
        memset(&slim_common_packet_format, 0, sizeof(slim_common_packet_format_t));

        common_packet_format *pkt = (common_packet_format *)&slim_common_packet_format;
        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        pkt->block_count = 1;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];

        // 设置传输失败标志
        g_ota_info.is_need_resend = true;
        g_ota_info.is_transfer_success = false; // 超时传false

        ux_app_module_handle_firmware_transfer_progress(remote, (cmd_params *)&g_ota_info, &ux_app_module_data);
        ux_app_common_build_firmware_transfer_progress(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
        ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }

    ux_app_protocol_manager_ota_reset_all_env();
    ux_app_protocol_manager_reset();
}

// 实时检测是否持续收到ota数据包
void ux_app_common_ota_timeout_handler(void)
{
    APP_LOG_DBG(0, "ux_app_common_ota_timeout_handler OTA transfer timeout detected after %d ms", OTA_TRANSMIT_TIMEOUT);
    if (g_ota_info.is_ota_transfer)
    {
        APP_LOG_DBG(0, "ux_app_common_ota_timeout_handler Resetting OTA transfer state due to timeout");
        bt_bdaddr_t remote;

        if (ux_app_protocol_manager_is_app_connected(&remote))
        {
            typedef struct
            {
                uint8_t header[2];
                uint16_t total_len;
                uint8_t feature;
                uint8_t func_code;
                uint8_t block_count;
                struct
                {
                    uint8_t block_len;
                    uint8_t target;
                    uint8_t value[20];
                    uint8_t value_len;
                } blocks[1];
            } slim_ota_packet_t;

            slim_ota_packet_t slim_pkt;
            memset(&slim_pkt, 0, sizeof(slim_ota_packet_t));

            common_packet_format *pkt = (common_packet_format *)&slim_pkt;
            ux_app_module_data_t ux_app_module_data;
            memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

            pkt->block_count = 1;
            uint8_t response_buffer[PAYLOAD_MIN_SIZE];
            uint16_t full_packet_len = 0;

            // 设置传输失败标志
            g_ota_info.is_need_resend = true;
            g_ota_info.is_transfer_success = false; // 超时传false
            g_ota_info.ota_status = OTA_STATUS_TIMEOUT;

            ux_app_module_handle_firmware_transfer_progress(remote, (cmd_params *)&g_ota_info, &ux_app_module_data);
            ux_app_common_build_firmware_transfer_progress(remote, pkt, &ux_app_module_data);
            ux_app_common_build_rsp(pkt, response_buffer, &full_packet_len);
            ux_app_protocol_manager_send_data(remote, response_buffer, full_packet_len);
        }
    }

    ux_app_protocol_manager_ota_reset_all_env();
    ux_app_protocol_manager_reset();
    APP_LOG_DBG(0, "ux_app_common_ota_timeout_handler: OTA transfer has been aborted");
}

void ux_app_common_ota_data_recv(uint8_t *buf, uint16_t len)
{
    if (len < sizeof(uint8_t))
    {
        APP_LOG_DBG(0, "ux_app_common_ota_data_recv received invalid data length: %d", len);
        return;
    }

    ux_app_ota_info_t *recv_ota_info = (ux_app_ota_info_t *)buf;
    bool is_master = (bt_get_tws_role() == TWS_MASTER_ROLE);
    APP_LOG_DBG(0, "ux_app_common_ota_data_recv %s len=%d status=%d ", is_master ? "Master" : "Slave", len, recv_ota_info->ota_status);

    switch (recv_ota_info->ota_status)
    {
        case OTA_STATUS_START_SUCCESS:
            if (!is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave received START_SUCCESS");

                // 重置本地OTA状态和环境
                memset(&g_ota_info, 0, sizeof(ux_app_ota_info_t));
                ux_app_protocol_manager_ota_reset_env();
                ux_app_common_queue_clear();

                // 从主耳复制OTA信息(除了ota_buffer)
                memcpy(&g_ota_info, recv_ota_info, offsetof(ux_app_ota_info_t, ota_buffer));

                if (ux_app_protocol_manager_ota_start(g_ota_info.file_total_size))
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave OTA start success");

                    // 向主耳确认OTA启动成功
                    g_ota_info.ota_status = OTA_STATUS_START_SUCCESS;
                    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
                }
                else
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave OTA start failed");

                    // 向主耳报告OTA启动失败
                    g_ota_info.ota_status = OTA_STATUS_START_FAILED;
                    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);

                    // 清除从耳ota环境
                    ux_app_protocol_manager_ota_reset_all_env();
                    ux_app_protocol_manager_reset();
                }
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received START_SUCCESS from slave");
            }
            break;

        case OTA_STATUS_START_FAILED:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received START_FAILED from slave");
                ux_app_protocol_manager_notify_ota_failed();
            }

            // 清除双耳ota环境
            ux_app_protocol_manager_ota_reset_all_env();
            ux_app_protocol_manager_reset();
            break;

        case OTA_STATUS_DATA_PROCESS_SUCCESS:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received DATA_PROCESS_SUCCESS from slave");
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave received DATA_PROCESS_SUCCESS from master");

                // 对整个结构体进行判断，只要长度超过基本结构体大小就认为包含数据
                if (len > offsetof(ux_app_ota_info_t, ota_buffer))
                {
                    // 直接使用接收到的ota_buffer和长度
                    uint16_t data_len = recv_ota_info->ota_buffer.len;
                    uint16_t current_packet_num = (recv_ota_info->packet_num_h << 8) | recv_ota_info->packet_num_l;
                    uint16_t last_processed_num = (g_ota_info.last_processed_packet_h << 8) | g_ota_info.last_processed_packet_l;

                    // 检查当前包序号是否正确 对第一包的特殊处理 首包时 current_packet_num 应该为 0
                    bool is_first_packet = (last_processed_num == 0 && !g_ota_info.is_ota_transfer);
                    bool is_next_expected_packet = is_first_packet ? (current_packet_num == 0) : (current_packet_num == last_processed_num + 1);

                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave recv current=%d last_processed=%d ", current_packet_num, last_processed_num);
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave recv is_first=%d is_next_expected=%d", is_first_packet, is_next_expected_packet);

                    if (!is_next_expected_packet)
                    {
                        APP_LOG_DBG(0, "ux_app_common_ota_data_recv WARNING out-of-order \n");
                    }

                    // 如果数据长度大于0，才处理OTA数据包
                    if (data_len > 0)
                    {
                        // 处理OTA数据包
                        if (ux_app_protocol_manager_ota_data(recv_ota_info->ota_buffer.data, data_len))
                        {
                            // 更新状态信息
                            g_ota_info.last_is_left_side = recv_ota_info->is_left_side;
                            g_ota_info.last_processed_packet_h = recv_ota_info->packet_num_h;
                            g_ota_info.last_processed_packet_l = recv_ota_info->packet_num_l;

                            g_ota_info.is_left_side = recv_ota_info->is_left_side;
                            g_ota_info.packet_num_h = recv_ota_info->packet_num_h;
                            g_ota_info.packet_num_l = recv_ota_info->packet_num_l;

                            g_ota_info.is_ota_transfer = true;
                            g_ota_info.is_transfer_success = true;

                            // 通知主耳数据包处理成功
                            g_ota_info.ota_status = OTA_STATUS_DATA_PROCESS_SUCCESS;
                            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);

                            APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave processed packet %d successfully", current_packet_num);
                        }
                        else
                        {
                            APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave failed to process packet %d", current_packet_num);

                            // 处理失败，通知主耳
                            g_ota_info.ota_status = OTA_STATUS_DATA_PROCESS_FAILED;
                            g_ota_info.is_success = false;

                            size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                            app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
                        }
                    }
                    else
                    {
                        APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave received status update without OTA data");
                    }
                }
                else
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave received basic status update");
                }
            }
            break;

        // 主耳通知从耳开始校验
        case OTA_STATUS_WAITING_SLAVE_VERIFY:
            if (!is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave received WAITING_SLAVE_VERIFY, starting verification");

                // 从耳执行校验
                bool verify_success = ux_app_protocol_manager_ota_verify();
                g_ota_info.ota_status = verify_success ? OTA_STATUS_VERIFY_SUCCESS : OTA_STATUS_VERIFY_FAILED;
                g_ota_info.is_success = verify_success;

                size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);

                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave verify %s", verify_success ? "success" : "failed");
            }
            break;

        case OTA_STATUS_VERIFY_SUCCESS:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received VERIFY_SUCCESS from slave");

                // 从耳校验成功，主耳开始校验
                bool verify_success = ux_app_protocol_manager_ota_verify();

                if (verify_success)
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master verify success notify slave apply");

                    // 主耳校验成功，通知从耳应用
                    g_ota_info.ota_status = OTA_STATUS_WAITING_SLAVE_APPLY;
                    g_ota_info.is_success = true;

                    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);
                }
                else
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master verify failed");

                    // 主耳校验失败，通知从耳
                    g_ota_info.ota_status = OTA_STATUS_VERIFY_FAILED;
                    g_ota_info.is_success = false;

                    size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                    app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);

                    // 回复APP失败
                    ux_app_protocol_manager_notify_ota_transfer_finish(false);
                }
            }
            break;

        case OTA_STATUS_VERIFY_FAILED:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received VERIFY_FAILED from slave");
                // 主耳向APP通知失败
                ux_app_protocol_manager_notify_ota_transfer_finish(false);
            }

            // 清除双耳OTA环境
            ux_app_protocol_manager_ota_reset_all_env();
            ux_app_protocol_manager_reset();
            break;

        // 主耳通知从耳开始应用
        case OTA_STATUS_WAITING_SLAVE_APPLY:
            if (!is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv slave start to verify \n");

                // 从耳执行应用
                bool apply_success = ux_app_protocol_manager_ota_apply();
                g_ota_info.ota_status = apply_success ? OTA_STATUS_APPLY_SUCCESS : OTA_STATUS_APPLY_FAILED;
                g_ota_info.is_success = apply_success;

                size_t size_without_buffer = offsetof(ux_app_ota_info_t, ota_buffer);
                app_ibrt_ota_data_send((uint8_t *)&g_ota_info, size_without_buffer);

                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave apply %s", apply_success ? "success" : "failed");
            }
            break;

        case OTA_STATUS_APPLY_SUCCESS:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master recv APPLY_SUCCESS from slave");

                // 从耳应用成功 主耳开始应用
                bool apply_success = ux_app_protocol_manager_ota_apply();

                if (apply_success)
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master apply success, OTA complete");

                    // 双耳都成功 回复APP成功
                    g_ota_info.is_success = true;
                    ux_app_protocol_manager_notify_ota_transfer_finish(true);
                }
                else
                {
                    APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master apply failed");

                    // 主耳应用失败 回复APP失败
                    g_ota_info.is_success = false;
                    ux_app_protocol_manager_notify_ota_transfer_finish(false);
                }
            }
            break;

        case OTA_STATUS_APPLY_FAILED:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master received APPLY_FAILED from slave");
                // 主耳向APP通知失败
                ux_app_protocol_manager_notify_ota_transfer_finish(false);
            }

            // 清除双耳OTA环境
            ux_app_protocol_manager_ota_reset_all_env();
            ux_app_protocol_manager_reset();
            break;

        case OTA_STATUS_BUSY:
        case OTA_STATUS_LOW_BATTERY:
        case OTA_STATUS_PACKET_DISORDER:
        case OTA_STATUS_DATA_PROCESS_FAILED:
        case OTA_STATUS_TIMEOUT:
            if (is_master)
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Master recv error status %d from slave", recv_ota_info->ota_status);
                // 主耳向APP通知失败
                ux_app_protocol_manager_notify_ota_failed();
            }
            else
            {
                APP_LOG_DBG(0, "ux_app_common_ota_data_recv Slave recv error status %d from master", recv_ota_info->ota_status);
            }

            // 清除双耳ota环境
            ux_app_protocol_manager_ota_reset_all_env();
            ux_app_protocol_manager_reset();
            break;

        default:
            break;
        }
}

void ux_app_common_ota_reset_all_env(void)
{
    APP_LOG_DBG(0, "ux_app_common_ota_reset_all_env Resetting OTA environment");
    user_timer_ctrl_stop((uint32_t)ux_app_protocol_manager_ota_timeout_handler);
    user_timer_ctrl_stop((uint32_t)ux_app_common_ota_retransmit_timeout);
    memset(&g_ota_info, 0, sizeof(ux_app_ota_info_t));
    ux_app_protocol_manager_ota_reset_env();
    ux_app_common_queue_clear();
    ux_app_protocol_manager_gatt_sync_restore(); // 恢复GATT同步
}

module_validate_result_e ux_app_common_module_validator(ux_app_event_id_t event_id, const cmd_params *params)
{
    APP_LOG_DBG(0, "ux_app_common_module_validator event_id:0x%02x\n", event_id);
    switch (event_id)
    {
        //case SET_EQ_MODE_EVENT:
        case SET_BASS_BOOST_SWITCH_EVENT:
        case SET_DYNAMIC_SOUND_EVENT:
        case SET_ANC_MODE_EVENT:
        case SET_BUTTON_EVENT:
        case SET_SLEEP_MODE_EVENT:
        {
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }
            break;
        }

        case SET_EQ_MODE_EVENT:
        {
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }

            if (audio_a2dp_get_is_ldac_mode())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked, LDAC on \n", event_id);
                return VALIDATE_FAIL_LDAC_IS_ON;
            }
            break;
        }
        case SET_LOW_LATENCY_SWITCH_EVENT:
        {
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }

            ux_app_low_latency_switch_t *low_latency_switch = (ux_app_low_latency_switch_t *)params;

            // 已开LDAC 打开低延时返回错误码
            if (low_latency_switch->is_low_latency)
            {
                HIRSE_CODE_MODE_E hires_codec_mode = (HIRSE_CODE_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);

                if (hires_codec_mode == HIRSE_CODE_LDAC) // 0 AAC 1 LHDC 2 LDAC
                {
                    APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked, LDAC on \n", event_id);
                    return VALIDATE_FAIL_LDAC_IS_ON;
                }
            }

            break;
        }

        case SET_SPATIAL_SOUND_EVENT:
        {
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }

            HIRSE_CODE_MODE_E hires_codec_mode = (HIRSE_CODE_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);

            if (hires_codec_mode == HIRSE_CODE_LDAC) // 0 AAC 1 LHDC 2 LDAC
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked, LDAC on \n", event_id);
                return VALIDATE_FAIL_LDAC_IS_ON;
            }

            break;
        }

        case SEND_FIRMWARE_SIZE_VERSION_EVENT:
        {
            // OTA相关功能需要多重验证

            // 1. 检查是否在通话中
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator OTA blocked during call\n");
                return VALIDATE_FAIL_IN_CALL;
            }

            // 2. 检查是否在播放音乐
            if (adapter_audio_is_a2dp_mode())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator OTA blocked during music\n");
                return VALIDATE_FAIL_IN_MUSIC;
            }

            // 3. 检查TWS是否连接（单耳不允许OTA）
            if (!bts_tws_if_is_tws_link_connected())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator OTA blocked, TWS not connected\n");
                return VALIDATE_FAIL_TWS_NOT_CONNECTED;
            }

            // 4. 检查电量（baseus要求20%）
            uint8_t local_battery = ux_get_battery_level_local();
            uint8_t peer_battery = ux_get_battery_level_peer();

            APP_LOG_DBG(0, "ux_app_common_module_validator battery check: local=%d%%, peer=%d%%, min=%d%%\n",
                        local_battery, peer_battery, OTA_MIN_BATTERY_LEVEL);

            if (local_battery <= OTA_MIN_BATTERY_LEVEL ||
                peer_battery <= OTA_MIN_BATTERY_LEVEL)
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator OTA blocked, low battery\n");
                return VALIDATE_FAIL_LOW_BATTERY;
            }

            break;
        }

        case SET_LDAC_SWITCH_EVENT:
        {
            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }

            if (!bts_tws_if_is_tws_link_connected())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event:%02x TWS not connected\n", event_id);
                return VALIDATE_FAIL_TWS_NOT_CONNECTED;
            }

            bool is_low_latency = audio_get_latency_mode();

            // 已开低延时 打开LDAC需要将低延时关闭
            if (is_low_latency)
            {
                // 是否关闭意义不大 开LDAC会重启 重启低延时默认就是关闭 低延时在此项目中不记忆
                audio_set_app_latency_mode(false);
            }

            break;
        }

        case SET_MULTIPOINT_SWITCH_EVENT:
        {
            ux_app_multipoint_switch_t *multipoint_switch = (ux_app_multipoint_switch_t *)params;

            if (!bts_tws_if_is_tws_link_connected())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event:%02x TWS not connected\n", event_id);
                return VALIDATE_FAIL_TWS_NOT_CONNECTED;
            }

            // 设置双连接打开 如果当前LDAC打开则不允许设置双连接
            if (multipoint_switch->is_multipoint)
            {
                HIRSE_CODE_MODE_E hires_codec_mode = (HIRSE_CODE_MODE_E)app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);

                if (hires_codec_mode == HIRSE_CODE_LDAC) // 0 AAC 1 LHDC 2 LDAC
                {
                    APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked, LDAC on \n", event_id);
                    return VALIDATE_FAIL_LDAC_IS_ON;
                }
            }

            break;
        }

        case SET_FACTORY_RESET_EVENT:
        {
            if (!bts_tws_if_is_tws_link_connected())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event:%02x TWS not connected\n", event_id);
                return VALIDATE_FAIL_TWS_NOT_CONNECTED;
            }

            if (ux_app_protocol_manager_is_in_call())
            {
                APP_LOG_DBG(0, "ux_app_common_module_validator event 0x%02x blocked during call\n", event_id);
                return VALIDATE_FAIL_IN_CALL;
            }
            break;
        }

        default:
            break;
    }

    return VALIDATE_PASS;
}

void ux_app_common_init_validator(void)
{
    if (g_validator_inited)
    {
        APP_LOG_DBG(0, "ux_app_common_init_validator already initialized\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_common_init_validator \n");
    ux_app_module_int_validator((module_validator_func_t)ux_app_common_module_validator, NULL);
    g_validator_inited = true;
}

void ux_app_common_deinit_validator(void)
{
    APP_LOG_DBG(0, "ux_app_common_deinit_validator \n");
    ux_app_module_deint_validator();
    g_validator_inited = false;
}