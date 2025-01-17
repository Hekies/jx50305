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

const ux_app_common_event_func_handle_t ux_app_common_event_func_handle[] = {
    {GET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT, handle_get_current_noise_reduction},
    {SET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT, handle_set_one_bring_two_enable},
    {GET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT, handle_get_one_bring_two_enable},
    {GET_PAIRED_DEVICE_LIST_IOT_CTRL_EVENT, handle_get_paired_device_list},
};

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

static uint16_t ux_app_common_calc_crc16(const uint8_t *buf, uint32_t len)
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

bool ux_app_common_try_find_full_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length, uint8_t *out_buf, uint16_t *out_len)
{
    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet \n");
    DUMP8("0x%02x ", ptrData, length);

    // 基本参数检查
    if (ptrData == NULL || out_buf == NULL || out_len == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet invalid parameters \n");
        return false;
    }

    // 协议中一包至少10字节（SOF(1) + Control(2) + Command(2) + Length(2) + FSN(1) + Checksum(2) = 10字节）
    // 若数据长度小于10字节，不可能有一完整包
    if (length < 10)
    {
        APP_LOG_DBG(0, "ux_app_common_try_find_full_packet length < 10, no full packet\n");
        return false;
    }

    // 最多尝试的起始位置不应超过 length - 10，因为最小包长是10
    // 因此可以根据 length 与最小包长度进行限制
    uint16_t max_start_index = (length > 10) ? (uint16_t)(length - 10) : 0;

    for (uint16_t i = 0; i <= max_start_index; i++)
    {
        // 找到0x55作为帧头
        if (ptrData[i] == PACKET_SOF)
        {
            // 确保可以安全访问 i+5, i+6 这两个字节
            if ((i + 6) >= length)
            {
                // 剩余数据不足以读取长度字段，不能确定完整包
                continue;
            }

            // 读出Length字段（2字节小端）
            uint16_t len = (uint16_t)((ptrData[i + 5]) | (ptrData[i + 6] << 8));

            // 根据协议计算总包长度：头(1+2+2+2+1+2=10字节) + payload长度
            uint16_t total_len = (uint16_t)(10 + len);

            // 防止计算溢出及越界检查
            // i + total_len 如果超过 length，就不是完整包
            if ((uint32_t)i + (uint32_t)total_len > (uint32_t)length)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet length exceed \n");
                continue; // 不返回false，可能后面还有机会匹配完整包
            }

            if (total_len > PAYLOAD_MAX_SIZE)
            {
                APP_LOG_DBG(0, "ux_app_common_try_find_full_packet packet too large (%d bytes)\n", total_len);
                continue;
            }

            // 将数据拷贝到 out_buf
            memcpy(out_buf, &ptrData[i], total_len);
            *out_len = total_len;

            APP_LOG_DBG(0, "ux_app_common_try_find_full_packet found full packet total_len:%d\n", total_len);
            return true;
        }
    }

    APP_LOG_DBG(0, "ux_app_common_try_find_full_packet not found full packet \n");
    return false;
}

bool ux_app_common_calc_checksum(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    uint16_t checksum = 0;
    uint16_t crc16 = 0;

    crc16 = ux_app_common_calc_crc16(ptrData, length - 2);
    checksum = (ptrData[length - 1] << 8) | (ptrData[length - 2]);

    if (crc16 == checksum)
    {
        APP_LOG_DBG(0, "ux_app_common_calc_checksum success \n");
        return true;
    }
    else
    {
        APP_LOG_DBG(0, "ux_app_common_calc_checksum failed \n");
        return false;
    }
}

bool ux_app_common_handle_business(bt_bdaddr_t remote, uint8_t *ptrData)
{
    if (ptrData == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business invalid parameters\n");
        return false;
    }

    // 将数据还原为common_packet_format进行处理
    common_packet_format pkt;
    pkt.sof = ptrData[0];
    pkt.control = (uint16_t)(ptrData[1] | (ptrData[2] << 8));
    pkt.command = (uint16_t)(ptrData[3] | (ptrData[4] << 8));
    pkt.length = (uint16_t)(ptrData[5] | (ptrData[6] << 8));
    pkt.fsn = ptrData[7];

    if (pkt.length > PAYLOAD_MAX_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business payload too large\n");
        return false;
    }

    memcpy(pkt.payload, &ptrData[8], pkt.length);

    APP_LOG_DBG(0, "ux_app_common_handle_business cmd:0x%04x \n", pkt.command);

    bool handled = false;
    for (size_t i = 0; i < sizeof(ux_app_common_event_func_handle) / sizeof(ux_app_common_event_func_handle_t); i++)
    {
        if (pkt.command == ux_app_common_event_func_handle[i].event_id)
        {
            ux_app_common_event_func_handle[i].event_func_handle(remote, &pkt);
            handled = true;
            break;
        }
    }

    if (!handled)
    {
        APP_LOG_DBG(0, "ux_app_common_handle_business no handler for cmd:0x%04x\n", pkt.command);
        return false;
    }

    // 将处理后的pkt写回ptrData，不计算CRC，在build_rsp时计算
    ptrData[0] = pkt.sof;
    ptrData[1] = (uint8_t)(pkt.control & 0xFF);
    ptrData[2] = (uint8_t)((pkt.control >> 8) & 0xFF);
    ptrData[3] = (uint8_t)(pkt.command & 0xFF);
    ptrData[4] = (uint8_t)((pkt.command >> 8) & 0xFF);
    ptrData[5] = (uint8_t)(pkt.length & 0xFF);
    ptrData[6] = (uint8_t)((pkt.length >> 8) & 0xFF);
    ptrData[7] = pkt.fsn;
    memcpy(&ptrData[8], pkt.payload, pkt.length);

    // CRC不在此处计算
    return true;
}

bool ux_app_common_build_rsp(bt_bdaddr_t remote, uint8_t *ptrData)
{
    if (ptrData == NULL)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp invalid parameters\n");
        return false;
    }

    // 解析数据包到pkt结构
    common_packet_format pkt;
    pkt.sof = ptrData[0];
    pkt.control = (uint16_t)(ptrData[1] | (ptrData[2] << 8));
    pkt.command = (uint16_t)(ptrData[3] | (ptrData[4] << 8));
    pkt.length = (uint16_t)(ptrData[5] | (ptrData[6] << 8));
    pkt.fsn = ptrData[7];

    if (pkt.length > PAYLOAD_MAX_SIZE)
    {
        APP_LOG_DBG(0, "ux_app_common_build_rsp payload too large\n");
        return false;
    }

    memcpy(pkt.payload, &ptrData[8], pkt.length);

    // 清除Command最高位（请求为1，响应为0）
    pkt.command &= 0x7FFF;

    // 根据协议重打包
    // total_len = 10 + payload_len
    uint16_t total_len = (uint16_t)(10 + pkt.length);
    uint8_t tempBuf[10 + PAYLOAD_MAX_SIZE];

    tempBuf[0] = pkt.sof;
    tempBuf[1] = (uint8_t)(pkt.control & 0xFF);
    tempBuf[2] = (uint8_t)((pkt.control >> 8) & 0xFF);
    tempBuf[3] = (uint8_t)(pkt.command & 0xFF);
    tempBuf[4] = (uint8_t)((pkt.command >> 8) & 0xFF);
    tempBuf[5] = (uint8_t)(pkt.length & 0xFF);
    tempBuf[6] = (uint8_t)((pkt.length >> 8) & 0xFF);
    tempBuf[7] = pkt.fsn;

    memcpy(&tempBuf[8], pkt.payload, pkt.length);

    // 计算CRC16(从SOF开始到payload结束)
    uint16_t crc = ux_app_common_calc_crc16(tempBuf, (uint32_t)(8 + pkt.length));
    tempBuf[8 + pkt.length] = (uint8_t)(crc & 0xFF);
    tempBuf[9 + pkt.length] = (uint8_t)((crc >> 8) & 0xFF);

    // 拷贝回ptrData
    memcpy(ptrData, tempBuf, total_len);

    APP_LOG_DBG(0, "ux_app_common_build_rsp success, total_len=%d\n", total_len);
    DUMP8("0x%02x ", ptrData, total_len);

    return true;
}

void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bool ret = false;
    uint8_t full_packet[10 + PAYLOAD_MAX_SIZE + 2]; // 最大包长度（10字节头 + payload + 2字节CRC）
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

    // 3.处理业务逻辑 不需要传入length因为这里是完整包
    ret = ux_app_common_handle_business(remote, full_packet);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet handle business error\n");
        return;
    }

    // 4.构建响应包
    ret = ux_app_common_build_rsp(remote, full_packet);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet build response error\n");
        return;
    }

    // 5.重新计算数据包长度（包括 SOF + Header + Payload + Checksum）
    uint16_t payload_len = (uint16_t)((full_packet[5]) | (full_packet[6] << 8)); // 从数据包中读取 Payload 长度
    full_packet_len = 10 + payload_len;                                          // 头部 (8) + Payload 长度 + 校验字段 (2)

    // 6.发送完整数据包
    APP_LOG_DBG(0, "ux_app_common_parse_packet full_packet_len:%d\n", full_packet_len);
    ret = ux_app_common_spp_send_data(remote, full_packet, full_packet_len);
    if (!ret)
    {
        APP_LOG_DBG(0, "ux_app_common_parse_packet send response error\n");
        return;
    }

    APP_LOG_DBG(0, "ux_app_common_parse_packet send response success\n");
}
