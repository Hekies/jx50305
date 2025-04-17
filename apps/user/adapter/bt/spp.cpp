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
#include "math.h"
#include "cmsis_os.h"
#include "spp.h"
#include "app_spp_tota.h"
#include "ux_app_spp_client.h"
#include "ux_app_protocol_manager.h"

SPP_OPERATE_T spp_opt = {
    .tx = NULL,
    .rx = NULL,
};

void send_msg_to_spp(uint8_t *buf, uint16_t len)
{
#ifdef TOTA_v2
    app_spp_tota_send_data(buf, len);
#else
   bt_bdaddr_t remote;
    if (ux_app_protocol_manager_is_app_connected(&remote))
    {
        ux_app_protocol_manager_send_data(remote, buf, len);
    }
#endif
}

void spp_init(SPP_OPERATE_T spp_operat)
{
    spp_operat.tx = spp_opt.tx;
    spp_opt = spp_operat;
#ifdef TOTA_v2
    spp_receive_register_callback(spp_operat.rx);
#else
    ux_app_spp_client_register_factory_callback(spp_operat.rx);
#endif
}
