#ifndef __GSENSOR_H__
#define __GSENSOR_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t (*_GSR_INIT_P)(void);
typedef int32_t (*_GSR_OPEN_P)(void);
typedef int32_t (*_GSR_CLOSE_P)(void);
typedef int32_t (*_GSR_GET_DATA_P)(int16_t *data, int16_t len);
typedef int32_t (*_GSR_GET_STATE_P)(uint8_t state);
typedef int32_t (*_GSR_RESET_INTERRUPT_P)(void);
typedef int32_t (*_GSR_GET_TAP_RATIO_P)(void);

typedef struct {
    _GSR_INIT_P init;
    _GSR_OPEN_P open;
    _GSR_CLOSE_P close;
    _GSR_GET_DATA_P get_data;
    _GSR_GET_STATE_P get_state;
    _GSR_RESET_INTERRUPT_P reset_interrupt;
    _GSR_GET_TAP_RATIO_P get_tap_ratio;
} GSENSOR_OPERATE_T;

typedef struct {
    int16_t *fifo;
    int16_t fifo_len;
    int16_t x;
    int16_t y;
    int16_t z;
} GSENSOR_DATA_T;

uint32_t gsensor_msg_handle(uint8_t type, uint8_t *value, uint8_t len);

void gsensor_status_get_timer(void);

/*
*设置声道对应的gsensor的左右
*side:CYWEE_SIDE_RIGHT/CYWEE_SIDE_LEFT
*/
void gsensor_side_local_set(uint8_t side);

/*获取声道对应的gsensor左右
*return:gsensor---CYWEE_SIDE_RIGHT
*       gsensor---CYWEE_SIDE_LEFT
*/
uint8_t gsensor_side_local_get(void);

#ifdef __cplusplus
}
#endif

#endif

