#ifndef __FLASH_H__
#define __FLASH_H__


#ifdef __cplusplus
extern "C" {
#endif

enum USER_FLASH_ID_ENUM {
    USER_DATA_TYPE,
    USER_BAT_TYPE,
    MASS_DATA_TYPE,
    PCBA_FACTORY_TYPE,
    ODM_FACTORY_TYPE,
    USER_FLASH_ID_MAX,
};

typedef struct {
    uint8_t flash_id;
    uint8_t api_id;
    uint32_t start_addr;
    uint32_t end_addr;
} user_flash_cfg_t;

extern const user_flash_cfg_t flash_info_config[USER_FLASH_ID_MAX];


void flash_init(uint8_t id);
uint8_t flash_write_data(uint32_t addr, uint8_t *data, uint32_t len);
uint8_t flash_read_data(uint32_t addr, uint8_t *data, uint32_t len);
uint8_t flash_write_loop_data(uint32_t addr, uint8_t *data, uint32_t len);

#if defined(NEED_EVENT_TRACKING)
#define TRACKING_DATA_SECTION_SIZE      (4096)

void tracking_data_flash_init(void);
uint8_t tracking_data_flash_read_data(uint8_t *data, uint32_t len);
uint8_t tracking_data_flash_write_data(uint8_t *data, uint32_t len);
#endif
#ifdef __cplusplus
}
#endif
#endif



