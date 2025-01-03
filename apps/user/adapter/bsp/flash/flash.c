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
#include "hal_trace.h"
#include <string.h>
#include "norflash_api.h"
#include "cmsis.h"
#include "pmu.h"
#include "flash.h"

extern uint32_t __user_data_start[];
extern uint32_t __user_data_end[];
extern uint32_t __user_battery_start[];
extern uint32_t __user_battery_end[];
extern uint32_t __mass_data_start[];
extern uint32_t __mass_data_end[];
extern uint32_t __pcba_factory_start[];
extern uint32_t __pcba_factory_end[];
extern uint32_t __odm_factory_start[];
extern uint32_t __odm_factory_end[];


const user_flash_cfg_t flash_info_config[USER_FLASH_ID_MAX] = {
    {(uint8_t)USER_DATA_TYPE, (uint8_t)NORFLASH_API_MODULE_ID_USER_DATA, (uint32_t)__user_data_start, (uint32_t)__user_data_end},
    {(uint8_t)USER_BAT_TYPE, (uint8_t)NORFLASH_API_MODULE_ID_USER_BATTERY, (uint32_t)__user_battery_start, (uint32_t)__user_battery_end},
    {(uint8_t)MASS_DATA_TYPE, (uint8_t)NORFLASH_API_MODULE_ID_MASS_DATA, (uint32_t)__mass_data_start, (uint32_t)__mass_data_end},
    {(uint8_t)PCBA_FACTORY_TYPE, (uint8_t)NORFLASH_API_MODULE_ID_PCBA_FACTORY, (uint32_t)__pcba_factory_start, (uint32_t)__pcba_factory_end},
    {(uint8_t)ODM_FACTORY_TYPE, (uint8_t)NORFLASH_API_MODULE_ID_ODM_FACTORY, (uint32_t)__odm_factory_start, (uint32_t)__odm_factory_end},
};

#define USER_UI_SECTION_SIZE    0x1000

static uint8_t flash_get_api_id(uint32_t addr)
{
    for (uint8_t i = 0; i < USER_FLASH_ID_MAX; i++) {
        if (addr >= flash_info_config[i].start_addr && addr < flash_info_config[i].end_addr) {
            return flash_info_config[i].api_id;
        }
    }
    return NORFLASH_API_MODULE_ID_COUNT;
}

void flash_init(uint8_t id)
{
    enum NORFLASH_API_RET_T result;
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;

    hal_norflash_get_size(HAL_FLASH_ID_0,
               NULL,
               &block_size,
               &sector_size,
               &page_size);
    result = norflash_api_register(flash_info_config[id].api_id,
                    HAL_FLASH_ID_0,
                    (flash_info_config[id].start_addr),
                    flash_info_config[id].end_addr - flash_info_config[id].start_addr,
                    block_size,
                    sector_size,
                    page_size,
                    flash_info_config[id].end_addr - flash_info_config[id].start_addr,
                    NULL
                    );
    TRACE(0, "flash_init id = %d, start_addr = %x, end_addr = %x", id, flash_info_config[id].start_addr, flash_info_config[id].end_addr);
    ASSERT(result == NORFLASH_API_OK,"nv_userdata_init: module register failed! result = %d.",result);
}

uint8_t flash_read_data(uint32_t addr, uint8_t *data, uint32_t len)
{
	uint32_t lock;
    enum NORFLASH_API_RET_T res;
    uint8_t api_id = 0;
    lock = int_lock_global();
    api_id = flash_get_api_id(addr);

    if (api_id != NORFLASH_API_MODULE_ID_COUNT) {
        res = norflash_api_read(api_id, (uint32_t)addr, (uint8_t *)data, len);
    } else {
        res = NORFLASH_API_BAD_MOD_ID;
    }
    int_unlock_global(lock);

    if (res == NORFLASH_API_OK) {
        return true;
    }
    return false;
}

uint8_t flash_write_data(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t lock;
    enum NORFLASH_API_RET_T res1;
    enum NORFLASH_API_RET_T res2;

    uint8_t api_id = 0;
    lock = int_lock_global();
    pmu_flash_write_config();
    api_id = flash_get_api_id(addr);

    if (api_id != NORFLASH_API_MODULE_ID_COUNT) {
        res1 = norflash_api_erase(api_id, (uint32_t)addr / 0x1000 * 0x1000, (len / 0x1000 + ((len % 0x1000) == 0 ? 0 : 1)) * 0x1000, true);
        res2 = norflash_api_write(api_id, (uint32_t)addr, (const uint8_t *)data, len, false);
        pmu_flash_read_config();
    } else {
        res1 = NORFLASH_API_BAD_MOD_ID;
        res2 = NORFLASH_API_BAD_MOD_ID;
    }
    int_unlock_global(lock);
    if ((res1 == NORFLASH_API_OK) && (res2 == NORFLASH_API_OK)) {
        return true;
    }
    return false;
}

uint8_t flash_write_loop_data(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t lock;
    enum NORFLASH_API_RET_T res1;

    uint8_t api_id = 0;
    lock = int_lock_global();
    pmu_flash_write_config();
    api_id = flash_get_api_id(addr);
    if (api_id != NORFLASH_API_MODULE_ID_COUNT) {
        res1 = norflash_api_write(api_id, (uint32_t)addr, (const uint8_t *)data, len, false);

        pmu_flash_read_config();
    } else {
        res1 = NORFLASH_API_BAD_MOD_ID;
    }
    int_unlock_global(lock);

    if ((res1 == NORFLASH_API_OK)) {
        return true;
    }
    return false;
}



