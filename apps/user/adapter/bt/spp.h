#ifndef __SPP_H__
#define __SPP_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*SPP_TX)(uint8_t * buf, uint8_t len);
typedef void (*SPP_TX_DONE)(void);
typedef void (*SPP_RX)(uint8_t * buf, uint8_t len);

typedef struct {
    SPP_TX tx;
    SPP_RX rx;
} SPP_OPERATE_T;

void send_msg_to_spp(uint8_t * buf, uint16_t len);

void spp_init(SPP_OPERATE_T spp_operat);


#ifdef __cplusplus
}
#endif
#endif
