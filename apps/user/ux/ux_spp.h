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
#ifndef __UX_SPP_H__
#define __UX_SPP_H__

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void ux_spp_init(void);
void ux_send_to_spp(uint8_t *data, uint8_t lenth);


#ifdef __cplusplus
}
#endif
#endif

