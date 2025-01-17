#include "hal_trace.h"
#include "user_debug.h"
#include "norflash_api.h"

#include "stdarg.h"
#include "stdio.h"
#include "string.h"
#include "hal_location.h"
#include "hal_memsc.h"
#include "hal_sysfreq.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "app_user.h"
#include "ota_control.h"

#define FAC_LOG_ADDR_START  0x28270000
#define FAC_LOG_ADDR_END    0x283E0000

#define MAG_NUM 0xA55A7887

typedef struct {
    uint32_t mag_num;
    uint16_t index;
    uint16_t check_sum;
} log_head_type;

uint32_t addr_offset = 0;
uint8_t factory_log_init = 0;
log_head_type sector_head = {
    .mag_num = MAG_NUM,
    .index = 0,
    .check_sum = 0,
};

#if 0
#define DEBUG_TRACE TRACE
#define DEBUG_DUMP8 DUMP8
#else
#define DEBUG_TRACE(...)
#define DEBUG_DUMP8(...)
#endif
extern int hal_trace_print_time(enum TR_LEVEL_T level, enum TR_MODULE_T module, char *buf, unsigned int size);
static void log_flash_write(uint8_t *buf, uint16_t len);


uint16_t get_checksum_u16(uint8_t *buf, uint8_t len)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < len; i++) {
        sum += *(buf + i);
    }
    return sum;
}

bool check_flash_used(uint8_t *buf, uint8_t len)
{
    for (uint8_t i = 0; i < len; i++) {
        if (*(buf + i) != 0xFF) {
            return true;
        }
    }
    return false;
}

static enum HAL_TRACE_STATE_T crash_notify_flag = HAL_TRACE_STATE_CRASH_UNINITIALIZED;

void user_crash_notify(enum HAL_TRACE_STATE_T state)
{
    crash_notify_flag = state;
}

void user_crash_dump(const unsigned char *buf, unsigned int len)
{
    if (crash_notify_flag == HAL_TRACE_STATE_CRASH_ASSERT_START || crash_notify_flag == HAL_TRACE_STATE_CRASH_FAULT_START) {
        log_flash_write((uint8_t *)buf, (uint16_t)len);
    }
}

void user_log_flash_init(void)
{
    enum NORFLASH_API_RET_T result;
    uint32_t sector = 0;
    uint32_t block = 0;
    uint32_t page = 0;
    hal_norflash_get_size(HAL_FLASH_ID_0,
               NULL,
               &block,
               &sector,
               &page);
    result = norflash_api_register(NORFLASH_API_MODULE_ID_OTA,
                    HAL_FLASH_ID_0,
                    ((uint32_t)FAC_LOG_ADDR_START),
                    (uint32_t)FAC_LOG_ADDR_END - (uint32_t)FAC_LOG_ADDR_START,
                    block,
                    sector,
                    page,
                    (uint32_t)FAC_LOG_ADDR_END - (uint32_t)FAC_LOG_ADDR_START,
                    NULL
                    );
    ASSERT(result == NORFLASH_API_OK,"user_log_init: module register failed! result = %d.",result);
}

void user_log_init(void)
{
    log_head_type log_head;
    uint32_t offset = 0;
    uint32_t sector_size = 0;
    uint16_t index_max = 0, index_min = 0;
    uint16_t index = 0;

    uint8_t buf[32];
    uint16_t sector_offset = 0;

    user_log_flash_init();

    while (FAC_LOG_ADDR_START + offset < FAC_LOG_ADDR_END) {
        norflash_api_read(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + offset, (uint8_t *)&log_head, sizeof(log_head_type));

        if (get_checksum_u16((uint8_t *)&log_head, 6) == log_head.check_sum) {
            DEBUG_TRACE(0, "user_log_init_offset %x, %x, %x", index, log_head.index, offset);
            sector_head.index = log_head.index;
            sector_size++;
            if (log_head.index == 0 || log_head.index == 0xFFFF) {

            }
            if (log_head.index > index_max) {
                index_max = log_head.index;
            }
            if (log_head.index < index_min) {
                index_min = log_head.index;
            }
            if (offset == 0) {
                index = log_head.index;
            } else {
                if (++index != log_head.index) {
                    break;
                }
            }
        } else {
            DEBUG_DUMP8("%x ", (uint8_t *)&log_head, 6);
            break;
        }
        offset += 0x1000;
    }

    if (offset == 0) {
        sector_head.check_sum = get_checksum_u16((uint8_t *)&sector_head, 6);
        norflash_api_erase(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + offset, 0x1000, true);
        norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START, (uint8_t *)&sector_head, sizeof(log_head_type), true);
        addr_offset = 32;
        goto exit;
    }

    while (sector_offset < 0x1000) {
        norflash_api_read(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + offset + sector_offset - 0x1000, buf, 32);
        DEBUG_TRACE(0, "user_log_init_sector_offset %x, %x", sector_offset, addr_offset);
        if (check_flash_used(buf, 32) == false) {
            break;
        }
        sector_offset  += 32;
    }
    addr_offset = offset + sector_offset - 0x1000;
    if (addr_offset % 0x1000 == 0) {
        norflash_api_erase(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + addr_offset, 0x1000, true);
        sector_head.index++;
        sector_head.check_sum = get_checksum_u16((uint8_t *)&sector_head, 6);
        norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + (addr_offset / 0x1000 * 0x1000), (uint8_t *)&sector_head, sizeof(log_head_type), false);
    }
exit:
    DEBUG_TRACE(0, "user_log_init_offset %x, %x, %x", index, sector_head.index, offset);
    DEBUG_TRACE(0, "user_log_init_sector_offset %x, %x", sector_offset, addr_offset);
    DEBUG_TRACE(0, "user_log_init_addr_offset %x", addr_offset);

    factory_log_init = 1;

    hal_trace_app_register(HAL_TRACE_APP_REG_ID_0, user_crash_notify, user_crash_dump);
}

static void log_flash_write(uint8_t *buf, uint16_t len)
{
    uint8_t write_len = 0;
    uint32_t lock;
    lock = int_lock_global();
    if (((addr_offset + len) / 0x1000) > (addr_offset / 0x1000)) {
        write_len = 0x1000 - (addr_offset % 0x1000);
        if (write_len != 0) {
            norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + addr_offset, buf, write_len, false);
            addr_offset += write_len;
        }
        if ((addr_offset / 0x1000 * 0x1000) >= (FAC_LOG_ADDR_END - FAC_LOG_ADDR_START)) {
            sector_head.index++;
            sector_head.check_sum = get_checksum_u16((uint8_t *)&sector_head, 6);
            norflash_api_erase(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START, 0x1000, false);
            norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START, (uint8_t *)&sector_head, sizeof(log_head_type), false);
            addr_offset = 32;
        } else {
            sector_head.index++;
            sector_head.check_sum = get_checksum_u16((uint8_t *)&sector_head, 6);
            norflash_api_erase(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + (addr_offset / 0x1000 * 0x1000), 0x1000, true);
            norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + (addr_offset / 0x1000 * 0x1000), (uint8_t *)&sector_head, sizeof(log_head_type), false);
            DEBUG_TRACE(0, "log_flash_write0 %x, %x, %x", addr_offset, sector_head.index, sector_head.check_sum);
            //DEBUG_TRACE(0, "log_flash_write1 %x, %x", ret0, ret1);
            addr_offset += 32;
        }
    }
    norflash_api_write(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + addr_offset, buf + write_len, len - write_len, false);
    addr_offset += (len - write_len);
    int_unlock_global(lock);
    DEBUG_TRACE(0, "log_flash_write %x, %x", addr_offset, sector_head.index);
}

static int trace_format_va(uint32_t attr, char *buf, unsigned int size, const char *fmt, va_list ap)
{
    int len;

    len = vsnprintf(&buf[0], size, fmt, ap);
    if (len < 0) {
        len = 0;
    } else if (len >= size) {
        len = (size > 1) ? (size - 1) : 0;
    }
    if ((attr & TR_ATTR_NO_LF) == 0) {
#ifdef TRACE_CRLF
        if (size < 2) {
            len = 0;
        } else if (len + 2 > size && size >= 2) {
            len = size - 2;
        }
        if (len + 2 <= size) {
            buf[len++] = '\r';
            buf[len++] = '\n';
        }
#else
        if (len + 1 > size && size >= 1) {
            len = size - 1;
        }
        if (len + 1 <= size) {
            buf[len++] = '\n';
        }
#endif
    }
    return len;
}

static int trace_printf_internal(uint32_t attr, const char *fmt, va_list ap)
{
#ifdef USE_TRACE_ID
    struct PACKED LOG_CONTAINER_T {
        char prefix[4];
        struct LOG_BODY_T body;
    };
    union LOG_BUF_T {
        char buf[60];
        struct LOG_CONTAINER_T container;
        uint32_t align;
    };

    union LOG_BUF_T log_buf;
    char *buf = (char *)&log_buf;
#else
#ifndef TRACE_PRINTF_LEN
    #define TRACE_PRINTF_LEN                (120)
#endif
    char buf[TRACE_PRINTF_LEN];
#endif
    int len = 0;
    enum TR_LEVEL_T level;
    enum TR_MODULE_T module;

    level = GET_BITFIELD(attr, TR_ATTR_LEVEL);
    module = GET_BITFIELD(attr, TR_ATTR_MOD);


#ifdef USE_TRACE_ID
    if ((attr & TR_ATTR_NO_ID) == 0 && (len = hal_trace_format_id(attr, &log_buf.container.body, fmt, ap)) > 0) {
        buf = &log_buf.container.prefix[3];
        buf[0] = '\0';
        len += 1;
    }
    else
#endif
    {
        len = 0;
        if ((attr & TR_ATTR_NO_TS) == 0) {
            len += hal_trace_print_time(level, module, &buf[len], sizeof(buf) - len);
        }
        len += trace_format_va(attr, &buf[len], sizeof(buf) - len, fmt, ap);
    }
    log_flash_write((uint8_t *)buf, len);
    return 0;
}


void user_log_save(uint32_t attr, const char *fmt, ...)
{
    if (attr == 0 && factory_log_init == 1 && app_user_flash_faclog_get() && !app_get_bes_ota_state()) {
        va_list ap;
        va_start(ap, fmt);
        trace_printf_internal(attr, fmt, ap);
    }
}

int user_dump8(const char *fmt, const void *buffer, unsigned int count)
{
    if (!factory_log_init || !app_user_flash_faclog_get() || app_get_bes_ota_state()) {
        return 0;
    }
    char buf[250];
    int len=0, n=0, i=0;
    unsigned int size = 1;
    switch( size )
    {
        case sizeof(uint32_t):
            while(i<count && len<sizeof(buf))
            {
                len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint32_t *)((uint32_t *)buffer+i));
                i++;
            }
            break;
        case sizeof(uint16_t):
                while(i<count && len<sizeof(buf))
                {
                    len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint16_t *)((uint16_t *)buffer+i));
                    i++;
                }
                break;
        case sizeof(uint8_t):
        default:
            while(i<count && len<sizeof(buf))
            {
                len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint8_t *)((uint8_t *)buffer+i));
                i++;
            }
            break;
    }

#ifdef TRACE_CRLF
    if (sizeof(buf) < 2) {
        len = 0;
    } else if (len + 2 > sizeof(buf) && sizeof(buf) >= 2) {
        len = sizeof(buf) - 2;
    }
    if (len + 2 <= sizeof(buf)) {
        buf[len++] = '\r';
        buf[len++] = '\n';
    }
#else
    if (len + 1 > sizeof(buf) && sizeof(buf) >= 1) {
        len = sizeof(buf) - 1;
    }
    if (len + 1 <= sizeof(buf)) {
        buf[len++] = '\n';
    }
#endif

    log_flash_write((unsigned char *)buf, len);

    return n;
}

uint32_t begin_tran_addr = 0;
uint32_t start_tran_addr = 0;
uint32_t end_tran_addr = 0;
uint32_t log_size = 0;
uint32_t tran_log_size = 0;

uint32_t user_get_log_size(void)
{
    log_head_type log_head;
    if (!app_user_flash_faclog_get()) {
        user_log_flash_init();
    }

    start_tran_addr = addr_offset / 0x1000 * 0x1000 + 0x1000;
    while(FAC_LOG_ADDR_START + start_tran_addr < FAC_LOG_ADDR_END) {
        norflash_api_read(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + start_tran_addr, (uint8_t *)&log_head, sizeof(log_head_type));
        if (get_checksum_u16((uint8_t *)&log_head, 6) == log_head.check_sum) {
            break;
        } else {

        }
        start_tran_addr += 0x1000;
    }
    if (FAC_LOG_ADDR_START + start_tran_addr >= FAC_LOG_ADDR_END) {
        start_tran_addr = 0;
    }
    end_tran_addr = addr_offset;
    begin_tran_addr = start_tran_addr;
    if (begin_tran_addr < end_tran_addr) {
        log_size = end_tran_addr - begin_tran_addr;
    } else {
        log_size = end_tran_addr + FAC_LOG_ADDR_END - FAC_LOG_ADDR_START  - begin_tran_addr;
    }
    tran_log_size = 0;
    return log_size;
}

uint32_t user_get_log_data(uint8_t *data, uint8_t size)
{
    uint8_t size_part1 = 0;
    if (start_tran_addr % 0x1000 < 32) {
        start_tran_addr += 32;
        tran_log_size += 32;
    }

    if (tran_log_size > log_size) {
        if (start_tran_addr > addr_offset) {
            return 0;
        }
    }
    if ((start_tran_addr + size) / 0x1000 > start_tran_addr / 0x1000) {
        size_part1 = (start_tran_addr + 0x1000) / 0x1000 * 0x1000 - start_tran_addr;
        norflash_api_read(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + start_tran_addr, data, size_part1);
        start_tran_addr = start_tran_addr / 0x1000 * 0x1000 + 0x1000;
        start_tran_addr += 32;
        if (FAC_LOG_ADDR_START + start_tran_addr > FAC_LOG_ADDR_END) {
            start_tran_addr = 32;
            tran_log_size += 32;
        }
    }
    if (size > size_part1) {
        norflash_api_read(NORFLASH_API_MODULE_ID_OTA, FAC_LOG_ADDR_START + start_tran_addr, data + size_part1, size - size_part1);
        start_tran_addr += size - size_part1;
        if (FAC_LOG_ADDR_START + start_tran_addr > FAC_LOG_ADDR_END) {
            start_tran_addr = 32;
            tran_log_size += 32;
        }
    }
    tran_log_size += size;
    return 1;
}


