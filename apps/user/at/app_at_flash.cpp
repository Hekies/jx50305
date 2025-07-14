/***************************************************************************
 *
 * Copyright 2023-2024 liwei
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

#include "stdio.h"
#include "stdlib.h"
#include <string.h>
#include "app_at.h"
#include "app_at_flash.h"
#include "flash_config.h"
#include "ux_bt.h"

#include "at_system_cmd.h"
#include "at_bt_cmd.h"
#include "at_power_cmd.h"
#include "at_audio_cmd.h"
#include "at_ux_cmd.h"
#include "at_box_cmd.h"
#include "at_bsp_cmd.h"
#include "app_user.h"

int at_write_eq_value(FACTORY_IIR_CFG_T *eq_cfg, uint16_t crc16, uint16_t len)
{
    odm_factory_data.at_eq.eq_len = len;
    odm_factory_data.at_eq.crc16 = crc16;
    memset(&odm_factory_data.at_eq.eq_cfg, 0, sizeof(FACTORY_IIR_CFG_T));
    memcpy(&odm_factory_data.at_eq.eq_cfg, eq_cfg, sizeof(FACTORY_IIR_CFG_T));
    return 0;
}

int at_spk_calib_write_to_flash(FACTORY_IIR_CFG_T *eq_cfg,uint16_t crc16,uint16_t len)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    at_write_eq_value(eq_cfg, crc16, len);
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return 0;
}

int at_spk_calib_read_to_flash(factory_speaker_iir_eq_config *at_eq_cmd_buff)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    memcpy(at_eq_cmd_buff, &odm_factory_data.at_eq, sizeof(factory_speaker_iir_eq_config)); 

    return 0;
}

uint8_t at_market_region_read_to_flash(void)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return odm_factory_data.market_region;
}

void at_market_region_write_to_flash(uint8_t region)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    TRACE(0, "[at_market_region_write_to_flash][region:%d]", region);
    odm_factory_data.market_region = region;
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    return;
}

uint8_t at_ear_color_read_to_flash(void)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return odm_factory_data.ear_color;
}

void at_ear_color_write_to_flash(uint8_t color)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    odm_factory_data.ear_color = color;
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return;
}

int at_wear_offset0_read_to_flash(void)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return odm_factory_data.factory_wear_offset0;
}

int at_wear_offset0_write_to_flash(int offset)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    odm_factory_data.factory_wear_offset0 = offset;
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return 0;
}

int at_wear_offset1_read_to_flash(void)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return odm_factory_data.factory_wear_offset1;
}

int at_wear_offset1_write_to_flash(int offset)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    odm_factory_data.factory_wear_offset1 = offset;
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return 0;
}

void at_sn_read_to_flash(uint8_t *buff)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    memcpy(buff, &odm_factory_data.ear_sn, sizeof(odm_factory_data.ear_sn));
    return;
}

int at_sn_write_to_flash(uint8_t *buff)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    memcpy(&odm_factory_data.ear_sn, buff, sizeof(odm_factory_data.ear_sn));
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return 0;
}

void at_eq_read_to_flash(FACTORY_IIR_CFG_T *buff)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    memcpy(buff, &odm_factory_data.at_eq.eq_cfg, sizeof(odm_factory_data.at_eq.eq_cfg));
    return;
}

uint8_t at_tx_power_read_to_flash(void)
{
    pcba_factory_flash_read((uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));

    return pcba_factory_data.ear_tx_power;
}

void at_tx_power_write_to_flash(uint8_t power)
{
    pcba_factory_flash_read((uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));
    pcba_factory_data.ear_tx_power = power;
    pcba_factory_flash_write((uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));

    return;
}

uint8_t at_bt_name_read_to_flash(void)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return odm_factory_data.bt_name_flag;
}

void at_bt_name_write_to_flash(uint8_t flag)
{
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    odm_factory_data.bt_name_flag = flag;
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return;
}
