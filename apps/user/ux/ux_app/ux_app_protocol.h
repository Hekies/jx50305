#ifndef __UX_APP_PROTOCOL_H__
#define __UX_APP_PROTOCOL_H__
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_LOG_TAG "[APP] "   //shorter this tag

#define IOT_PROTOCOL_DBG(num,str,...)   TRACE(num,PROTOCOL_LOG_TAG"" str, ##__VA_ARGS__)             // DEBUG OUTPUT
#define IOT_PROTOCOL_MSG(num,str,...)   TRACE(num,PROTOCOL_LOG_TAG"" str, ##__VA_ARGS__)             // MESSAGE OUTPUT
#define IOT_PROTOCOL_ERR(num,str,...)   TRACE(num,PROTOCOL_LOG_TAG"err:""" str, ##__VA_ARGS__)       // ERROR OUTPUT

#define IOT_PROTOCOL_FUNC_LINE()    TRACE(2,PROTOCOL_LOG_TAG"%s:%d\n", __FUNCTION__, __LINE__)
#define IOT_PROTOCOL_FUNC_IN()      TRACE(1,PROTOCOL_LOG_TAG"%s ++++\n", __FUNCTION__)
#define IOT_PROTOCOL_FUNC_OUT()     TRACE(1,PROTOCOL_LOG_TAG"%s ----\n", __FUNCTION__)

#define PAYLOAD_MAX_SIZE 128*3

#define PROTOCOL_VERSION "4.0"
#define PACKET_SOF  (0x55)

typedef struct {
    uint8_t sof;
    uint8_t fsn;
    uint16_t control;
    uint16_t command;
    uint16_t length;
    uint8_t payload[PAYLOAD_MAX_SIZE];
    uint16_t crc16;
}iot_ctrl_packet_format;

typedef bool (*iot_ctrl_send_cb)(uint8_t*, uint16_t, uint32_t);
typedef void (*iot_ctrl_receive_cb)(uint32_t, iot_ctrl_packet_format*);
void iot_ctrl_send_data(iot_ctrl_packet_format*packet_format, iot_ctrl_send_cb send_cb, uint32_t rfcomm_handle);
void iot_ctrl_protocol_packet_decode(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle, iot_ctrl_receive_cb rcb);
void iot_ctrl_app_receive(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle);
bool iot_app_ble_send_data(uint8_t* ptrData, uint16_t length, uint32_t rfcomm_handle);

#ifdef __cplusplus
}
#endif

#endif


