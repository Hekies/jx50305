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

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

static bool g_validator_inited = false;
static common_receive_queue_t common_receive_queue = {0};
POSSIBLY_UNUSED static uint8_t g_response_temp_buf[PAYLOAD_MAX_SIZE];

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
        ux_app_common_queue_clear();
        return false;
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

bool ux_app_common_try_find_full_packet(uint8_t *out_buf, uint16_t *full_packet_len)
{
    if (!out_buf || !full_packet_len)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Invalid parameters");
        return false;
    }

    const uint16_t HEADER_SIZE = 8; // SOUNDPEATS协议头固定8字节
    uint16_t queue_offset = 0;
    uint8_t header_buf[HEADER_SIZE];

    while ((common_receive_queue.size - queue_offset) >= HEADER_SIZE)
    {
        // 1.查找包头 0xFF
        ux_app_common_queue_peek_data(header_buf, queue_offset, 1);
        if (header_buf[0] != SOUNDPEATS_SOF)
        {
            queue_offset++;
            continue;
        }

        // 2.找到了疑似包头(0xFF) 移除垃圾数据
        if (queue_offset > 0)
        {
            ux_app_common_queue_remove_data(queue_offset);
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Discarded %d junk bytes from queue head", queue_offset);
            queue_offset = 0;
        }

        // 3. 预读整个头部进行校验
        ux_app_common_queue_peek_data(header_buf, 0, HEADER_SIZE);

        uint8_t version = header_buf[1];
        uint16_t vendor_id = (header_buf[4] << 8) | header_buf[5];
        if (version != SOUNDPEATS_PROTOCOL_VERSION || (vendor_id != SOUNDPEATS_VENDOR_ID && vendor_id != SOUNDPEATS_EQ_VENDOR_ID))
        {
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Found SOF but version(0x%02X) or vendorID(0x%04X) mismatch. Discarding SOF and continuing search.", version, vendor_id);
            ux_app_common_queue_remove_data(1);
            continue;
        }

        // 4. 获取Payload长度并计算完整包长
        uint8_t payload_len = header_buf[3];

        if (payload_len > PAYLOAD_MAX_SIZE)
        {
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Invalid payload length %d. Discarding header.", payload_len);
            ux_app_common_queue_remove_data(HEADER_SIZE);
            continue;
        }
        uint16_t total_packet_len = HEADER_SIZE + payload_len;

        // 5. 检查队列中是否有足够的数据构成一个完整的包
        if (common_receive_queue.size < total_packet_len)
        {
            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Incomplete packet, waiting for more data. Needed %d, available %d", total_packet_len, common_receive_queue.size);
            return false;
        }

        // 6. 成功找到一个完整且有效的包
        ux_app_common_queue_peek_data(out_buf, 0, total_packet_len);
        *full_packet_len = total_packet_len;

        // 7. 从队列中移除已处理的数据 (整个完整包)
        ux_app_common_queue_remove_data(total_packet_len);
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: Successfully extracted a valid packet of %d bytes", total_packet_len);
        return true;
    }

    if (common_receive_queue.size > 0)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet: No complete packet found in remaining %d bytes of data.", common_receive_queue.size);
    }

    return false;
}

bool ux_app_common_parse_packet_soundpeats(common_packet_format *pkt, const uint8_t *ptrData, uint16_t length)
{
    if (!pkt || !ptrData)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet_soundpeats: invalid param");
        return false;
    }

    const uint16_t HEADER_SIZE = 8;
    if (length < HEADER_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet_soundpeats: packet length %d is too short", length);
        return false;
    }

    memset(pkt, 0, sizeof(common_packet_format));

    // 解析头部
    pkt->sof = ptrData[0];
    pkt->version = ptrData[1];
    pkt->flags = ptrData[2];
    pkt->len = ptrData[3];
    pkt->vendor_id = (ptrData[4] << 8) | ptrData[5];
    pkt->command = (ptrData[6] << 8) | ptrData[7];

    // 检查长度是否匹配
    if (length != (HEADER_SIZE + pkt->len))
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet_soundpeats: packet len field %d mismatch actual len %d", pkt->len, length - HEADER_SIZE);
        return false;
    }

    // 解析Payload
    pkt->payload_len = pkt->len;
    if (pkt->payload_len > 0)
    {
        if (pkt->payload_len > PAYLOAD_MAX_SIZE)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet_soundpeats: payload length %d exceeds max size %d", pkt->payload_len, PAYLOAD_MAX_SIZE);
            return false;
        }
        memcpy(pkt->payload, &ptrData[HEADER_SIZE], pkt->payload_len);
    }

    APP_LOG_DBG(0, "ux_app_common_parse_packet_soundpeats: Parsed packet OK: cmd=0x%04X, payload_len=%d", pkt->command, pkt->payload_len);
    return true;
}

bool ux_app_common_handle_business(bt_bdaddr_t remote, common_packet_format *pkt)
{
    if (!pkt)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business: invalid param");
        return false;
    }

    // 因为查询设备历史连接记录要求多条回复包，比较特殊，需要单独处理
    if (pkt->command == GET_PAIRED_LIST_EVENT && g_paired_list.total_count > 0)
    {
        if (g_paired_list.send_index < g_paired_list.total_count)
        {
            ux_app_common_notify_paired_list();
        }

        APP_LOG_DBG(0, "ux_app_common_parse_packet: send paired list");
        return false;
    }

    bool handled = false;
    cmd_params params = {0};
    ux_app_module_data_t ux_app_module_data = {0};

    for (size_t j = 0; j < ux_app_parse_payload_func_handle_size; j++)
    {
        if (pkt->command == ux_app_parse_payload_func_handle[j].command)
        {
            if (!ux_app_parse_payload_func_handle[j].parse_payload_func(pkt->payload, pkt->payload_len, &params))
            {
                APP_LOG_DBG(0, "ux_app_common_handle_business: parse payload error for cmd: 0x%04X", pkt->command);
                return false;
            }
            break;
        }
    }

    for (size_t j = 0; j < ux_app_module_func_handle_size; j++)
    {
        if (pkt->command == ux_app_module_func_handle[j].event_id)
        {
            ux_app_module_func_handle[j].module_func_handle(remote, &params, &ux_app_module_data);
            handled = true;
            break;
        }
    }
    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business: no module handler for cmd: 0x%04X", pkt->command);
        return false;
    }

    handled = false;
    for (size_t j = 0; j < ux_app_common_build_func_handle_size; j++)
    {
        if (pkt->command == ux_app_common_build_func_handle[j].event_id)
        {
            ux_app_common_build_func_handle[j].build_func_handle(remote, pkt, &ux_app_module_data);
            handled = true;
            break;
        }
    }
    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business: no response builder for cmd: 0x%04X", pkt->command);
        return false;
    }

    return true;
}

bool ux_app_common_build_rsp(common_packet_format *pkt, uint8_t *out_buf, uint16_t *response_len)
{
    if (pkt == NULL || out_buf == NULL || response_len == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp: invalid parameters");
        return false;
    }

    const uint16_t HEADER_SIZE = 8;
    if (pkt->payload_len > PAYLOAD_MAX_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp: payload length %d exceeds max size", pkt->payload_len);
        return false;
    }

    uint16_t total_len = HEADER_SIZE + pkt->payload_len;
    *response_len = total_len;

    // 1. 设置协议头
    out_buf[0] = SOUNDPEATS_SOF;
    out_buf[1] = SOUNDPEATS_PROTOCOL_VERSION;
    out_buf[2] = 0x00; // Flags, 默认为0
    out_buf[3] = (uint8_t)pkt->payload_len;

    // 2. 厂商ID
    out_buf[4] = (uint8_t)((SOUNDPEATS_VENDOR_ID >> 8) & 0xFF);
    out_buf[5] = (uint8_t)(SOUNDPEATS_VENDOR_ID & 0xFF);

    // 3.命令id
    pkt->command |= 0x8000;
    out_buf[6] = (uint8_t)((pkt->command >> 8) & 0xFF);
    out_buf[7] = (uint8_t)(pkt->command & 0xFF);

    // 4. 拷贝Payload
    if (pkt->payload_len > 0)
    {
        memcpy(&out_buf[HEADER_SIZE], pkt->payload, pkt->payload_len);
    }

    APP_LOG_DBG(0, "ux_app_common_build_rsp: Built packet OK: cmd=0x%04X, total_len=%d", pkt->command, total_len);
    return true;
}

void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bool ret = false;
    uint8_t full_packet[PAYLOAD_MAX_SIZE + 8];
    uint16_t full_packet_len = 0;
    common_packet_format pkt;
    uint8_t response_packet[PAYLOAD_MAX_SIZE + 8];
    uint16_t response_len = 0;

    ret = ux_app_common_queue_add_data(ptrData, length);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet: Failed to add data to queue");
        return;
    }

    while (ux_app_common_try_find_full_packet(full_packet, &full_packet_len))
    {

        ret = ux_app_common_parse_packet_soundpeats(&pkt, full_packet, full_packet_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet: Failed to parse packet structure");
            continue;
        }

        ret = ux_app_common_handle_business(remote, &pkt);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet: Failed to handle business logic for cmd 0x%04X", pkt.command);
            continue;
        }

        ret = ux_app_common_build_rsp(&pkt, response_packet, &response_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet: Failed to build response for cmd 0x%04X", pkt.command);
            continue;
        }

        ret = ux_app_protocol_manager_send_data(remote, response_packet, response_len);
        if (!ret)
        {
            APP_LOG_DBG(0, "ux_app_common_parse_packet: Failed to send response");
        }
    }
}

bool ux_app_common_notify_battery_level(void)
{
    ux_app_common_notify_left_battery_level();
    ux_app_common_notify_right_battery_level();
    return true;
}

bool ux_app_common_notify_left_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_left_battery_level \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        ux_app_module_handle_get_left_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_left_battery_level(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_right_battery_level(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_right_battery_level \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        ux_app_module_handle_get_right_battery_level(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_right_battery_level(remote, pkt, &ux_app_module_data);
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
    return true;
}

bool ux_app_common_notify_anc_mode(void)
{
    return true;
}

bool ux_app_common_notify_dynamic_eq(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_dynamic_eq \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        ux_app_module_handle_get_dynamic_eq_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_dynamic_eq_switch(remote, pkt, &ux_app_module_data);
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
    return true;
}

bool ux_app_common_notify_tone_language(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_tone_language \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        ux_app_module_handle_get_tone_language(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_tone_language(remote, pkt, &ux_app_module_data);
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
    return true;
}

bool ux_app_common_notify_dynamic_sound(void)
{
    return true;
}

// 主动上报pdl
bool ux_app_common_notify_paired_list(void)
{
    APP_LOG_DBG(0, "ux_app_common_notify_paired_list \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint8_t send_index = g_paired_list.send_index;
        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        // 当索引为0时，证明是第一次发送，需要先获取配对列表
        if (send_index == 0)
        {
            ux_app_module_handle_get_paired_list(remote, NULL, &ux_app_module_data);
        }

        // 当索引大于等于配对列表总数时，证明已经发送完毕，需要重置索引
        if (send_index >= g_paired_list.total_count)
        {
            g_paired_list.send_index = 0;
            return true;
        }

        bool send_result = true;
        uint8_t total_count = g_paired_list.total_count;

        for (uint8_t i = send_index; i < total_count; i++)
        {
            g_paired_list.send_index = i;

            ux_app_common_build_get_paired_list(remote, pkt, &ux_app_module_data);
            ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
            send_result = ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
        }

        g_paired_list.send_index = 0; // 重置发送索引

        return send_result;
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_pumpwater(void)   //主动上报排水提示音状态
{
    APP_LOG_DBG(0, "ux_app_common_notify_pumpwater \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        ux_app_module_handle_get_pumpwater_switch(remote, NULL, &ux_app_module_data);
        ux_app_common_build_get_pumpwater_switch(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_find_earbuds(uint8_t ear_side)
{
    APP_LOG_DBG(0, "ux_app_common_notify_find_earbuds \n");
    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        if(ear_side == CYWEE_SIDE_LEFT)
        {
            ux_app_module_handle_get_find_left_earbuds(remote, NULL, &ux_app_module_data);
            ux_app_common_build_get_find_left_earbuds(remote, pkt, &ux_app_module_data);
            ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
            return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
        }
        else
        {
            ux_app_module_handle_get_find_right_earbuds(remote, NULL, &ux_app_module_data);
            ux_app_common_build_get_find_right_earbuds(remote, pkt, &ux_app_module_data);
            ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);
            return ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);
        }   
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_multipoint_switch(void)
{
    return true;
}

bool ux_app_common_notify_device_mac(void)
{
    return true;
}

bool ux_app_common_notify_low_latency_switch(void)
{
    return true;
}

bool ux_app_common_notify_ldac_switch(void)
{
    return true;
}

bool ux_app_common_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success)
{
    APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state \n");

    if (!addr)
    {
        APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state addr is NULL\n");
        return false;
    }

    bt_bdaddr_t remote;

    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        slim_common_packet_format_t slim_packet;
        memset(&slim_packet, 0, sizeof(slim_common_packet_format_t));
        common_packet_format *pkt = (common_packet_format *)&slim_packet;

        ux_app_module_data_t ux_app_module_data;
        memset(&ux_app_module_data, 0, sizeof(ux_app_module_data_t));

        uint16_t full_packet_len = 0;
        uint8_t response_packet[PAYLOAD_MIN_SIZE];
        memset(response_packet, 0, PAYLOAD_MIN_SIZE);

        // 获取耳机连接记录
        ux_app_module_handle_get_paired_list(remote, NULL, &ux_app_module_data);

        int found_index = -1; // 使用-1表示未找到

        // 查询是那个设备连接记录
        for (uint8_t i = 0; i < g_paired_list.total_count; i++)
        {
            if (memcmp(g_paired_list.device_list[i].mac_addr, addr->address, 6) == 0)
            {
                found_index = i;
                APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state found device at index %d\n", i);
                break;
            }
        }

        if (found_index < 0)
        {
            APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state device not found in paired list\n");
            return false;
        }

        g_paired_list.send_index = found_index;

        ux_app_common_build_get_paired_list(remote, pkt, &ux_app_module_data);
        ux_app_common_build_rsp(pkt, response_packet, &full_packet_len);

        bool send_result = ux_app_protocol_manager_send_data(remote, response_packet, full_packet_len);

        g_paired_list.send_index = 0; // 重置发送索引

        APP_LOG_DBG(0, "ux_app_common_notify_device_connected_state send result: %d, operation success: %d\n",
                    send_result, is_success);

        return send_result;
    }
    else
    {
        return false;
    }
}

bool ux_app_common_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success)
{
    //复用设备连接上的处理，因为都是查询一次连接记录，然后发送设备的信息
    return ux_app_common_notify_device_connected_state(addr, is_success);
}

bool ux_app_common_notify_factory_reset(void)
{
    return true;
}

bool ux_app_common_notify_bt_state(bool is_connected)
{
    return true;
}

bool ux_app_common_notify_wear_check_switch(void)
{
    return true;
}

bool ux_app_common_notify_battery_saver_mode(void)
{
    return true;
}

// OTA从耳失败 主耳主动通知APP
void ux_app_common_notify_ota_failed(void)
{
}

void ux_app_common_notify_ota_transfer_finish(bool success)
{    
}

bool ux_app_common_notify_send_firmware_size_version(void)
{
    return false;
}

// OTA传输失败组包
void ux_app_common_ota_transfer_fail(void)
{
}

// OTA重传超时处理函数
void ux_app_common_ota_retransmit_timeout(void)
{
}

// 实时检测是否持续收到ota数据包
void ux_app_common_ota_timeout_handler(void)
{
}

void ux_app_common_ota_data_recv(uint8_t *buf, uint16_t len)
{
}

void ux_app_common_ota_reset_all_env(void)
{
}


module_validate_result_e ux_app_common_module_validator(ux_app_event_id_t event_id, const cmd_params *params)
{
    switch (event_id)
    {
        case SET_EQ_MODE_EVENT:
        case SET_BASS_BOOST_SWITCH_EVENT:
        case SET_SPATIAL_SOUND_EVENT:
        case SET_DYNAMIC_SOUND_EVENT:
        case SET_ANC_MODE_EVENT:
        case SET_BUTTON_EVENT:
        case SET_LOW_LATENCY_SWITCH_EVENT:
        case SET_SLEEP_MODE_EVENT:
        case SET_FACTORY_RESET_EVENT:
        case SEND_FIRMWARE_SIZE_VERSION_EVENT: 
            break;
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
}