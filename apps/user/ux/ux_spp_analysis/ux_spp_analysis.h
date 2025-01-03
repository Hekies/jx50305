#ifndef __UX_SPPANALYSIS_H__
#define __UX_SPPANALYSIS_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SIDE_INVALID,
    SIDE_LEFT,
    SIDE_RIGHT,
    SIDE_BOTH,
}SIDE_TYPE_T;

typedef enum {
    SPP_SEND_LEFT = 0x51,
    SPP_SEND_RIGHT = 0x52,
    SPP_SEND_RIGHT_LEFT = 0x53,
    LEFT_REPLY_SPP = 0x54,
    RIGHT_REPLY_SPP = 0x55,
    SPP_HEAD_NUM,
}user_factory_spp_head;

typedef enum {
    SPP_CMD_INVALID = 0,

    FACTORY_SPP_CMD_START = 0x81,
    FACTORY_SPP_SET_TALK_MIC_CMD = FACTORY_SPP_CMD_START,
    FACTORY_SPP_SET_FF_MIC_CMD,
    FACTORY_SPP_SET_FB_MIC_CMD,
    FACTORY_SPP_CMD_END,

    SPP_CMD_NUM,
}user_factory_spp_cmd;

typedef struct {
    SIDE_TYPE_T side;
    user_factory_spp_cmd cmd;
    uint8_t len;
    uint8_t *data;
}SPP_ANALYSIS_TYPE_T;

SPP_ANALYSIS_TYPE_T ux_spp_data_decode_handle(uint8_t *buf, uint8_t len);
void ux_spp_data_code_handle(uint8_t *buf, uint8_t *lenth, SPP_ANALYSIS_TYPE_T box);

#ifdef __cplusplus
}
#endif




#endif

