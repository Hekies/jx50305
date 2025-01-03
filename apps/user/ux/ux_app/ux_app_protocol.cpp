/***********************
处理app模块协议解析、数据发送和接收
对外提供指令传入接口

********************************/

#include "ux_app_protocol.h"
#include "ux_app.h"
// #ifdef PRODUCT_PM136
#include "ble_datapath_server.h"
// #else
// #include "ble_datapath.h"
// #endif

static const uint16_t crc16_tab_ccmp[256] = { 0X0000, 0XC0C1, 0XC181, 0X0140, 0XC301, 0X03C0, 0X0280, 0XC241, 
0XC601, 0X06C0, 0X0780, 0XC741, 0X0500, 0XC5C1, 0XC481, 0X0440, 0XCC01, 0X0CC0, 0X0D80, 0XCD41, 0X0F00, 0XCFC1, 
0XCE81, 0X0E40, 0X0A00, 0XCAC1, 0XCB81, 0X0B40, 0XC901, 0X09C0, 0X0880, 0XC841, 0XD801, 0X18C0, 0X1980, 0XD941, 
0X1B00, 0XDBC1, 0XDA81, 0X1A40, 0X1E00, 0XDEC1, 0XDF81, 0X1F40, 0XDD01, 0X1DC0, 0X1C80, 0XDC41, 0X1400, 0XD4C1, 
0XD581, 0X1540, 0XD701, 0X17C0, 0X1680, 0XD641, 0XD201, 0X12C0, 0X1380, 0XD341, 0X1100, 0XD1C1, 0XD081, 0X1040, 
0XF001, 0X30C0, 0X3180, 0XF141, 0X3300, 0XF3C1, 0XF281, 0X3240, 0X3600, 0XF6C1, 0XF781, 0X3740, 0XF501, 0X35C0, 
0X3480, 0XF441, 0X3C00, 0XFCC1, 0XFD81, 0X3D40, 0XFF01, 0X3FC0, 0X3E80, 0XFE41, 0XFA01, 0X3AC0, 0X3B80, 0XFB41, 
0X3900, 0XF9C1, 0XF881, 0X3840, 0X2800, 0XE8C1, 0XE981, 0X2940, 0XEB01, 0X2BC0, 0X2A80, 0XEA41, 0XEE01, 0X2EC0, 
0X2F80, 0XEF41, 0X2D00, 0XEDC1, 0XEC81, 0X2C40,0XE401, 0X24C0, 0X2580, 0XE541, 0X2700, 0XE7C1, 0XE681, 0X2640, 
0X2200, 0XE2C1, 0XE381, 0X2340, 0XE101, 0X21C0, 0X2080, 0XE041, 0XA001, 0X60C0, 0X6180, 0XA141, 0X6300, 0XA3C1, 
0XA281, 0X6240, 0X6600, 0XA6C1, 0XA781, 0X6740, 0XA501, 0X65C0, 0X6480, 0XA441, 0X6C00, 0XACC1, 0XAD81, 0X6D40, 
0XAF01, 0X6FC0, 0X6E80, 0XAE41, 0XAA01, 0X6AC0, 0X6B80, 0XAB41, 0X6900, 0XA9C1, 0XA881, 0X6840, 0X7800, 0XB8C1, 
0XB981, 0X7940, 0XBB01, 0X7BC0, 0X7A80, 0XBA41, 0XBE01, 0X7EC0, 0X7F80, 0XBF41, 0X7D00, 0XBDC1, 0XBC81, 0X7C40, 
0XB401, 0X74C0, 0X7580, 0XB541, 0X7700, 0XB7C1, 0XB681, 0X7640, 0X7200, 0XB2C1, 0XB381, 0X7340, 0XB101, 0X71C0, 
0X7080, 0XB041, 0X5000, 0X90C1, 0X9181, 0X5140, 0X9301, 0X53C0, 0X5280, 0X9241, 0X9601, 0X56C0, 0X5780, 0X9741, 
0X5500, 0X95C1, 0X9481, 0X5440, 0X9C01, 0X5CC0, 0X5D80, 0X9D41, 0X5F00, 0X9FC1, 0X9E81, 0X5E40, 0X5A00, 0X9AC1, 
0X9B81, 0X5B40, 0X9901, 0X59C0, 0X5880, 0X9841, 0X8801, 0X48C0, 0X4980, 0X8941, 0X4B00, 0X8BC1, 0X8A81, 0X4A40, 
0X4E00, 0X8EC1, 0X8F81, 0X4F40, 0X8D01, 0X4DC0, 0X4C80, 0X8C41, 0X4400, 0X84C1, 0X8581, 0X4540, 0X8701, 0X47C0, 
0X4680, 0X8641, 0X8201, 0X42C0, 0X4380, 0X8341, 0X4100, 0X81C1, 0X8081, 0X4040 };

#define UX_APP_PROTOCOL_RECEIVE_PACKET_NUM 5
static iot_ctrl_packet_format packet_format[UX_APP_PROTOCOL_RECEIVE_PACKET_NUM] = {0};

static uint16_t app_ntlink_calculate_crc16(const uint8_t *buf, uint32_t len) 
{ 	
	uint16_t cksum = 0xFFFF; 
	uint8_t nTemp; 
	while (len--) 
	{ 
		nTemp = *buf++ ^ cksum; 
		cksum >>= 8; 
		cksum ^= crc16_tab_ccmp[nTemp];
	} 
		return cksum; 
}

bool check_packet_format_crc16(const uint8_t* packetdata, uint8_t datalen)
{
    uint16_t checksum = 0;
    uint16_t crc16 = 0;

    crc16 = app_ntlink_calculate_crc16(packetdata, datalen - 2);
    checksum =  (packetdata[datalen - 1] << 8) | (packetdata[datalen - 2]);
    IOT_PROTOCOL_DBG(1,"check_packet_format_crc16 crc16[0x%04x] checksum[0x%04x], \n",crc16, checksum);

    if(crc16 == checksum)
    {
        IOT_PROTOCOL_DBG(1,"check_packet_format_crc16 success\n");
        return true;
    }else
    {
        IOT_PROTOCOL_DBG(1,"check_packet_format_crc16 err\n");
        return false;
    }
}

void iot_ctrl_send_data(iot_ctrl_packet_format*packet_format, iot_ctrl_send_cb send_cb,uint32_t rfcomm_handle)
{
    uint8_t Sendbuf[sizeof(iot_ctrl_packet_format)] = {0};
    uint16_t cksum = 0xFFFF; 

    Sendbuf[0] = packet_format->sof;
    Sendbuf[1] = packet_format->control & 0xff;
    Sendbuf[2] = packet_format->control >> 8;
    Sendbuf[3] = packet_format->command & 0xff;
    Sendbuf[4] = packet_format->command >> 8;
    Sendbuf[5] = packet_format->length & 0xff;
    Sendbuf[6] = packet_format->length >> 8;
    Sendbuf[7] = packet_format->fsn;
    memcpy(Sendbuf + 8, packet_format->payload, packet_format->length);

    cksum = app_ntlink_calculate_crc16(Sendbuf, packet_format->length + 8);
    Sendbuf[8 + packet_format->length] = cksum & 0xff;
    Sendbuf[9 + packet_format->length] = cksum >> 8;

	
    IOT_PROTOCOL_DBG(1,"iot_ctrl_send_data: dataLength[%d]\n", packet_format->length + 10);
    DUMP8("0x%02x ", Sendbuf, packet_format->length + 10);

    if(send_cb)
    {
        send_cb(Sendbuf, packet_format->length + 10, rfcomm_handle);
    }
    
}

void iot_ctrl_protocol_build_packet_format(uint8_t *ptrData, uint16_t dataLength, uint32_t rfcomm_handle, iot_ctrl_receive_cb rcb)
{
    static uint8_t packet_index = 0;
    IOT_PROTOCOL_DBG(1, "decode ptrData: dataLength[%d]\n", dataLength);
    DUMP8("0x%02x ", ptrData, dataLength);

    if (ptrData[1] & 0x20) // check for crc; 1 means need check crc; 0 means don't need check
    {
        if (!check_packet_format_crc16(ptrData, dataLength))
        {
            return;
        }
    }
    if (++packet_index >= UX_APP_PROTOCOL_RECEIVE_PACKET_NUM)
    {
        packet_index = 0;
    }

	// 解析 Length 字段
    uint16_t length = ptrData[5] | (ptrData[6] << 8);

    // 检查是否超出缓冲区
    if (length > PAYLOAD_MAX_SIZE)
    {
        IOT_PROTOCOL_DBG(0, "zyx_code Payload length (%d) exceeds maximum allowed (%d).\n", length, PAYLOAD_MAX_SIZE);
        return;
    }

    if (dataLength < (8 + length + 2))
    { // 前8字节 + payload + CRC16
        IOT_PROTOCOL_DBG(0, "zyx_code Data length (%d) is smaller than expected total packet length (%d).\n", dataLength, 8 + length + 2);
        return;
    }

    packet_format[packet_index].sof = ptrData[0];
    packet_format[packet_index].control = (ptrData[1]) | (ptrData[2] << 8);
    packet_format[packet_index].command = (ptrData[3]) | (ptrData[4] << 8);
    packet_format[packet_index].length = (ptrData[5]) | (ptrData[6] << 8);
    packet_format[packet_index].fsn = ptrData[7];
    
	if (packet_format[packet_index].length > 0)
    {
        memcpy(packet_format[packet_index].payload, ptrData + 8, packet_format[packet_index].length);
    }
    packet_format[packet_index].crc16 = (ptrData[8 + packet_format[packet_index].length]) | (ptrData[9 + packet_format[packet_index].length] << 8);

    if (rcb)
    {
        rcb(rfcomm_handle, &(packet_format[packet_index]));
    }
}

void iot_ctrl_protocol_packet_decode(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle, iot_ctrl_receive_cb rcb)
{
    if(!ptrData || dataLength < 6)
    {
        return;
    }
    if(ptrData[0] == PACKET_SOF)
    {
        iot_ctrl_protocol_build_packet_format(ptrData, dataLength, rfcomm_handle, rcb);
    }
   
}

void iot_ctrl_app_capture_frame_packet(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle)
{
    IOT_PROTOCOL_DBG(1,"frame_packet ptrData: dataLength[%d] \n",dataLength);
    DUMP8("0x%02x ", ptrData, dataLength);
    
    for(uint16_t i = 0; i < dataLength - 2; i++)
    {
        if(ptrData[i] == PACKET_SOF)
        {
            uint16_t length = (ptrData[i + 5]) | (ptrData[i + 6] << 8);
            IOT_PROTOCOL_DBG(1,"iot_ctrl_app_capture_frame_packet: length[%d] \n",length);
            if((i + length + 10) > dataLength)
            {
                return;
            }
           
            iot_ctrl_protocol_packet_decode(ptrData + i, length + 10, rfcomm_handle, ux_app_receive_packet_application);
            // send_message_delay(IOT_CTRL_APP_EVENT_PACKET_DECODE, (void*)(ptrData + i), length + 10, 0, iot_ctrl_app_handle);
        }
    }
}

void iot_ctrl_app_receive(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle)
{
    IOT_PROTOCOL_DBG(1,"iot_ctrl_app_receive:rfcomm_handle[%d] ",rfcomm_handle);
    DUMP8("0x%02x ", ptrData, dataLength);
    ux_app_set_notify_flag(false);
    iot_ctrl_app_capture_frame_packet(ptrData, dataLength, rfcomm_handle);
}

extern void app_datapath_server_send_data_via_notification_for_app(uint8_t conidx, uint8_t* data, uint32_t len);
bool iot_app_ble_send_data(uint8_t* ptrData, uint16_t length, uint32_t rfcomm_handle){
	IOT_PROTOCOL_DBG(1,"ble ux_app ble_send_data:rfcomm_handle[%d], &07f=%d, length[%d]\n",rfcomm_handle, rfcomm_handle&0x7f, length);
	if(ux_app_get_ble_status())
    {//xqd
		//IOT_PROTOCOL_DBG(1,"*ux_app iot_app_ble_send_data:length[%d] \n",length);
		app_datapath_server_send_data_via_notification_for_app(rfcomm_handle&0x7f, ptrData, length);
        // app_datapath_server_send_data_via_notification_simple(ptrData, length);
    }
    return true;
}


