#include <stdio.h>
#include <string.h>
#include "flash.h"
#include "flash_config.h"
#include "user_debug.h"


#ifdef FLASH_DEBUG_OPEN
#define FLASH_TRACE(n, s, ...)      TRACE(n, "[FLASH]" s, ##__VA_ARGS__)
#else
#define FLASH_TRACE(...)
#endif

#define FLASH_SECTOR_SIZE  4096



#define FALSH_BAKUP_USER_DATA_ADDR (flash_info_config[USER_DATA_TYPE].start_addr + FLASH_SECTOR_SIZE)
#define FALSH_BAKUP_USER_DATA_LEN FLASH_SECTOR_SIZE

#define FALSH_MAIN_USER_DATA_ADDR (flash_info_config[USER_DATA_TYPE].start_addr)
#define FALSH_MAIN_USER_DATA_LEN FLASH_SECTOR_SIZE

enum{
    USER_FALSH_V0 = 0,
    USER_FALSH_V1,
    USER_FALSH_V2,
    USER_FALSH_V3,
    USER_FALSH_V4,
    USER_FALSH_V5,
    USER_FALSH_V6,
    USER_FALSH_VMAX
}USER_FALSH_VERSION;


/*user flash struct*/
/* checksum 4bytes | version 4bytes | len 4bytes | user data*/

#define USER_DATA_CHECKSUM_SIZE 4
#define USER_DATA_VERSION_SIZE 4
#define USER_DATA_LEN_SIZE 4

typedef struct{
    uint32_t check_sum;
    uint32_t version;
    uint32_t size;
}USER_DATA_HEAD_T;


static uint8_t user_fasslh_init_finish = 0;
USER_FALSH_RET_T user_flash_init(uint8_t *data, uint16_t  lenth)
{
    flash_init(USER_DATA_TYPE);
    user_fasslh_init_finish = 1;
    return read_flash_user_data_with_bakup(data, lenth);
}
 
uint32_t get_checksum(uint8_t *data, uint16_t length) {
    const uint32_t polynomial = 0xEDB88320;
    uint32_t crc = ~0;
 
    while (length--) {
        uint8_t b = *data++;
        for (uint32_t i = 0x80; i > 0; i >>= 1) {
            bool bit = crc & 0x80000000;
            if (b & i) bit = !bit;
            crc <<= 1;
            if (bit) crc ^= polynomial;
        }
        crc &= 0xFFFFFFFF;
    }
 
    return ~crc;
}

static USER_FALSH_RET_T read_flash_user_data(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint8_t res = 0;
    USER_DATA_HEAD_T head;
    uint32_t check_sum = 0;
    FLASH_TRACE(0, "read_flash_user_data  %x, %d", addr, __LINE__);
    res = flash_read_data(addr, (uint8_t *)(&head), sizeof(USER_DATA_HEAD_T));
    FLASH_TRACE(0, "read_flash_user_data  %x, %d, %d, %d", addr, head.size, head.version, __LINE__);
    if (res != true) {
        return USERFLASH_OPERA_ERR;
    }
    if (head.version >= USER_FALSH_VMAX) {
        return USERFLASH_VERSION_ERR;
    }
    if (head.size > FLASH_SECTOR_SIZE - sizeof(USER_DATA_HEAD_T) || head.size == 0) {
        return USERFLASH_SIZE_ERR;
    }
    FLASH_TRACE(0, "read_flash_user_data  %x, %d, %d", addr, head.size, __LINE__);
    if (len < head.size) {
        return USERFLASH_SIZE_ERR;
    }
    res = flash_read_data(addr + sizeof(USER_DATA_HEAD_T), data, head.size);

    if (res != true) {
        return USERFLASH_OPERA_ERR;
    }
    
    check_sum = get_checksum(data, head.size);
    if (head.check_sum != check_sum) {
        return USERFLASH_CHECKSUM_ERR;
    }
    FLASH_TRACE(0, "read_flash_user_data  %x, %d", addr, __LINE__);
    return USERFLASH_RET_OK;
}

static USER_FALSH_RET_T write_flash_user_data(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint8_t res1 = 0, res2 = 0;
    USER_DATA_HEAD_T head;

    head.check_sum = get_checksum(data, len);
    head.version = USER_FALSH_V0;
    head.size = len;
    FLASH_TRACE(0, "write_flash_user_data  %x, %x, %x, %d, %d", addr, head.check_sum, head.version, head.size, __LINE__);
    if (head.size > FLASH_SECTOR_SIZE - sizeof(USER_DATA_HEAD_T) || head.size == 0) {
        return USERFLASH_SIZE_ERR;
    }
    FLASH_TRACE(0, "write_flash_user_data  %x, %d, %d", addr, head.size, __LINE__);

    res1 = flash_write_data(addr, (uint8_t *)&head, sizeof(USER_DATA_HEAD_T));
    res2 = flash_write_loop_data(addr + sizeof(USER_DATA_HEAD_T), data, head.size);
    if (res1 != true || res2 != true) {
        return USERFLASH_OPERA_ERR;
    }

    return USERFLASH_RET_OK;
}

USER_FALSH_RET_T write_flash_user_data_with_bakup(uint8_t *data, uint16_t len)
{
    USER_FALSH_RET_T res = USERFLASH_RET_OK;
    if (user_fasslh_init_finish == 0) {
        return USERFLASH_INIT_NOT_FINISH;
    }
    res = write_flash_user_data(FALSH_MAIN_USER_DATA_ADDR, data, len);
    if (res != USERFLASH_RET_OK) {
        return USERFLASH_OPERA_ERR;
    }
    res = write_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
    if (res != USERFLASH_RET_OK) {
        return USERFLASH_OPERA_ERR;
    }
    return res;
}


USER_FALSH_RET_T read_flash_user_data_with_bakup(uint8_t *data, uint16_t len)
{
    USER_FALSH_RET_T res_main = USERFLASH_RET_OK;
    USER_FALSH_RET_T res_bakup = USERFLASH_RET_OK;
    uint8_t buf[8];
    if (user_fasslh_init_finish == 0 && 0) {
        return USERFLASH_INIT_NOT_FINISH;
    }
    
    res_main = read_flash_user_data(FALSH_MAIN_USER_DATA_ADDR, data, len);

    if (res_main == USERFLASH_RET_OK) {
        res_bakup = read_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
        if (res_bakup != USERFLASH_RET_OK) {
            read_flash_user_data(FALSH_MAIN_USER_DATA_ADDR, data, len);
            return write_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
        } else {
            return write_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
            for (uint32_t i = 0; i < len + 8; ) {
                res_bakup = flash_read_data(FALSH_BAKUP_USER_DATA_ADDR + i, buf, 8);
                if (memcpy(buf, data + i, 8) != 0) {
                    return write_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
                }
                i += 8;
            }
            return USERFLASH_RET_OK;
        }
    } else {
        res_bakup = read_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
        if (res_bakup == USERFLASH_RET_OK) {
            return write_flash_user_data(FALSH_MAIN_USER_DATA_ADDR, data, len);
        } else {
            memset(data, 0xFF, len);
            write_flash_user_data(FALSH_MAIN_USER_DATA_ADDR, data, len);
            write_flash_user_data(FALSH_BAKUP_USER_DATA_ADDR, data, len);
            return USERFLASH_RET_OK;
        }
    }
    return USERFLASH_RET_OK;
}



#define FALSH_BAT_DATA_ADDR (flash_info_config[USER_BAT_TYPE].start_addr)
#define FALSH_BAT_DATA_LEN FLASH_SECTOR_SIZE
static uint16_t battery_info_offset = 0xFFFF;

USER_FALSH_RET_T read_falsh_battery_data(uint8_t *data)
{
    uint8_t buf = 0xFF;
    uint8_t loop1 = 0;
    uint8_t loop2 = 0;
    uint8_t loop3 = 0;
    uint8_t loop4 = 0;
    uint32_t addr = FALSH_BAT_DATA_ADDR;
    uint8_t i = 0;
    for (i = 0; i < 8; i++) {
        flash_read_data(addr + ((FLASH_SECTOR_SIZE / 8) * i), &buf, 1);
        if (buf == 0xFF) {
            break;
        } else {
            loop1 = i + 1;
        }
    }
    FLASH_TRACE(0, "read_falsh_battery_data %d, %d, %d, %d, %d", loop1, loop2, loop3, loop4, __LINE__);
    if (loop1 == 0) {
        *data = 0xFF;
        battery_info_offset = 0xFFF0;
        return USERFLASH_RET_OK;
    }
    addr = FALSH_BAT_DATA_ADDR + ((FLASH_SECTOR_SIZE / 8) * (loop1 - 1));

    for (i = 0; i < 8; i++) {
        flash_read_data(addr + ((FLASH_SECTOR_SIZE / 64) * i), &buf, 1);
        if (buf == 0xFF) {
            break;
        } else {
            loop2 = i + 1;
        }
    }
    FLASH_TRACE(0, "read_falsh_battery_data %d, %d, %d, %d, %d", loop1, loop2, loop3, loop4, __LINE__);
    if (loop2 == 0) {
        *data = 0xFF;
        battery_info_offset = 0xFFF0;
        return USERFLASH_RET_OK;
    }
    addr = FALSH_BAT_DATA_ADDR + ((FLASH_SECTOR_SIZE / 8) * (loop1 - 1)) + ((FLASH_SECTOR_SIZE / 64) * (loop2 -1));

    for (i = 0; i < 8; i++) {
        flash_read_data(addr + ((FLASH_SECTOR_SIZE / 512) * i), &buf, 1);
        if (buf == 0xFF) {
            break;
        } else {
            loop3 = i + 1;
        }
    }
    FLASH_TRACE(0, "read_falsh_battery_data %d, %d, %d, %d, %d", loop1, loop2, loop3, loop4, __LINE__);
    if (loop3 == 0) {
        *data = 0xFF;
        battery_info_offset = 0xFFF0;
        return USERFLASH_RET_OK;
    }
    addr = FALSH_BAT_DATA_ADDR + ((FLASH_SECTOR_SIZE / 8) * (loop1 - 1)) + \
    ((FLASH_SECTOR_SIZE / 64) * (loop2 -1)) + ((FLASH_SECTOR_SIZE / 512) * (loop3 - 1));

    uint8_t read_buf[8];
    flash_read_data(addr, read_buf, 8);
    for (i = 0; i < 8; i++) {
        if (*(read_buf + i) == 0xFF) {
            break;
        } else {
            loop4 = i + 1;
        }
    }
    FLASH_TRACE(0, "read_falsh_battery_data %d, %d, %d, %d, %d", loop1, loop2, loop3, loop4, __LINE__);
    if (loop4 == 0) {
        *data = 0xFF;
        battery_info_offset = 0xFFF0;
        return USERFLASH_RET_OK;
    }

    *data = *(read_buf + loop4 - 1);
    battery_info_offset = addr + loop4 - 1 - FALSH_BAT_DATA_ADDR;
    return USERFLASH_RET_OK;
    
}

USER_FALSH_RET_T write_falsh_battery_data(uint8_t data)
{
    uint32_t addr = FALSH_BAT_DATA_ADDR;
    FLASH_TRACE(0, "write_falsh_battery_data %x, %x", addr, battery_info_offset);
    if (battery_info_offset == 0xFFFF) {
        return USERFLASH_INIT_NOT_FINISH;
    } else if (battery_info_offset == 0xFFF0) {
        battery_info_offset = 0;
    } else {
        battery_info_offset++;
        addr += battery_info_offset;
    }
    if (battery_info_offset >= FALSH_BAT_DATA_LEN) {
        battery_info_offset = 0;
        addr = FALSH_BAT_DATA_ADDR;
        flash_write_data(addr, &data, 1);
    } else {
        flash_write_loop_data(addr, &data, 1);
    }

    return USERFLASH_RET_OK;
}

USER_FALSH_RET_T user_battery_flash_init(uint8_t *data)
{
    flash_init(USER_BAT_TYPE);
    return read_falsh_battery_data(data);
}

uint8_t factory_flash_write(uint32_t addr, uint8_t *data, uint16_t len)
{
#define READ_DATA_LEN 16
    uint16_t i = 0;
    uint8_t read_data[READ_DATA_LEN];
    USER_FALSH_RET_T res;
    res = flash_write_data(addr, data, len);
    if (res != true) {
        return res;
    }
    
    while (i <= len) {
        res = flash_read_data(addr + i, read_data, READ_DATA_LEN);
        if (res != true) {
            return res;
        }
        if (memcmp(read_data, data + i, READ_DATA_LEN) != 0) {
            return USERFLASH_CHECKSUM_ERR;
        }
        i += READ_DATA_LEN;
    }
    if (i < len) {
        res = flash_read_data(addr + i, read_data, len - i);
        if (res != true) {
            return res;
        }
        if (memcmp(read_data, data + i, len - i) != 0) {
            return USERFLASH_CHECKSUM_ERR;
        }
    }
    return USERFLASH_RET_OK;
}

#define FALSH_ODM_DATA_ADDR (flash_info_config[ODM_FACTORY_TYPE].start_addr)

uint8_t odm_factory_flash_read(uint8_t *data, uint16_t len)
{
    return flash_read_data(FALSH_ODM_DATA_ADDR, data, len);
}

uint8_t odm_factory_flash_write(uint8_t *data, uint16_t len)
{
    return factory_flash_write(FALSH_ODM_DATA_ADDR, data, len);
}


uint8_t odm_factory_flash_init(uint8_t *data, uint16_t len)
{
    flash_init(ODM_FACTORY_TYPE);
    return odm_factory_flash_read(data, len);
}

#define FALSH_PCBA_DATA_ADDR (flash_info_config[PCBA_FACTORY_TYPE].start_addr)

uint8_t pcba_factory_flash_read(uint8_t *data, uint16_t len)
{
    return flash_read_data(FALSH_PCBA_DATA_ADDR, data, len);
}

uint8_t pcba_factory_flash_write(uint8_t *data, uint16_t len)
{
    return factory_flash_write(FALSH_PCBA_DATA_ADDR, data, len);
}

uint8_t pcba_factory_flash_init(uint8_t *data, uint16_t len)
{
    flash_init(PCBA_FACTORY_TYPE);
    return pcba_factory_flash_read(data, len);
}

#ifdef MASS_DATA_DOT_ENABLED
#define FALSH_MASS_DATA_ADDR (flash_info_config[MASS_DATA_TYPE].start_addr)

uint8_t flash_config_mass_data_read(uint8_t *data, uint16_t len)
{
    return flash_read_data(FALSH_MASS_DATA_ADDR, data, len);
}

uint8_t flash_config_mass_data_write(uint8_t *data, uint16_t len)
{
    return flash_write_data(FALSH_MASS_DATA_ADDR, data, len);
}

void flash_config_mass_data_init(void)
{
    flash_init(MASS_DATA_TYPE);
}
#endif
