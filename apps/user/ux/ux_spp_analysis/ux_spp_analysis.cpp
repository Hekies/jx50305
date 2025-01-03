#include <stdint.h>
#include "user_debug.h"
#include "ux_spp_analysis.h"
#include "string.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif
#define SPP_DEBUG_OPEN 1
    
#define SPP_CMD_TAIL	    (0x5A)
#define SPP_CMD_HEAD_POS	(0)
#define SPP_CMD_CMD_POS		(SPP_CMD_HEAD_POS + 1)
#define SPP_CMD_DATA_POS	(SPP_CMD_CMD_POS + 1)
#define SPP_CMD_TAIL_POS	(SPP_CMD_DATA_POS + 1)
    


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

static SPP_ANALYSIS_TYPE_T g_spp_data = {
    .side = SIDE_INVALID,
    .cmd = SPP_CMD_INVALID,
    .len = 0,
    .data = NULL,
};

static SPP_ANALYSIS_TYPE_T user_factory_spp_data_handle(uint8_t valid_head, uint8_t *buf, uint8_t len)
{
    uint8_t head = 0;
    uint8_t cmd = 0;
    uint8_t datalen = 0;
    uint8_t *data = 0;
    TRACE(1,"[%s]", __func__);

    g_spp_data = {
        SIDE_INVALID,
        SPP_CMD_INVALID,
        0,
        NULL,
    };
	if(buf == NULL){
        TRACE(1,"SPP buf null return!");
		return g_spp_data;
	}
    head = *(buf + valid_head);
    cmd = *(buf + valid_head + 1);
    datalen = *(buf + valid_head + 2);
    data = (buf + valid_head + 3);

    if (len > 20) {
        return g_spp_data;
    }
    if (head == SPP_SEND_LEFT) {
        g_spp_data.side = SIDE_LEFT;
    } else if (head == SPP_SEND_RIGHT) {
        g_spp_data.side = SIDE_RIGHT;
    } else if (head == SPP_SEND_RIGHT_LEFT) {
        g_spp_data.side = SIDE_BOTH;
    } else {
        return g_spp_data;
    }
    g_spp_data.cmd = (user_factory_spp_cmd)cmd;
    g_spp_data.data = data;
    g_spp_data.len = datalen;
    TRACE(0, "[%s] %x, %x", __func__, g_spp_data.side, g_spp_data.cmd);
    return g_spp_data;
}

static uint8_t user_factory_spp_receive_decode_onecmd(uint8_t *buf, uint8_t len)
{
    int8_t headoffset = 0;
    // for(headoffset = 0; headoffset<len-4; headoffset++ )
    // {
    //     if(buf[headoffset]>=SPP_SEND_LEFT
    //         && buf[headoffset]<=SPP_SEND_RIGHT_LEFT
    //         && buf[headoffset+SPP_CMD_TAIL_POS] == SPP_CMD_TAIL)
    //         break;
    // }

    return headoffset;
}

SPP_ANALYSIS_TYPE_T ux_spp_data_decode_handle(uint8_t *buf, uint8_t len)
{

#if SPP_DEBUG_OPEN
    DUMP8("%02x ", buf, len);
    TRACE(1,"%s len:%d",__func__,len);
#endif
    g_spp_data = {
        SIDE_INVALID,
        SPP_CMD_INVALID,
        0,
        NULL,
    };
    //Cjunyu 21/09/06 +++
    uint8_t valid_head = 0;
    valid_head = user_factory_spp_receive_decode_onecmd(buf,len);

    bool received_cmd_valid = false;

    uint8_t spp_head = *(buf + SPP_CMD_HEAD_POS + valid_head);
    uint8_t spp_cmd = *(buf + SPP_CMD_CMD_POS + valid_head);
    uint8_t spp_crc_l = 0;
    uint8_t spp_crc_h = 0;
    uint16_t spp_crc = 0;

    TRACE(0, "%s %x, %x, %x", __func__, valid_head, spp_head, spp_cmd);

    if((spp_head >= SPP_SEND_LEFT &&  spp_head<= SPP_SEND_RIGHT_LEFT)) {
            received_cmd_valid = true;
    }

    if(received_cmd_valid)
    {
    	spp_crc = CRC16(buf, (len - 2));
		spp_crc_l = 0xFF & spp_crc;
	    spp_crc_h = (uint8_t)(0xFF & (spp_crc >> 8));
		TRACE(2, "spp_crc_l: %2x spp_crc_h: %2x", spp_crc_l, spp_crc_h);
		if ((spp_crc_h != *(buf + len - 1) || spp_crc_l != *(buf + len - 2))) {
			TRACE(0, "CRC error");
#ifdef MASS_DATA_DOT_ENABLED
            mass_data_dot_add_event_info(ERROR_ID_MCU_STABILITY, ERROR_INFO1_COMM_ERROR, ERROR_INFO2_RECEIVE_PACKET_CRC_ERROR, 0);
#endif
            return g_spp_data;
		}

        return user_factory_spp_data_handle(valid_head, buf, len);
    }

    return g_spp_data;
}


void ux_spp_data_code_handle(uint8_t *buf, uint8_t *lenth, SPP_ANALYSIS_TYPE_T spp)
{
    if (spp.side == SIDE_RIGHT) {
        buf[0] = RIGHT_REPLY_SPP;
    } else {
        buf[0] = LEFT_REPLY_SPP;
    }
    buf[1] = spp.cmd;
    if (spp.len != 0) {
        buf[2] = spp.len;
        memcpy(buf + 3, spp.data, spp.len);
    }

    uint16_t rsp_crc = CRC16(buf, 3 + spp.len);
    buf[3 + spp.len] = 0xFF & rsp_crc;
    buf[4 + spp.len] = (uint8_t)(0xFF & (rsp_crc >> 8));
    *lenth = 5 + spp.len;
}
