#include "hal_trace.h"
#include "app_thread.h"
#include "system.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "hal_timer.h"
#include "sys_api_programmer.h"
#include "apps.h"
#include "hal_bootmode.h"
#include "pmu.h"
#include "app_factory.h"
#include "system_chip.h"
#include "bt.h"
#include "ux_tone.h"

bool at_ctrl_power = false;
static void set_at_ctrl_power_status(bool enable);
static bool get_at_ctrl_power_status(void);

static void set_at_ctrl_power_status(bool enable)
{
    at_ctrl_power = enable;
}

static bool get_at_ctrl_power_status(void)
{
    return at_ctrl_power;
}

void at_power_status_ctrl(bool enable)
{
    set_at_ctrl_power_status(enable);
}

void chip_power_off(void)
{
#ifdef PRODUCT_PM136
    ux_tone_power_off_process();
#endif
    if(!get_at_ctrl_power_status())
    {
        system_shutdown();
    }
}

void chip_reset(uint8_t type)
{
    if (type == 1) {
#ifndef USER_STEREO_CFG
        hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_TWS_ON);
#endif
    } else {

    }
    app_reset();
}

void app_single_dld_mode_enter(void)
{
    TRACE(0,"%s",__func__);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_SINGLE_LINE_DOWNLOAD);

	pmu_reboot();
}

void app_dut_mode_enter(void)
{
    TRACE(0,"%s",__func__);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE|HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    pmu_reboot();
}

#ifndef USER_STEREO_CFG
void app_freeman_mode_enter(void)
{
    //app_freeman_pairing();
    bt_clear_all_device_record(FREE_MAN_MODE_CLEAR_RECORD);
    TRACE(0,"%s",__func__);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_RESET_FREE_MAN);
    pmu_reboot();
}
#endif

#ifdef FIRMWARE_REV
extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3);
#endif

#ifdef BOX_V3_BASEUS
void factory_system_sw_version_get(uint8_t *data)
{
    uint8_t version[4]={0};
    system_sw_version_get(version);
    sprintf((char*)data, "%d.%d.%d%d", 
             version[0],version[1], version[2], version[3]);

}
#endif

void system_sw_version_get(uint8_t *sw_version)
{
    system_get_info(&sw_version[0], &sw_version[1], &sw_version[2], &sw_version[3]);
}

#define HW_VERSION "01"
void system_hw_version_get(char *buff)
{
    memcpy((void *)buff, HW_VERSION, sizeof(HW_VERSION));
}

void app_user_delay(uint32_t ms)
{
    osDelay(ms);
}


