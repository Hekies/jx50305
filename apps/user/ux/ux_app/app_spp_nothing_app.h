/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __APP_SPP_NOTHING_APP_H__
#define __APP_SPP_NOTHING_APP_H__
#include "btapp.h"
#ifdef __cplusplus
extern "C" {
#endif

#define NT_RX_DATA_HANDLER_NUM     3


typedef void (*nt_app_rx_data_cb_t)(uint8_t * buf, uint16_t len, uint32_t rfcomm_handle);
typedef enum
{
    APP_NT_CONNECTION_STATE_DISCONNECTED = 0,
    APP_NT_CONNECTION_STATE_CONNECTED,
} bt_nt_connection_state_t;

typedef void (*app_nt_server_connection_state_callback)(bt_nt_connection_state_t state);
typedef void (*app_nt_server_receive_data_callback)(uint8_t *data, uint16_t data_len);
typedef void (*app_nt_server_tx_done_callback)(void);

typedef struct {
    app_nt_server_connection_state_callback spp_nt_connection_state_cb;
    app_nt_server_receive_data_callback spp_nt_recv_data_cb;
    app_nt_server_tx_done_callback      spp_nt_tx_done;
}app_nt_server_callback_t;


void app_spp_nothing_app_init(void);
bool app_nt_spp_send_data(uint8_t* ptrData, uint16_t length, uint32_t rfcomm_handle);
// bool app_nt_server_is_connected(void);
bool app_spp_nt_register_rx_handler(nt_app_rx_data_cb_t handler);
bool app_spp_nt_deregister_rx_handler(nt_app_rx_data_cb_t handler);
bt_bdaddr_t *app_spp_nt_get_remote_bt_addr(uint32_t rfcomm_handle);
uint32_t app_spp_nt_get_rfcomm_handle(uint8_t channel);
bt_bdaddr_t *app_spp_nt_get_curr_remote_bt_addr(void);
uint8_t app_spp_nt_get_channel(uint32_t rfcomm_handle);
bool app_nt_server_is_connected(void);
bool app_nt_channel_is_connected(uint8_t channel);
bool app_nt_rfcomm_is_connected(uint32_t rfcomm_handle);


#ifdef __cplusplus
}
#endif
#endif

