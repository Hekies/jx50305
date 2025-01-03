#include <stdint.h>
#include "user_debug.h"
#include "ux_box_analysis.h"
#include "string.h"

    
#define BOX_CMD_TAIL	    (0x5A)
#define BOX_CMD_HEAD_POS	(0)
#define BOX_CMD_CMD_POS		(BOX_CMD_HEAD_POS + 1)
#define BOX_CMD_DATA_POS	(BOX_CMD_CMD_POS + 1)
#define BOX_CMD_TAIL_POS	(BOX_CMD_DATA_POS + 1)
    
    
    typedef struct
    {
        user_box_uart_head box_head;
        user_box_uart_cmd  box_cmd;
        uint8_t box_data;
        uint8_t box_tail;
        uint8_t box_crc_l;
        uint8_t box_crc_h;
    }user_box_cmd_rsp_s;
    
    typedef struct
    {
        user_box_uart_head box_head;
        user_box_uart_cmd  box_cmd;
        uint8_t box_data;
        uint8_t box_tail;
    }user_box_cmd_rcv_s;
    
    typedef struct
    {
        user_box_uart_head box_head;
        user_box_uart_cmd  box_cmd;
        uint8_t box_data_len;
        uint8_t box_data[6];
        uint8_t box_tail;
        uint8_t box_crc_l;
        uint8_t box_crc_h;
    }user_box_cmd_rsp_mac_s;
    
    typedef struct
    {
        user_box_uart_head box_head;
        user_box_uart_cmd  box_cmd;
        uint8_t box_data_len;
        uint8_t box_data;
        uint8_t box_tail;
        uint8_t box_crc_l;
        uint8_t box_crc_h;
    }user_box_cmd_rsp_set_mac_s;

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
    TRACE(1,"user_box_uart_data_handle");
    static user_box_cmd_rcv_s box_cmd_receive;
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
    
	memcpy(&box_cmd_receive, buf + valid_head, sizeof(user_box_cmd_rcv_s));
    if (box_cmd_receive.box_head == BOX_SEND_LEFT) {
        g_box_data.side = SIDE_LEFT;
    } else if (box_cmd_receive.box_head == BOX_SEND_RIGHT) {
        g_box_data.side = SIDE_RIGHT;
    } if (box_cmd_receive.box_head == BOX_SEND_RIGHT_LEFT) {
        g_box_data.side = SIDE_BOTH;
    }
    g_box_data.cmd = box_cmd_receive.box_cmd;

    if(g_box_data.cmd == BOX_UART_GET_LOCAL_MAC || g_box_data.cmd == BOX_UART_GET_PEER_ADDR || g_box_data.cmd == BOX_UART_GET_LOCAL_ADDR || \
		g_box_data.cmd == BOX_UART_GET_TWS_ADDR || g_box_data.cmd == BOX_UART_WRITE_RAMDOM) {
        g_box_data.data = (buf + BOX_CMD_DATA_POS + 1 + valid_head);
    } else if(g_box_data.cmd == BOX_UART_SET_MAC) {
        g_box_data.data = (buf + BOX_CMD_DATA_POS + 1 + valid_head);
        g_box_data.len = 6;
    } else {
        g_box_data.data = (buf + BOX_CMD_DATA_POS + valid_head);
    }
    TRACE(0, "user_box_uart_data_handle %d, %d", g_box_data.side, g_box_data.cmd);
    return g_box_data;
}

static uint8_t user_box_uart_receive_decode_onecmd(uint8_t *buf, uint8_t len)
{
    int8_t headoffset = 0;
    for(headoffset = 0; headoffset<len-4; headoffset++ )
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS] == BOX_CMD_TAIL)
            break;
    }
    for(headoffset = 0; headoffset<len-6; headoffset++ ) //æ™®é€šæŒ‡ä»�?
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS] == BOX_CMD_TAIL)
            break;
    }
    for(headoffset = 0; headoffset<len-7; headoffset++ )//è¯»è“ç‰™åœ°å€çš„æŒ‡ä»¤æ ¼å¼ä¸­åŠ å…¥äº†lenå­—æ®�?1byte
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS + 1] == BOX_CMD_TAIL) //+1ï¼š+lenæ‰€å çš�?byte
            break;
    }
    for(headoffset = 0; headoffset<len-11; headoffset++ )//å†™è“ç‰™åœ°å€çš„æŒ‡ä»¤æ ¼å¼ä¸­åŠ å…¥äº†lenå­—æ®�?1byte dataå­—æ®�?6byte
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS + 6] == BOX_CMD_TAIL) //+1ï¼š+lenæ‰€å çš�?byte
            break;
    }
    return headoffset;
}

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

    bool received_cmd_valid = false;

    uint8_t box_head = *(buf + BOX_CMD_HEAD_POS + valid_head);
    uint8_t box_cmd = *(buf + BOX_CMD_CMD_POS + valid_head);
    uint8_t box_crc_l = 0;
    uint8_t box_crc_h = 0;
    uint16_t box_crc = 0;

    TRACE(0, "[%s] %d, %d, %d", __func__, valid_head, box_head, box_cmd);

    if((box_head < BOX_SEND_LEFT &&  box_head > BOX_SEND_RIGHT_LEFT)) {
        return BOX_CMD_HEAD_ERROR;
    }
    if (len < 4)
    {
        TRACE(0,"box len error return ");
        return BOX_CMD_LEN_ERROR;
    }
    box_crc = CRC16(buf, (len - 2));
    box_crc_l = 0xFF & box_crc;
    box_crc_h = (uint8_t)(0xFF & (box_crc >> 8));
    TRACE(2, "box_crc_l: %2x box_crc_h: %2x", box_crc_l, box_crc_h);
    if ((box_crc_h != *(buf + len - 1) || box_crc_l != *(buf + len - 2)) && box_cmd != BOX_UART_DLD && box_cmd != FACTORY_UART_DLD_CMD) {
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
    if (box.cmd <= BOX_UART_BT_STATUS || box.cmd == BOX_UART_CLEAR_RESET) {
        box.len = 1;
        buf[2] = box.data[0];
    } else if (box.len != 0) {
        buf[2] = box.len;
        box.len += 1;
        memcpy(buf + 3, box.data, box.len);
    }

    buf[2 + box.len] = BOX_CMD_TAIL;
    uint16_t rsp_crc = CRC16(buf, 3 + box.len);
    buf[3 + box.len] = 0xFF & rsp_crc;
    buf[4 + box.len] = (uint8_t)(0xFF & (rsp_crc >> 8));
    *lenth = 5 + box.len;
}









