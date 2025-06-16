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
#include <stdint.h>
#include "string.h"
#include "app_at.h"
#include "app_at_flash.h"
#include "at_bt_cmd.h"
#include "system_chip.h"
#include "ux_bt.h"
#include "ux_main.h"
#include "ux_key.h"
#include "system.h"
#include "hal_trace.h"
#include "me_common_define.h"
#include "app_ble.h"
#include "app_user.h"
#include "apps.h"
#include "nvrecord_dev.h"
#include "bt_drv_interface.h"

extern userdata_record_type_t user_data;
extern bool trace_output;

static void app_at_cmd_atetestmode(uint8_t *buf, uint8_t len);
static void app_at_cmd_advswitch(uint8_t *buf, uint8_t len);
static void app_at_cmd_tbtenable(uint8_t *buf, uint8_t len);
static void app_at_cmd_freoffsetcalib(uint8_t *buf, uint8_t len);
static void app_at_cmd_phynum(uint8_t *buf, uint8_t len);
static void app_at_cmd_btaddr(uint8_t *buf, uint8_t len);
static void app_at_cmd_bleaddr(uint8_t *buf, uint8_t len);
static void app_at_cmd_btblename(uint8_t *buf, uint8_t len);
static void app_at_cmd_btname(uint8_t *buf, uint8_t len);
static void app_at_cmd_btconnectactive(uint8_t *buf, uint8_t len);
static void app_at_cmd_rfpower(uint8_t *buf, uint8_t len);
static void app_at_cmd_pairaddr(uint8_t *buf, uint8_t len);
static void app_at_cmd_btrole(uint8_t *buf, uint8_t len);
static void app_at_cmd_bta2dp(uint8_t *buf, uint8_t len);
static void app_at_cmd_bthfp(uint8_t *buf, uint8_t len);
static void app_at_cmd_bthstatus(uint8_t *buf, uint8_t len);
static void app_at_cmd_btconnecttwsstate(uint8_t *buf, uint8_t len);
static void app_at_cmd_volume_up(uint8_t *buf, uint8_t len);
static void app_at_cmd_volume_down(uint8_t *buf, uint8_t len);
static void app_at_cmd_btaudio(uint8_t *buf, uint8_t len);
static void app_at_cmd_btstatus(uint8_t *buf, uint8_t len);
static void app_at_cmd_pair(uint8_t *buf, uint8_t len);
static void app_at_cmd_twsinfo(uint8_t *buf, uint8_t len);
static void app_at_cmd_mobileinfo(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_BO1165
static void app_at_cmd_single(uint8_t *buf, uint8_t len);
static void app_at_cmd_wlbtaddr(uint8_t *buf, uint8_t len);
static void app_at_cmd_wrbtaddr(uint8_t *buf, uint8_t len);
static void app_at_cmd_rbtaddr(uint8_t *buf, uint8_t len);
//static void app_at_cmd_wlbtname(uint8_t *buf, uint8_t len);
//static void app_at_cmd_wrbtname(uint8_t *buf, uint8_t len);
static void app_at_cmd_rbtname(uint8_t *buf, uint8_t len);
//static void app_at_cmd_wlblename(uint8_t *buf, uint8_t len);
//static void app_at_cmd_wrblename(uint8_t *buf, uint8_t len);
static void app_at_cmd_rblename(uint8_t *buf, uint8_t len);
static void app_at_cmd_pairing(uint8_t *buf, uint8_t len);
static void app_at_cmd_dut(uint8_t *buf, uint8_t len);
static void app_at_cmd_freoff(uint8_t *buf, uint8_t len);
#endif

const factory_at_handle_t_p factory_at_bt_cmd_handle_p[]=
{
#ifdef PRODUCT_PM136
    {"ATETESTMODE",                 app_at_cmd_atetestmode},
    {"ADVSWITCH",                   app_at_cmd_advswitch},
    {"TBTENABLE",                   app_at_cmd_tbtenable},
    {"FREOFFSETCALIB",              app_at_cmd_freoffsetcalib},
    {"PHYNUM",                      app_at_cmd_phynum},
    {"BTADDR",                      app_at_cmd_btaddr},
    {"BLEADDR",                     app_at_cmd_bleaddr},
    {"BTBLENAME",                   app_at_cmd_btblename},
    {"BTNAME",                      app_at_cmd_btname},
    {"BTCONNECTACTIVE",             app_at_cmd_btconnectactive},    
    {"RFPOWER",                     app_at_cmd_rfpower},  
    {"PAIRADDR",                    app_at_cmd_pairaddr},  
    {"BTROLE",                      app_at_cmd_btrole},  
    {"BTA2DP",                      app_at_cmd_bta2dp},  
    {"BTHFP",                       app_at_cmd_bthfp},  
    {"BTHSTATUS",                   app_at_cmd_bthstatus},  
    {"BTCONNECTTWSSTATE",           app_at_cmd_btconnecttwsstate},
    {"VOLUMEUP",                    app_at_cmd_volume_up},
    {"VOLUMEDOWN",                  app_at_cmd_volume_down},  
    {"BTAUDIO",                     app_at_cmd_btaudio}, 
    {"BTSTATUS",                    app_at_cmd_btstatus}, 
    {"PAIR",                        app_at_cmd_pair}, 
    {"TWSINFO",                     app_at_cmd_twsinfo}, 
    {"MOBILEINFO",                  app_at_cmd_mobileinfo}, 
#else /*SANUO*/
    {"^ATETESTMODE",                 app_at_cmd_atetestmode},
    {"^ADVSWITCH",                   app_at_cmd_advswitch},
    {"^TBTENABLE",                   app_at_cmd_tbtenable},
    {"^FREOFFSETCALIB",              app_at_cmd_freoffsetcalib},
    {"^PHYNUM",                      app_at_cmd_phynum},
    {"^BTADDR",                      app_at_cmd_btaddr},
    {"^BLEADDR",                     app_at_cmd_bleaddr},
    {"^BTBLENAME",                   app_at_cmd_btblename},
    {"^BTNAME",                      app_at_cmd_btname},
    {"^BTCONNECTACTIVE",             app_at_cmd_btconnectactive},    
    {"^RFPOWER",                     app_at_cmd_rfpower},  
    {"^PAIRADDR",                    app_at_cmd_pairaddr},  
    {"^BTROLE",                      app_at_cmd_btrole},  
    {"^BTA2DP",                      app_at_cmd_bta2dp},  
    {"^BTHFP",                       app_at_cmd_bthfp},  
    {"^BTHSTATUS",                   app_at_cmd_bthstatus},  
    {"^BTCONNECTTWSSTATE",           app_at_cmd_btconnecttwsstate},
    {"^VOLUMEUP",                    app_at_cmd_volume_up},
    {"^VOLUMEDOWN",                  app_at_cmd_volume_down},  
    {"^BTAUDIO",                     app_at_cmd_btaudio}, 
    {"^BTSTATUS",                    app_at_cmd_btstatus}, 
    {"^PAIR",                        app_at_cmd_pair}, 
    {"^TWSINFO",                     app_at_cmd_twsinfo}, 
    {"^MOBILEINFO",                  app_at_cmd_mobileinfo}, 
    {"+B_SINGLE",                    app_at_cmd_single},
    {"+BL_MAC",                      app_at_cmd_wlbtaddr},
    {"+BR_MAC",                      app_at_cmd_wrbtaddr},
    {"+B_MAC",                       app_at_cmd_rbtaddr},
//    {"+BL_NAME",                      app_at_cmd_wlbtname},
//    {"+BR_NAME",                      app_at_cmd_wrbtname},
    {"+BTNAME",                       app_at_cmd_rbtname},
//    {"+BL_BLENAME",                      app_at_cmd_wlblename},
//    {"+BR_BLENAME",                      app_at_cmd_wrblename},
    {"+BLENAME",                       app_at_cmd_rblename},
    {"+B_PAIR",                       app_at_cmd_pairing},
    {"+B_DUT",                       app_at_cmd_dut},
    {"+B_FREOFF",                       app_at_cmd_freoff},
    {"+B_STATUS",                       app_at_cmd_twsinfo},
#endif
};

factory_at_function_handle_with_param at_bt_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_bt_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_at_bt_cmd_handle_p[i].string, strlen(factory_at_bt_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_bt_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_at_bt_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

/*
AT指令：NT^ATETESTMODE
*/
static void app_at_cmd_atetestmode(uint8_t *buf, uint8_t len)
{
    int atetestmode = AT_ATETESTMODE_NULL;
    
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        atetestmode = app_at_atoi((char *)buf);
        switch(atetestmode) {
            case AT_ATETESTMODE_OFF:
                trace_output = false;
                factory_app_bt_set_access_mode(BTIF_BAM_GENERAL_ACCESSIBLE);
                system_event_send(UX_BT_PAIRING_EVENT);
                app_ble_start_adv_generic();
                break;
            case AT_ATETESTMODE_ON:
                trace_output = true;
                ux_bt_disconnect_device();
                factory_app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
                ux_update_enter_pairing_on_reconnect_mobile_failed_config(false);
#endif
                app_ble_stop_adv_generic();
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^TBTENABLE
*/
static void app_at_cmd_tbtenable(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_TBTENABLE_DUT:
                app_at_write_cmd_reply(AT_CMD_REPLY_OK);
                app_at_cmd_set_reply_status(true);
                app_at_answer_cmd();
                ux_power_dut();
                break;
            case AT_TBTENABLE_NO_DUT_TX:
                app_at_write_cmd_reply(AT_CMD_REPLY_OK);
                app_at_cmd_set_reply_status(true);
                app_at_answer_cmd();
                user_data.factory_xtal_fcap_flag =true;
                app_user_flash_refresh();
                app_enter_non_signalingtest_mode();
                break;
            case AT_TBTENABLE_FREEMAN:
                app_at_write_cmd_reply(AT_CMD_REPLY_OK);
                app_at_cmd_set_reply_status(true);
                app_at_answer_cmd();
#ifndef USER_STEREO_CFG
                user_timer_ctrl_stop((uint32_t)app_freeman_mode_enter); 
                user_timer_ctrl_start(1000, (uint32_t)app_freeman_mode_enter, 0, 0, 0); 
#endif
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^ADVSWITCH
*/
static void app_at_cmd_advswitch(uint8_t *buf, uint8_t len)
{
    int advswitch = AT_ADVSWITCH_NULL;
    
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        advswitch = app_at_atoi((char *)buf);
        switch(advswitch) {
            case AT_ADVSWITCH_OFF:
                ux_bt_disconnect_device();
                factory_app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
                app_ble_stop_adv_generic();
                break;
            case AT_ADVSWITCH_ON:
                factory_app_bt_set_access_mode(BTIF_BAM_GENERAL_ACCESSIBLE);
                system_event_send(UX_BT_PAIRING_EVENT);
                app_ble_start_adv_generic();
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^FREOFFSETCALIB
*/
static void app_at_cmd_freoffsetcalib(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    unsigned int calib_value = 0;
    uint32_t index = 0;

    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        nvrec_dev_get_xtal_fcap(&calib_value);
        sprintf(app_at_get_tx_reply_data(), "^CALIB_VALUE:%u\r\n%s",calib_value,AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        mode=app_at_atoi(app_at_atoi_special_char((char *)buf, ',', &index));
        calib_value = app_at_atoi((char *)buf + index);
        AT_TRACE(1, "rx mode:%d", mode);
        AT_TRACE(1, "calib_value:%d", calib_value);
    
        switch(mode) {
            case AT_SET_CALIB:
                btdrv_rf_init_xtal_fcap(calib_value);
                break;
            case AT_SAVE_CALIB:
                nvrec_dev_set_xtal_fcap(calib_value);
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^PHYNUM
*/
static void app_at_cmd_phynum(uint8_t *buf, uint8_t len)
{
    uint8_t phynum_buff_bt[6] = {0x00};
    uint8_t phynum_buff_ble[6] = {0x00};
    uint8_t rev_phynum_buff_bt[6] = {0x00};
    uint32_t index = 0;
    char *temp_buf;

    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        ux_bt_get_bt_mac_addr(phynum_buff_bt);
        ux_bt_get_ble_mac_addr(phynum_buff_ble);
        sprintf(app_at_get_tx_reply_data(), "^PHYNUM:MACBT, %02X%02X%02X%02X%02X%02X\r\n^PHYNUM:MACBLE, %02X%02X%02X%02X%02X%02X\r\n%s",
        phynum_buff_bt[0], phynum_buff_bt[1], phynum_buff_bt[2], phynum_buff_bt[3], phynum_buff_bt[4], phynum_buff_bt[5],
        phynum_buff_ble[0], phynum_buff_ble[1], phynum_buff_ble[2], phynum_buff_ble[3], phynum_buff_ble[4], phynum_buff_ble[5],
        AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_atoi_special_char((char *)buf, ',', &index);
        AT_TRACE(1, "rx buff:%s", buf);
        temp_buf = (char *)(buf + index);    
        ux_bt_get_bt_mac_addr(phynum_buff_bt);

		at_string_to_number(temp_buf, rev_phynum_buff_bt);         
        AT_TRACE(1, "rx buff:%s", temp_buf);
        DUMP8("%02x ",rev_phynum_buff_bt, 6);
        DUMP8("%02x ",phynum_buff_bt, 6);
        if(ux_bt_get_ibrt_tws_link_connected())
        {
			if(!(memcmp(rev_phynum_buff_bt, phynum_buff_bt, 6)))                    
			{                                                                                                      
				app_at_write_cmd_reply(AT_CMD_REPLY_OK);                                                  
			}                                                                                                      
			else                                                                                                   
			{                                                                                                      
				app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);                                                
			}    
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTADDR
*/
static void app_at_cmd_btaddr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    uint8_t phynum_buff_bt[6] = {0x00};
    uint8_t rev_phynum_buff_bt[6] = {0x00};

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        if(12!=len)
        {
            sprintf(app_at_get_tx_reply_data(), "Incorrect length of the address\r\n");
            return;
        }
        at_string_to_number((const char *)buf, phynum_buff_bt);
        ux_bt_set_bt_mac_addr(phynum_buff_bt);
        ux_bt_get_bt_mac_addr(rev_phynum_buff_bt); 
        
        if(!(memcmp(phynum_buff_bt, rev_phynum_buff_bt, 6)))                    
		{                                                                                                
			app_at_write_cmd_reply(AT_CMD_REPLY_OK);                                                  
		}                                                                                                      
		else                                                                                                   
		{                                                                                                      
			app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);                                                
		}   
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BLEADDR
*/
static void app_at_cmd_bleaddr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    uint8_t phynum_buff_ble[6] = {0x00};
    uint8_t rev_phynum_buff_ble[6] = {0x00};

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        if(12!=len)
        {
            sprintf(app_at_get_tx_reply_data(), "Incorrect length of the address\r\n");
            return;
        }
        at_string_to_number((const char *)buf, phynum_buff_ble);
        ux_bt_set_ble_mac_addr(phynum_buff_ble);
        ux_bt_get_ble_mac_addr(rev_phynum_buff_ble); 
        
        if(!(memcmp(phynum_buff_ble, rev_phynum_buff_ble, 6)))                    
		{                                                                                                
			app_at_write_cmd_reply(AT_CMD_REPLY_OK);                                                  
		}                                                                                                      
		else                                                                                                   
		{                                                                                                      
			app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);                                                
		}   
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTBLENAME
*/
static void app_at_cmd_btblename(uint8_t *buf, uint8_t len)
{
    uint8_t name_buff_bt[100] = {0x00};
    uint8_t name_buff_ble[100] = {0x00};
    uint8_t *bt_name = ux_bt_get_bt_name();
    uint8_t *ble_name = ux_bt_get_ble_name();
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        memcpy(name_buff_bt, bt_name, strlen((char const*)bt_name)); //9+\0
        memcpy(name_buff_ble, ble_name, strlen((char const*)ble_name));
        sprintf(app_at_get_tx_reply_data(), "^BTNAME:%s\r\n\r\n^BLENAME:%s\r\n%s",name_buff_bt,name_buff_ble,AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTNAME
*/
static void app_at_cmd_btname(uint8_t *buf, uint8_t len)
{
    uint8_t name_buff[100] = {0x00};
    uint8_t *bt_name = ux_bt_get_bt_name();
    char *at_bt_name;
    
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        memcpy(name_buff, bt_name, strlen((char const*)bt_name)); //9+\0
        app_at_read_cmd_str_reply("^BTNAME", (const char*)name_buff, AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        at_bt_name = (char *)buf;
        if(app_at_cmp(at_bt_name, "null", strlen(at_bt_name)) || app_at_cmp(at_bt_name, "NULL", strlen(at_bt_name)))
        {
            at_bt_name_write_to_flash(0);
        }
        else
        {
            ux_bt_set_bt_name(at_bt_name, strlen(at_bt_name));
            at_bt_name_write_to_flash(0x5A);
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTCONNECTACTIVE
*/
static void app_at_cmd_btconnectactive(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_get_bt_connect_status())
        {
            app_at_read_cmd_int_reply("^BTCONNECTACTIVE", 1, AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_read_cmd_int_reply("^BTCONNECTACTIVE", 0, AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_BTCONNECT_RECONNECT:
                ux_bt_reconnect_device_handle();
                break;
            case AT_BTCONNECT_DISCONNECT:
                ux_bt_disconnect_device();
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^RFPOWER
*/
static void app_at_cmd_rfpower(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^RFPOWER", at_tx_power_read_to_flash(), AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        at_tx_power_write_to_flash(mode);
        ux_bt_set_tx_power_handle(mode);

        if(mode == at_tx_power_read_to_flash())
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^PAIRADDR
*/
static void app_at_cmd_pairaddr(uint8_t *buf, uint8_t len)
{
    uint8_t pairaddr_buff[6] = {0x00};
    uint8_t rev_pairaddr_buff[6] = {0x00};
    char *temp_buf;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        ux_bt_get_peer_mac_address(pairaddr_buff);
        DUMP8("%02x ",pairaddr_buff, 6);
        if(ux_bt_get_ibrt_tws_link_connected())
        {
            sprintf(app_at_get_tx_reply_data(), "^PAIRADDR:%02X%02X%02X%02X%02X%02X\r\n%s", pairaddr_buff[0], pairaddr_buff[1], 
            pairaddr_buff[2], pairaddr_buff[3], pairaddr_buff[4], pairaddr_buff[5], AT_REPLY_OK); 
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        temp_buf = (char *)buf;    
        ux_bt_get_peer_mac_address(pairaddr_buff);

		at_string_to_number(temp_buf, rev_pairaddr_buff);         
        AT_TRACE(1, "rx buff:%s", temp_buf);
        DUMP8("%02x ",rev_pairaddr_buff, 6);
        DUMP8("%02x ",pairaddr_buff, 6);
        if(ux_bt_get_ibrt_tws_link_connected())
        {
			if(!(memcmp(rev_pairaddr_buff, pairaddr_buff, 6)))                      
			{                                                                                                      
				app_at_write_cmd_reply(AT_CMD_REPLY_OK);                                                  
			}                                                                                                      
			else                                                                                                   
			{                                                                                                      
				app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);                                                
			}    
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTROLE
*/
static void app_at_cmd_btrole(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_get_tws_role() == 2)
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
        else
        {
            app_at_read_cmd_int_reply("^BTROLE", ux_bt_get_tws_role(), AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTA2DP
*/
static void app_at_cmd_bta2dp(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_is_a2dp_connected_already())
        {
            app_at_read_cmd_int_reply("^BTA2DP", 1, AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_read_cmd_int_reply("^BTA2DP", 0, AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTHFP
*/
static void app_at_cmd_bthfp(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_is_hfp_connected_already())
        {
            sprintf(app_at_get_tx_reply_data(), "\r\n^PROFILELINK:%d\r\n^VOLUME:%d\r\n%s", 1, ux_bt_hfp_volume_get(), AT_REPLY_OK);

        }
        else
        {
            sprintf(app_at_get_tx_reply_data(), "\r\n^PROFILELINK:%d\r\n^VOLUME:%d\r\n%s", 0, ux_bt_hfp_volume_get(), AT_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTHSTATUS
*/
static void app_at_cmd_bthstatus(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_get_bt_status() == -1)
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
        else
        {
            app_at_read_cmd_int_reply("^BTHSTATUS", ux_bt_get_bt_status(), AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTCONNECTTWSSTATE
*/
static void app_at_cmd_btconnecttwsstate(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_get_ibrt_tws_link_connected())
        {
            app_at_read_cmd_int_reply("^BTCONNECTTWSSTATE", 1, AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_read_cmd_int_reply("^BTCONNECTTWSSTATE", 0, AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^VOLUMEUP
*/
static void app_at_cmd_volume_up(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        user_key_at_volume_up();
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^VOLUMEDOWN
*/
static void app_at_cmd_volume_down(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        user_key_at_volume_down();
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTAUDIO
*/
static void app_at_cmd_btaudio(uint8_t *buf, uint8_t len)
{
    uint32_t index = 0;
    uint8_t value1[20] = {0};
    uint8_t value2[20] = {0};
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        memset(&value1, 0x00, sizeof(value1));
        memset(&value2, 0x00, sizeof(value2));
        strcpy((char *)value1,app_at_atoi_special_char((char *)buf, ',', &index));
        strcpy((char *)value2,app_at_atoi_special_char((char *)buf, ',', &index));
        AT_TRACE(1, "value1 buff:%s", value1);
        AT_TRACE(1, "value2 buff:%s", value2);

        if(app_at_cmp((char *)value1, "audio_manager", strlen((char *)value1)))
        {
            if(app_at_cmp((char *)value2, "get_hfp_volume", strlen((char *)value2)))
            {
                app_at_read_cmd_int_reply("^get_hfp_volume", ux_bt_hfp_volume_get(), AT_CMD_REPLY_OK);
            }
            else if(app_at_cmp((char *)value2, "get_a2dp_volume", strlen((char *)value2)))
            {
                app_at_read_cmd_int_reply("^get_a2dp_volume", ux_bt_a2dp_volume_get(), AT_CMD_REPLY_OK);
            }
            else
            {
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
            }
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }        
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTSTATUS
*/
static void app_at_cmd_btstatus(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^BTSTATUS", (uint8_t)bt_work_status(), AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^PAIR
*/
static void app_at_cmd_pair(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(ux_bt_get_ibrt_tws_link_connected())
        {
            app_at_read_cmd_int_reply("^PAIR", 1, AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_read_cmd_int_reply("^PAIR", 0, AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^TWSINFO
*/
static void app_at_cmd_twsinfo(uint8_t *buf, uint8_t len)
{
    int connect_status = -1;;
    uint8_t phynum_buff[6] = {0x00};
    uint8_t pairaddr_buff[6] = {0x00};
    char side[2] = {'\0', '\0'};
    char role[2] = {'\0', '\0'};

    if(ux_bt_get_ibrt_tws_link_connected())
    {
        connect_status = 1;
    }
    else
    {
        connect_status = 0;
    }
    if(ux_get_ear_side() == UX_EAR_SIDE_LEFT)
    {
        side[0] = 'L';
    }
    else
    {
        side[0] = 'R';
    }
    if(ux_bt_get_tws_role() == 0)
    {
        role[0] = 'M';
    }
    else if(ux_bt_get_tws_role() == 1)
    {
        role[0] = 'S';
    }
    else
    {
        role[0] = 'U';
    }
    AT_TRACE(1, "%s enter", __func__);

    ux_bt_get_peer_mac_address(pairaddr_buff);
    ux_bt_get_bt_mac_addr(phynum_buff);
#ifdef PRODUCT_BO1165
    u8 user = app_at_cmd_get_user();
#endif
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
#ifdef PRODUCT_BO1165
        if(user)
            APP_AT_CMD_RSP("\r\n%cbud:\r\nrole:%d\r\ntws:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                ux_bt_get_tws_role(),connect_status);
        else
#endif
        sprintf(app_at_get_tx_reply_data(), "^TWSINFO:MACBT, %02X%02X%02X%02X%02X%02X\r\n \
        ^TWSINFO:MACTWS, %02X%02X%02X%02X%02X%02X\r\n \
        ^TWSINFO:ROLE, %s\r\n \
        ^TWSINFO:EARSIDE, %s\r\n \
        ^TWSINFO:TWSCONNECTACTIVE, %d\r\n%s", phynum_buff[0], phynum_buff[1], 
        phynum_buff[2], phynum_buff[3], phynum_buff[4], phynum_buff[5], pairaddr_buff[0], pairaddr_buff[1], 
        pairaddr_buff[2], pairaddr_buff[3], pairaddr_buff[4], pairaddr_buff[5], role, side, connect_status, AT_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^MOBILEINFO
*/
static void app_at_cmd_mobileinfo(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    at_mobile_info_t mob_info;
    uint8_t device_record_num = 0;
    device_record_num = ux_bt_get_mobile_record();
    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        switch (device_record_num) {
            case 1:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
                AT_REPLY_OK); 
                break;
            case 2:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
                AT_REPLY_OK);
                break;        
            case 3:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
                AT_REPLY_OK);
                break;
            case 4:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile4_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
mob_info.mobbuff[3].btaddr.address[5], mob_info.mobbuff[3].btaddr.address[4], mob_info.mobbuff[3].btaddr.address[3], 
mob_info.mobbuff[3].btaddr.address[2], mob_info.mobbuff[3].btaddr.address[1], mob_info.mobbuff[3].btaddr.address[0], 
                AT_REPLY_OK);
                break;
            case 5:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile4_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile5_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
mob_info.mobbuff[3].btaddr.address[5], mob_info.mobbuff[3].btaddr.address[4], mob_info.mobbuff[3].btaddr.address[3], 
mob_info.mobbuff[3].btaddr.address[2], mob_info.mobbuff[3].btaddr.address[1], mob_info.mobbuff[3].btaddr.address[0], 
mob_info.mobbuff[4].btaddr.address[5], mob_info.mobbuff[4].btaddr.address[4], mob_info.mobbuff[4].btaddr.address[3], 
mob_info.mobbuff[4].btaddr.address[2], mob_info.mobbuff[4].btaddr.address[1], mob_info.mobbuff[4].btaddr.address[0], 
                AT_REPLY_OK); 
                break;
            case 6:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile4_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile5_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile6_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
mob_info.mobbuff[3].btaddr.address[5], mob_info.mobbuff[3].btaddr.address[4], mob_info.mobbuff[3].btaddr.address[3], 
mob_info.mobbuff[3].btaddr.address[2], mob_info.mobbuff[3].btaddr.address[1], mob_info.mobbuff[3].btaddr.address[0], 
mob_info.mobbuff[4].btaddr.address[5], mob_info.mobbuff[4].btaddr.address[4], mob_info.mobbuff[4].btaddr.address[3], 
mob_info.mobbuff[4].btaddr.address[2], mob_info.mobbuff[4].btaddr.address[1], mob_info.mobbuff[4].btaddr.address[0], 
mob_info.mobbuff[5].btaddr.address[5], mob_info.mobbuff[5].btaddr.address[4], mob_info.mobbuff[5].btaddr.address[3], 
mob_info.mobbuff[5].btaddr.address[2], mob_info.mobbuff[5].btaddr.address[1], mob_info.mobbuff[5].btaddr.address[0], 
                AT_REPLY_OK); 
                break;
            case 7:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile4_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile5_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile6_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile7_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
mob_info.mobbuff[3].btaddr.address[5], mob_info.mobbuff[3].btaddr.address[4], mob_info.mobbuff[3].btaddr.address[3], 
mob_info.mobbuff[3].btaddr.address[2], mob_info.mobbuff[3].btaddr.address[1], mob_info.mobbuff[3].btaddr.address[0], 
mob_info.mobbuff[4].btaddr.address[5], mob_info.mobbuff[4].btaddr.address[4], mob_info.mobbuff[4].btaddr.address[3], 
mob_info.mobbuff[4].btaddr.address[2], mob_info.mobbuff[4].btaddr.address[1], mob_info.mobbuff[4].btaddr.address[0], 
mob_info.mobbuff[5].btaddr.address[5], mob_info.mobbuff[5].btaddr.address[4], mob_info.mobbuff[5].btaddr.address[3], 
mob_info.mobbuff[5].btaddr.address[2], mob_info.mobbuff[5].btaddr.address[1], mob_info.mobbuff[5].btaddr.address[0], 
mob_info.mobbuff[6].btaddr.address[5], mob_info.mobbuff[6].btaddr.address[4], mob_info.mobbuff[6].btaddr.address[3], 
mob_info.mobbuff[6].btaddr.address[2], mob_info.mobbuff[6].btaddr.address[1], mob_info.mobbuff[6].btaddr.address[0], 
                AT_REPLY_OK);    
                break;
            case 8:
                memset(&mob_info, 0, sizeof(mob_info));
                ux_bt_get_mobile_address(device_record_num, &mob_info);
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n \
^mobile1_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile2_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile3_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile4_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile5_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile6_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile7_addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n \
^mobile8_addr:%02x:%02x:%02x:%02x:%02x:%02x %s", device_record_num, 
mob_info.mobbuff[0].btaddr.address[5], mob_info.mobbuff[0].btaddr.address[4], mob_info.mobbuff[0].btaddr.address[3], 
mob_info.mobbuff[0].btaddr.address[2], mob_info.mobbuff[0].btaddr.address[1], mob_info.mobbuff[0].btaddr.address[0], 
mob_info.mobbuff[1].btaddr.address[5], mob_info.mobbuff[1].btaddr.address[4], mob_info.mobbuff[1].btaddr.address[3], 
mob_info.mobbuff[1].btaddr.address[2], mob_info.mobbuff[1].btaddr.address[1], mob_info.mobbuff[1].btaddr.address[0], 
mob_info.mobbuff[2].btaddr.address[5], mob_info.mobbuff[2].btaddr.address[4], mob_info.mobbuff[2].btaddr.address[3], 
mob_info.mobbuff[2].btaddr.address[2], mob_info.mobbuff[2].btaddr.address[1], mob_info.mobbuff[2].btaddr.address[0], 
mob_info.mobbuff[3].btaddr.address[5], mob_info.mobbuff[3].btaddr.address[4], mob_info.mobbuff[3].btaddr.address[3], 
mob_info.mobbuff[3].btaddr.address[2], mob_info.mobbuff[3].btaddr.address[1], mob_info.mobbuff[3].btaddr.address[0], 
mob_info.mobbuff[4].btaddr.address[5], mob_info.mobbuff[4].btaddr.address[4], mob_info.mobbuff[4].btaddr.address[3], 
mob_info.mobbuff[4].btaddr.address[2], mob_info.mobbuff[4].btaddr.address[1], mob_info.mobbuff[4].btaddr.address[0], 
mob_info.mobbuff[5].btaddr.address[5], mob_info.mobbuff[5].btaddr.address[4], mob_info.mobbuff[5].btaddr.address[3], 
mob_info.mobbuff[5].btaddr.address[2], mob_info.mobbuff[5].btaddr.address[1], mob_info.mobbuff[5].btaddr.address[0], 
mob_info.mobbuff[6].btaddr.address[5], mob_info.mobbuff[6].btaddr.address[4], mob_info.mobbuff[6].btaddr.address[3], 
mob_info.mobbuff[6].btaddr.address[2], mob_info.mobbuff[6].btaddr.address[1], mob_info.mobbuff[6].btaddr.address[0], 
mob_info.mobbuff[7].btaddr.address[5], mob_info.mobbuff[7].btaddr.address[4], mob_info.mobbuff[7].btaddr.address[3], 
mob_info.mobbuff[7].btaddr.address[2], mob_info.mobbuff[7].btaddr.address[1], mob_info.mobbuff[7].btaddr.address[0], 
                AT_REPLY_OK);
                break;
            default:
                sprintf(app_at_get_tx_reply_data(), "^device_record_num:%d\r\n%s", device_record_num, AT_REPLY_OK);
                break;
        }   
    } else if(app_at_cmd_get_write_read() == AT_CMD_WRITE) {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    } else {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#ifdef PRODUCT_BO1165

static void app_at_cmd_single(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_EXE:{
#ifdef USER_STEREO_CFG
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
#else
            user_timer_ctrl_start(1000, (uint32_t)app_freeman_mode_enter, 0, 0, 0);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
#endif
        }
        break;
    }
}

static void app_at_cmd_wlbtaddr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    uint8_t phynum_buff_bt[6] = {0x00};
    uint8_t rev_phynum_buff_bt[6] = {0x00};

    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_WRITE:{
            u8 side = ux_get_ear_side();
            if(side != UX_EAR_SIDE_LEFT || 12 != len)
            {
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            at_string_to_number((const char *)buf, phynum_buff_bt);
            ux_bt_set_bt_mac_addr(phynum_buff_bt);
            ux_bt_get_bt_mac_addr(rev_phynum_buff_bt);
            if(memcmp(phynum_buff_bt, rev_phynum_buff_bt, 6)){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            APP_AT_CMD_RSP("\r\nLbud ok\r\n");
        }
        break;
    }
}

static void app_at_cmd_wrbtaddr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    uint8_t phynum_buff_bt[6] = {0x00};
    uint8_t rev_phynum_buff_bt[6] = {0x00};

    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_WRITE:{
            u8 side = ux_get_ear_side();
            if(side != UX_EAR_SIDE_RIGHT || 12 != len)
            {
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            at_string_to_number((const char *)buf, phynum_buff_bt);
            ux_bt_set_bt_mac_addr(phynum_buff_bt);
            ux_bt_get_bt_mac_addr(rev_phynum_buff_bt);
            if(memcmp(phynum_buff_bt, rev_phynum_buff_bt, 6)){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            APP_AT_CMD_RSP("\r\nRbud ok\r\n");
        }
        break;
    }
}

static void app_at_cmd_rbtaddr(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    uint8_t rev_phynum_buff_bt[6] = {0x00};

    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_READ:{
            ux_bt_get_bt_mac_addr(rev_phynum_buff_bt);
            APP_AT_CMD_RSP("\r\n%cbud:%02x%02x%02x%02x%02x%02x\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                rev_phynum_buff_bt[0], rev_phynum_buff_bt[1], rev_phynum_buff_bt[2],
                rev_phynum_buff_bt[3], rev_phynum_buff_bt[4], rev_phynum_buff_bt[5]);
        }
        break;
    }
}

static void app_at_cmd_rbtname(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);

    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_READ:{
            APP_AT_CMD_RSP("\r\n%cbud:%s\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                ux_bt_get_bt_name());
        }
        break;
    }
}

static void app_at_cmd_rblename(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);

    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_READ:{
            APP_AT_CMD_RSP("\r\n%cbud:%s\r\n", (ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',
                ux_bt_get_ble_name());
        }
        break;
    }
}

static void app_at_cmd_pairing(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
        break;
        case AT_CMD_EXE:{
            system_event_send(UX_BT_PAIRING_EVENT);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_dut(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_EXE:{
            system_event_send(UX_DUT_EVENT);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_freoff(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            break;
        case AT_CMD_READ:{
            u32 freoff;
            int err;
            err = nvrec_dev_get_xtal_fcap(&freoff);
            if(err){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            APP_AT_CMD_RSP("\r\n%cbud:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',freoff);
        }
        break;
        case AT_CMD_WRITE:{
            if(!buf){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            u32 freoff = app_at_atoi((char *)buf);
            nvrec_dev_set_xtal_fcap(freoff);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

#endif /*SANUO*/
