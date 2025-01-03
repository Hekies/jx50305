#ifndef __FLASH_CONFIG_H__
#define __FLASH_CONFIG_H__


#ifdef __cplusplus
extern "C" {
#endif

typedef enum{
    USERFLASH_RET_OK = 0,
    USERFLASH_INIT_NOT_FINISH,
    USERFLASH_OPERA_ERR,
    USERFLASH_VERSION_ERR,
    USERFLASH_SIZE_ERR,
    USERFLASH_CHECKSUM_ERR,
    USERFLASH_OK,
}USER_FALSH_RET_T;


USER_FALSH_RET_T user_flash_init(uint8_t *data, uint16_t  lenth);

USER_FALSH_RET_T write_flash_user_data_with_bakup(uint8_t *data, uint16_t len);
USER_FALSH_RET_T read_flash_user_data_with_bakup(uint8_t *data, uint16_t len);


USER_FALSH_RET_T user_battery_flash_init(uint8_t *data);
USER_FALSH_RET_T read_falsh_battery_data(uint8_t *data);
USER_FALSH_RET_T write_falsh_battery_data(uint8_t data);

USER_FALSH_RET_T odm_factory_flash_read(uint8_t *data, uint16_t len);
USER_FALSH_RET_T odm_factory_flash_write(uint8_t *data, uint16_t len);
USER_FALSH_RET_T odm_factory_flash_init(uint8_t *data, uint16_t len);

USER_FALSH_RET_T pcba_factory_flash_read(uint8_t *data, uint16_t len);
USER_FALSH_RET_T pcba_factory_flash_write(uint8_t *data, uint16_t len);
USER_FALSH_RET_T pcba_factory_flash_init(uint8_t *data, uint16_t len);

#ifdef MASS_DATA_DOT_ENABLED
uint8_t flash_config_mass_data_read(uint8_t *data, uint16_t len);
uint8_t flash_config_mass_data_write(uint8_t *data, uint16_t len);
void flash_config_mass_data_init(void);
#endif

#ifdef __cplusplus
}
#endif
#endif



