#ifndef __UART_H__
#define __UART_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*UART_TX)(uint8_t * buf, uint16_t len);
typedef void (*UART_TX_DONE)(void);
typedef void (*UART_RX)(uint8_t * buf, uint8_t len);

typedef struct {
    UART_TX tx;
    UART_TX_DONE tx_done;
    UART_RX rx;
} UART_OPERATE_T;

void send_msg_to_box(uint8_t * buf, uint16_t len);

void send_msg_to_box_complete(void);

void uart_init(UART_OPERATE_T uart_operat);


#ifdef __cplusplus
}
#endif
#endif


