#include <stdint.h>
#include "user_debug.h"
#include "ux_box_analysis.h"
#include "string.h"

    
#define BOX_CMD_TAIL	    (0x5A)
#define BOX_CMD_HEAD_POS	(0)
#define BOX_CMD_CMD_POS		(BOX_CMD_HEAD_POS + 1)
#define BOX_CMD_DATALEN_POS	(BOX_CMD_CMD_POS + 1)
#define BOX_CMD_DATA_POS	(BOX_CMD_DATALEN_POS + 1)
    


static uint16_t CRC16(const uint8_t *buffer, uint32_t size)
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

static BOX_ANALYSIS_TYPE_T g_box_data = {
    .side = SIDE_INVALID,
    .cmd = UART_CMD_INVALID,
    .len = 0,
    .data = NULL,
};

static BOX_ANALYSIS_TYPE_T user_box_uart_data_handle(uint8_t valid_head, uint8_t *buf, uint8_t len)
{
    uint8_t head = 0;
    uint8_t cmd = 0;
    uint8_t datalen = 0;
    uint8_t *data = 0;
    TRACE(1,"user_box_uart_data_handle");

    g_box_data = {
        SIDE_INVALID,
        UART_CMD_INVALID,
        0,
        NULL,
    };
	if(buf == NULL){
        TRACE(1,"BOX buf null return!");
		return g_box_data;
	}
    head = *(buf + valid_head);
    cmd = *(buf + valid_head + 1);
    datalen = *(buf + valid_head + 2);
    data = (buf + valid_head + 3);

    if (len > 20) {
        return g_box_data;
    }
    if (head == BOX_SEND_LEFT) {
        g_box_data.side = SIDE_LEFT;
    } else if (head == BOX_SEND_RIGHT) {
        g_box_data.side = SIDE_RIGHT;
    } else if (head == BOX_SEND_RIGHT_LEFT) {
        g_box_data.side = SIDE_BOTH;
    } else {
        return g_box_data;
    }
    g_box_data.cmd = (user_box_uart_cmd)cmd;
    g_box_data.data = data;
    g_box_data.len = datalen;
    TRACE(0, "user_box_uart_data_handle %d, %d", g_box_data.side, g_box_data.cmd);
    return g_box_data;
}

static uint8_t user_box_uart_receive_decode_onecmd(uint8_t *buf, uint8_t len)
{
    int8_t headoffset = 0;
    return headoffset;
}

const uint8_t fast_cmd_dld[4] = {0x51, 0x19, 0x00, 0x5a};
BOX_ERROE_CODE_T ux_box_data_decode_handle(uint8_t *buf, uint8_t len, BOX_ANALYSIS_TYPE_T *box)
{

#if BOX_DEBUG_OPEN
    DUMP8("%02x ", buf, len);
    TRACE(1,"%s len:%d",__func__,len);
#endif
    g_box_data = {
        SIDE_INVALID,
        UART_CMD_INVALID,
        0,
        NULL,
    };
    //Cjunyu 21/09/06 +++
    uint8_t valid_head = 0;
    valid_head = user_box_uart_receive_decode_onecmd(buf,len);


    uint8_t box_head = *(buf + BOX_CMD_HEAD_POS + valid_head);
    uint8_t box_cmd = *(buf + BOX_CMD_CMD_POS + valid_head);
    uint8_t box_datalen = *(buf + BOX_CMD_DATALEN_POS + valid_head);
    uint8_t box_crc_l = 0;
    uint8_t box_crc_h = 0;
    uint16_t box_crc = 0;

    TRACE(0, "[%s] %2x, %2x, %2x, %2x", __func__, valid_head, box_head, box_cmd,box_datalen);
    if (len < 4)
    {
        TRACE(0,"box len error return ");
        return BOX_CMD_LEN_ERROR;
    }
    if((box_head < BOX_SEND_LEFT ||  box_head > BOX_SEND_RIGHT_LEFT)) {
        return BOX_CMD_HEAD_ERROR;
    }

    box_crc = CRC16(buf, (len - 2));
    box_crc_l = 0xFF & box_crc;
    box_crc_h = (uint8_t)(0xFF & (box_crc >> 8));
    TRACE(2, "box_crc_l: %2x box_crc_h: %2x,crc_h :%2x,crc_l :%2x", box_crc_l, box_crc_h,*(buf + box_datalen +4),*(buf + box_datalen +3));
    if (memcmp(fast_cmd_dld, buf, 4) == 0) {
        box->cmd = FACTORY_UART_DLD_CMD;
        box->len = 0;
        box->side = SIDE_BOTH;
        return BOX_CMD_OK;
    }
    
    if ((box_crc_h != *(buf + box_datalen +4) || box_crc_l != *(buf + box_datalen +3))) {
        TRACE(0, "CRC error");

        *box = g_box_data;
        return BOX_CMD_CRC_ERROR;
    }

    *box = user_box_uart_data_handle(valid_head, buf, len);
    return BOX_CMD_OK;
}


void ux_box_data_code_handle(uint8_t *buf, uint8_t *lenth, BOX_ANALYSIS_TYPE_T box)
{
    if (box.side == SIDE_RIGHT) {
        buf[0] = RIGHT_REPLY_BOX;
    } else {
        buf[0] = LEFT_REPLY_BOX;
    }
    buf[1] = box.cmd;
    if (box.len != 0) {
        buf[2] = box.len;
        memcpy(buf + 3, box.data, box.len);
    }

    uint16_t rsp_crc = CRC16(buf, 3 + box.len);
    buf[3 + box.len] = 0xFF & rsp_crc;
    buf[4 + box.len] = (uint8_t)(0xFF & (rsp_crc >> 8));
    *lenth = 5 + box.len;
}









