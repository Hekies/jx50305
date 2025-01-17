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
#ifndef __APP_SPP_TOTA_H__
#define __APP_SPP_TOTA_H__

#include "bt_sys_config.h"
#ifdef SDK_WITH_USER_PROGRAM
#include "spp_service.h"
#endif

#define MAX_SPP_PACKET_SIZE          RFCOMM_DEFAULT_MTU

#define MAX_SPP_PACKET_NUM           2

#define TOTA_SPP_TX_BUF_SIZE        (MAX_SPP_PACKET_SIZE*MAX_SPP_PACKET_NUM)

#define TOTA_RX_BUF_SIZE            (MAX_SPP_PACKET_SIZE*MAX_SPP_PACKET_NUM)

using namespace std;


typedef struct{
    void (*connected_cb)(void);
    void (*disconnected_cb)(void);
    void (*tx_done_cb)(void);
    void (*rx_cb)(uint8_t * buf, uint16_t len);
}tota_callback_func_t;

void app_spp_tota_init(const tota_callback_func_t *tota_callback_func);
bool app_spp_tota_send_data(uint8_t* ptrData, uint16_t length);

/* for sniff */
bool spp_tota_in_progress();

#ifdef SDK_WITH_USER_PROGRAM
typedef void (*spp_receive_func_typedef)(uint8_t *buf, uint8_t len);
int spp_receive_register_callback(spp_receive_func_typedef p);
int ux_app_spp_client_register_recv_callback(bt_spp_callback_t client_callback);
#endif /*SDK_WITH_USER_PROGRAM*/

#endif

