/***************************************************************************
 *
 * Copyright 2023-2024
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_spp_client.h*/
/*brief: 通信层供业务层调用*/

#ifndef __UX_APP_SPP_CLIENT_H__
#define __UX_APP_SPP_CLIENT_H__

#include "bluetooth_bt_api.h"

#define SPP_CLIENT_MAX_CHANNELS 2
#define MAX_SERVICE_NAME_LEN 31

typedef void (*ux_app_spp_client_callback_t)(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);
typedef void (*spp_client_factory_callback_t)(uint8_t *buf, uint8_t len);
typedef struct
{
    bool is_connected;
    bt_spp_channel_t *channel;
    uint8_t rfcomm_channel;
    ux_app_spp_client_callback_t receive_cb;
    ux_app_spp_client_callback_t connect_cb;
    ux_app_spp_client_callback_t disconnect_cb;
} spp_channel_info_t;

typedef struct
{
    uint8_t max_packet_num;
    uint16_t max_packet_size;
    uint8_t uuid[16];
    uint8_t rfcomm_channel[SPP_CLIENT_MAX_CHANNELS];
    ux_app_spp_client_callback_t receive_cb;
    ux_app_spp_client_callback_t connect_cb;
    ux_app_spp_client_callback_t disconnect_cb;
} spp_client_config_t;

extern spp_channel_info_t spp_channels[SPP_CLIENT_MAX_CHANNELS];

int ux_app_spp_client_register_factory_callback(spp_client_factory_callback_t callback);
bool ux_app_spp_client_init(const spp_client_config_t *config);
int ux_app_spp_client_recv_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param);
bool ux_app_spp_client_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);
void ux_app_spp_client_listen(void);
void ux_app_spp_client_remove_listen(void);
#endif //__UX_APP_SPP_CLIENT_H__