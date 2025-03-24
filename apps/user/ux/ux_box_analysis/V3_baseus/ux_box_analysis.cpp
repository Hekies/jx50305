#ifdef BOX_V3_BASEUS
#include <stdint.h>
#include "user_debug.h"
#include "ux_box_analysis.h"
#include "string.h"
#include "system.h"
#include "ux_main.h"
#include "tgt_hardware.h"

#define BOX_CMD_HEAD	    (0x55AA)
#define BOX_CMD_HEAD_H_POS	(0)
#define BOX_CMD_HEAD_L_POS	(1)
#define BOX_CMD_ID_POS      (BOX_CMD_HEAD_H_POS + 2)
#define BOX_CMD_CMD_POS		(BOX_CMD_ID_POS + 1)
#define BOX_CMD_DATALEN_POS	(BOX_CMD_CMD_POS + 1)
#define BOX_CMD_DATA_POS	(BOX_CMD_DATALEN_POS + 1)

static uint8_t CRC8(const uint8_t *buffer, uint8_t size)
{
    uint8_t i = 0;
    uint8_t crc = 0;
    if (NULL != buffer && size > 0) {
        while (size--) {
            crc ^= *buffer++;
            for (i = 0; i < 8; i++) {
                if (crc & 1) {
                    crc = (crc >> 1) ^ 0x8c;
                } else {
                    crc >>= 1;
                }
            }
        }
    }
    return crc;
}

static BOX_ANALYSIS_TYPE_T g_box_data = {
    .side = SIDE_INVALID,
    .id = ID_INVALID,
    .cmd = UART_CMD_INVALID,
    .len = 0,
    .data = NULL,
};

static BOX_ANALYSIS_TYPE_T user_box_uart_data_handle(uint8_t valid_head, uint8_t *buf, uint8_t len)
{
    uint8_t id = 0;
    uint8_t cmd = 0;
    uint8_t datalen = 0;
    uint8_t *data = 0;
    TRACE(1, "user_box_uart_data_handle");

    g_box_data = {
        SIDE_INVALID,
        ID_INVALID,
        UART_CMD_INVALID,
        0,
        NULL,
    };

	if (buf == NULL) {
        TRACE(1,"BOX buf null return!");
		return g_box_data;
	}

    id = *(buf + valid_head + 2);
    cmd = *(buf + valid_head + 3);
    datalen = *(buf + valid_head + 4);
    data = (buf + valid_head + 5);

    DUMP8("%02x ", data, (len - 6));
    TRACE(0, "data_len:%d", (len - 6));

    if (len > 23) {
        TRACE(0, "user_box_uart_data_handle len error");
        return g_box_data;
    }

    if (id != 0xFF) {
        TRACE(0, "user_box_uart_data_handle id error");
        return g_box_data;
    }
    g_box_data.id = ID_BASEUS_BOX;

    if (data[0] == BOX_SEND_LEFT) {
        g_box_data.side = SIDE_LEFT;
    } else if (data[0] == BOX_SEND_RIGHT) {
        g_box_data.side = SIDE_RIGHT;
    } else if (data[0] == BOX_SEND_RIGHT_LEFT) {
        g_box_data.side = SIDE_BOTH;
    } else {
        TRACE(0, "user_box_uart_data_handle side error");
        return g_box_data;
    }
    g_box_data.cmd = (user_box_uart_cmd)cmd;
    g_box_data.data = data;
    g_box_data.len = datalen;
    TRACE(0, "user_box_uart_data_handle %02x, %d, %d", g_box_data.id, g_box_data.side, g_box_data.cmd);
    return g_box_data;
}

static uint8_t user_box_uart_receive_decode_onecmd(uint8_t *buf, uint8_t len)
{
    int8_t headoffset = 0;
    return headoffset;
}

void ux_box_dld_handle(void)
{
    TRACE(0, "[ux_box_dld_handle]");
    system_event_send(UX_DLD_EVENT);
} 

const uint8_t fast_cmd_dld[4] = {0x51, 0x19, 0x00, 0x5a};
BOX_ERROE_CODE_T ux_box_data_decode_handle(uint8_t *buf, uint8_t len, BOX_ANALYSIS_TYPE_T *box)
{
    DUMP8("%02x ", buf, len);
    TRACE(0, "len:%d", len);

    if (memcmp(fast_cmd_dld, buf, 4) == 0) {
        ux_box_dld_handle();
        return BOX_CMD_OK;
    }

    g_box_data = {
        SIDE_INVALID,
        ID_INVALID,
        UART_CMD_INVALID,
        0,
        NULL,
    };
    
    uint8_t valid_head = 0;
    valid_head = user_box_uart_receive_decode_onecmd(buf, len);

    uint8_t box_head_h = *(buf + BOX_CMD_HEAD_H_POS + valid_head);
    uint8_t box_head_l = *(buf + BOX_CMD_HEAD_L_POS + valid_head);
    uint8_t box_id = *(buf + BOX_CMD_ID_POS + valid_head);
    uint8_t box_cmd = *(buf + BOX_CMD_CMD_POS + valid_head);
    uint8_t box_datalen = *(buf + BOX_CMD_DATALEN_POS + valid_head);
    uint8_t box_crc = 0;
    uint16_t box_head = ((box_head_h<<8) | (box_head_l));

    TRACE(0, "[ux_box_data_decode_handle] 0x%02x, 0x%04x, 0x%02x, 0x%02x, 0x%02x", valid_head, box_head, box_id, box_cmd, box_datalen);
    if (len < 4) {
        TRACE(0, "box len error return ");
        return BOX_CMD_LEN_ERROR;
    }

    if (box_head != BOX_CMD_HEAD) {
        TRACE(0, "box head error return ");
        return BOX_CMD_HEAD_ERROR;
    }

    box_crc = CRC8(buf, (len - 1));
    TRACE(0, "box_crc8:%2x", box_crc);

    if (box_crc != buf[len - 1]) {
        TRACE(0, "CRC error");

        *box = g_box_data;
        return BOX_CMD_CRC_ERROR;
    }

    *box = user_box_uart_data_handle(valid_head, buf, len);
    return BOX_CMD_OK;
}

void ux_box_data_code_handle(uint8_t *buf, uint8_t *lenth, BOX_ANALYSIS_TYPE_T box)
{
    TRACE(0, "[ux_box_data_code_handle] box.len:%d  box.side:[%d]", box.len, box.side);

    buf[0] = 0x55;
    buf[1] = 0xAA;
    buf[2] = box.id;

    if (box.cmd == BOX_UART_VHOUSE_CMD_GET_PAIR) {
        buf[3] = BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR;
    } else if (box.cmd == BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR) {
        buf[3] = BOX_UART_VHOUSE_CMD_SUCCESS;
    } else {
        buf[3] = box.cmd;
    }

    if (user_best_ibrt_struct.baseus_box_tws_pair == true) {
        buf[3] = BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR;
    }

    buf[4] = box.len;

    if (box.len != 0) {
        if (box.side == SIDE_RIGHT) {
            buf[5] = RIGHT_REPLY_BOX;
        } else {
            buf[5] = LEFT_REPLY_BOX;
        }

        if(box.cmd != FACTORY_UART_CAPSENSOR_WEAR_STATUS){
            memcpy((buf + 6), (box.data + 1), (box.len - 1));
        } else {
            memcpy((buf + 5), box.data, box.len);
        }
    }

    TRACE(0, "[ux_box_data_code_handle] [0]");
    DUMP8("%02x ", buf, (5 + box.len));

    uint8_t rsp_crc = CRC8(buf, (5 + box.len));
    buf[(5 + box.len)] = rsp_crc;
    *lenth = 5 + box.len + 1;

    TRACE(0, "[ux_box_data_code_handle] [1]");
    DUMP8("%02x ", buf, *lenth);
}
#endif