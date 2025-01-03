/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <stdio.h>
#include <string.h>
#include "hal_trace.h"
#include "hal_iomux.h"
#include "communication_svr.h"
#include "math.h"
#include "cmsis_os.h"
#include "gpio_config.h"
#include "uart.h"


UART_OPERATE_T uart_opt = {
    .tx = (UART_TX)communication_send_buf,
    .tx_done = NULL,
    .rx = NULL,
};


void send_msg_to_box(uint8_t * buf, uint16_t len)
{
    if (uart_opt.tx == NULL) {
        return;
    }
    uart_opt.tx(buf, len);
}

void send_msg_to_box_complete(void)
{
    if (uart_opt.tx_done == NULL) {
        return;
    }
    uart_opt.tx_done();
}

void uart_init(UART_OPERATE_T uart_operat)
{
    communication_init();
    uart_operat.tx = uart_opt.tx;
    uart_opt = uart_operat;
    communication_receive_register_callback(uart_operat.rx);
}

