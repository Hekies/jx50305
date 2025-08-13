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

#include "stdio.h"
#include "ux_box.h"
#include <string.h>
#include "uart.h"
#include "charge.h"
#include "device_adapter.h"
#include "ux_main.h"
#include "ux_box_analysis.h"
#include "system.h"
#include "bt.h"
#include "user_debug.h"
#include "system_chip.h"
#include "user_audio.h"
#include "app_at.h"
#include "app_battery.h"
#include "capsensor.h"
#include "ux_app_protocol_manager.h"

#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif
#ifdef PRODUCT_LAVA
#include "battery_algo.h"
#include "nvrecord_extension.h"
#endif
#ifdef BOX_V3_BASEUS
#include "nvrecord_extension.h"
#include "pmu.h"
#include "ux_bt.h"
#include "battery_algo.h"
#include "tws_msg_sync.h"
#include "app_at_flash.h"
#include "app_user.h"
#include "spp.h"
#include "bts_core_if.h"
#endif
#define BOX_DEBUG_OPEN

#ifdef BOX_DEBUG_OPEN
#define BOX_TRACE(n, s, ...)      USER_TRACE(n, "[BOX]" s, ##__VA_ARGS__)
#else
#define BOX_TRACE(...)
#endif

#ifdef BOX_V3_BASEUS
#define BOX_ACK_DATA_POS    (0)
#endif

#if defined(PRODUCT_PM136)
static bool divide_side_flag = false;
#endif
void ux_send_to_box(uint8_t *data, uint16_t lenth)
{
    charger_uart_send_msg_to_box(data, lenth);
}

void ux_send_to_box_complete(void)
{
    device_msg_send(CHG_SEND_UART_DONE, NULL, 0);
}
static bool ux_box_lowbattery_poweroff = false;
static bool ux_box_lowbattery_openbox = false;
bool ux_get_lowbattery_openbox_status(void)
{
    return ux_box_lowbattery_openbox;
}
#if 1//def PRODUCT_LAVA
static bool ux_is_record_peeraddr = false;
void ux_set_record_peeraddr(bool enable)
{
    ux_is_record_peeraddr = enable;
}
bool ux_get_record_peeraddr(void)
{
    return ux_is_record_peeraddr;
}
bool ux_peer_addr_check_null(bt_bdaddr_t *addr)
{
    if (addr->address[0] == 0 && addr->address[1] == 0 && addr->address[2] == 0
        && addr->address[3] == 0 && addr->address[4] == 0 && addr->address[5] == 0)
    {
        return true;
    }
    return false;
}
#endif

#if defined(PRODUCT_PM136)
bool touch_test_isRun = false;
void factory_touch_test(uint8_t key_event)
{
    TRACE(0, "factory_touch_test");
    BOX_ANALYSIS_TYPE_T send_box;
    uint8_t buf[10];
    uint8_t pdata[10];
    uint8_t len = 0;

    send_box.id = ID_BASEUS_BOX;
    send_box.cmd = FACTORY_UART_TOUCH_FUNC_ENABLE;
    send_box.side = (ux_get_ear_side() == UX_EAR_SIDE_LEFT) ? SIDE_LEFT : SIDE_RIGHT;
    send_box.len = 0;
    send_box.data = pdata;

    *(send_box.data + BOX_ACK_DATA_POS) = send_box.side;
    switch(key_event)
    {
        case APP_KEY_EVENT_CLICK:
            *(send_box.data + BOX_ACK_DATA_POS+1) = 1;
            break;
        case APP_KEY_EVENT_DOUBLECLICK:
            *(send_box.data + BOX_ACK_DATA_POS+1) = 2;
            break;
        case APP_KEY_EVENT_TRIPLECLICK:
            *(send_box.data + BOX_ACK_DATA_POS+1) = 3;
            break;
        case APP_KEY_EVENT_ULTRACLICK:
            *(send_box.data + BOX_ACK_DATA_POS+1) = 4;
            break;
        case APP_KEY_EVENT_LONGPRESS:
            *(send_box.data + BOX_ACK_DATA_POS+1) = 5;
        default:
            return;
            break;
    }
    send_box.len = 2;
    ux_box_data_code_handle(buf, &len, send_box);
    ux_send_to_box(buf, len);
}
#endif

#if defined(PRODUCT_PM136)
static bool box_cmd_handle(BOX_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    uint8_t address[6] ={0};
    uint8_t state = 0;
    // 获取存储的蓝牙地址并转换为const char*类型
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    const char *nv_peer_addr = (const char *)nv_record_get_ibrt_peer_addr();
    const char *peer_addr = (const char *)p_ibrt_ctrl->peer_addr.address;
    const char *local_addr = (const char *)bt_get_local_address();

    switch(receive_cmd.cmd) {
        case BOX_UART_VHOUSE_CMD_OPEN_WINDOW:
            if (ux_box_lowbattery_poweroff) {
                BOX_TRACE(0, "ux_box_lowbattery_poweroff %d", ux_box_lowbattery_poweroff);
                ux_box_lowbattery_openbox = true;
            }
            system_event_send(UX_OPEN_BOX_EVENT);
            state = 0;
            device_msg_send(CAP_SET_BOX_STATE, &state, 1);
#ifdef MASS_DATA_DOT_ENABLED
            mass_data_dot_add_event_info(EVENT_ID_POWER_BOX,EVENT_INFO1_BOX,EVENT_INFO2_EAR_OPEN_BOX,0);
#endif
#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data + 1));
            }
#endif
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS + 1) = receive_cmd.data[1];
            *(data + BOX_ACK_DATA_POS + 2) = ux_get_battery_level_local();
            if (bt_tws_is_connected()) {
                *(data + BOX_ACK_DATA_POS + 3) = EARBUD_CONN_STATUS_TWS_CONNECTED;
            } else {
                *(data + BOX_ACK_DATA_POS + 3) = EARBUD_CONN_STATUS_TWS_DISCONNECTED;
            }
            *len = 4;
            break;

        case BOX_UART_VHOUSE_CMD_CLOSE_WINDOW:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_CLOSE_WINDOW");
            if (ux_box_lowbattery_poweroff) {
                BOX_TRACE(0, "ux_box_lowbattery_poweroff %d", ux_box_lowbattery_poweroff);
                ux_box_lowbattery_openbox = false;
            }
#ifdef TEST_VERSION
            BOX_TRACE(0, "TEST_VERSION NO BOX_UART_VHOUSE_CMD_CLOSE_WINDOW");
#else
            system_event_send(UX_CLOSE_BOX_EVENT);
#endif
            state = 1;
            device_msg_send(CAP_SET_BOX_STATE, &state, 1);
#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data + 1));
            }
#endif
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                bt_get_local_mac_address(data + 1);
                TRACE(0,"nv_record_get_ibrt_peer_addr:");
                DUMP8("%02x ", nv_record_get_ibrt_peer_addr(), BT_ADDR_OUTPUT_PRINT_NUM);
                TRACE(0,"p_ibrt_ctrl->peer_addr.address");
                DUMP8("%02x ",p_ibrt_ctrl->peer_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
                TRACE(0,"bt_get_local_address");
                DUMP8("%02x ",bt_get_local_address(), BT_ADDR_OUTPUT_PRINT_NUM);
                // TWS连接请求地址与对耳设备地址或本地地址比较
                if (!strncmp(nv_peer_addr, peer_addr, sizeof(bt_bdaddr_t)) || 
                    !strncmp(peer_addr, local_addr, sizeof(bt_bdaddr_t))) {
                    BOX_TRACE(0, "peer addr is same");
                    memcpy(data + 7, nv_peer_addr, BT_ADDR_OUTPUT_PRINT_NUM);
                } else {
                    memcpy(data + 7, address, BT_ADDR_OUTPUT_PRINT_NUM);
                }

                *(data + BOX_ACK_DATA_POS + 13) = ux_get_battery_level_local();//电量
                *(data + BOX_ACK_DATA_POS + 14) = EARBUD_CONN_STATUS_INIT;
                *len = 15;
                DUMP8("%02x ", data, 15);
            }
            break;
        case BOX_UART_VHOUSE_CMD_GET_VBAT:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_GET_VBAT");
            ux_set_in_box(true);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS + 1) = receive_cmd.data[1];
            *(data + BOX_ACK_DATA_POS + 2) = ux_get_battery_level_local();
            if (bt_tws_is_connected()) {
                *(data + BOX_ACK_DATA_POS + 3) = EARBUD_CONN_STATUS_TWS_CONNECTED;
            } else {
                *(data + BOX_ACK_DATA_POS + 3) = EARBUD_CONN_STATUS_TWS_DISCONNECTED;
            }
            if (bt_get_bt_connect_status()) {
                *(data + BOX_ACK_DATA_POS + 4) = EARBUD_CONN_STATUS_MOBILE_CONNECTED;
            } else {
                *(data + BOX_ACK_DATA_POS + 4) = EARBUD_CONN_STATUS_MOBILE_DISCONNECTED;
            }
            if (bt_get_bt_status() == BT_PAIRING_STATUS) {
                *(data + BOX_ACK_DATA_POS + 4) = EARBUD_CONN_STATUS_PAIRING;
            }
#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data + 1));
            }
#endif
            *len = 5;
            system_event_send(UX_OPEN_BOX_EVENT);
            break;

        case BOX_UART_VHOUSE_CMD_CLOSE_WIN_GET_VBAT:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_CLOSE_WIN_GET_VBAT");
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS + 1) = receive_cmd.data[1];
            *(data + BOX_ACK_DATA_POS + 2) = ux_get_battery_level_local();
            if (bt_tws_is_connected()) {
                *(data + BOX_ACK_DATA_POS + 3) = 0x12;//TWS连接状态
            } else {
                *(data + BOX_ACK_DATA_POS + 3) = 0x13;//TWS未连接状态
            }
            *len = 4;
            break;

        case BOX_UART_VHOUSE_CMD_PWROFF:
            ux_box_lowbattery_poweroff = true;
#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data + 1));
            }
#endif
            if (app_user_get_ux_enter_shipmode() == UX_ENTER_SHIP_MODE) {
                power_cmd_tmode(POWER_ENTER_SHIPMODE);
            } else {
                ux_power_off(BOX_CMD_POWER_OFF);
            }
            break;

        case BOX_UART_VHOUSE_CMD_GET_PAIR:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_GET_PAIR");
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            bt_get_local_mac_address(data + 1);
            bt_get_local_mac_address(data + 7);
            *(data + BOX_ACK_DATA_POS + 13) = 0x00;//未连接过TWS
            *len = 14;
            DUMP8("%02x ", data, 14);
            break;

        case BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR [0]");
            if (ux_peer_addr_check_null((bt_bdaddr_t *)receive_cmd.data)) {
                BOX_TRACE(0, "peer addr is null");
                break;
            }
            DUMP8("%02x ", nv_record_get_ibrt_peer_addr(), BT_ADDR_OUTPUT_PRINT_NUM);
            char dest_bt_addr[6] = {0};
            strncpy(dest_bt_addr, ((const char *)receive_cmd.data + 1), 6);
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR [1]");
            DUMP8("%02x ", dest_bt_addr, 6);
            /*if (!strncmp((const char *)nv_record_get_ibrt_peer_addr(), (const char *)dest_bt_addr, sizeof(bt_bdaddr_t))) {
                BOX_TRACE(0, "peer addr is same");
                break;
            }*/
            ux_set_record_peeraddr(true);
            if (ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
                bt_set_tws_mac_address(TWS_SLAVE_ROLE, (uint8_t *)dest_bt_addr);
            } else {
                bt_set_tws_mac_address(TWS_MASTER_ROLE, (uint8_t *)dest_bt_addr);
            }
            data = NULL;
            *len = 0;

            ux_power_reset(TWS_PAIRING_RESET);
            //system_event_send(UX_BT_PAIRING_EVENT);
            break;

        case BOX_UART_VHOUSE_CMD_CLEAR_PAIR:
            BOX_TRACE(0, "BOX_UART_VHOUSE_CMD_CLEAR_PAIR");
            app_user_set_factory_rest_need_notify(true);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            bt_get_local_mac_address(data + 1);
            *len = 7;
            ux_bt_clear_mobile_reset_event();
            break;

        case BOX_UART_VHOUSE_CMD_SYS_RST:
            pmu_reboot();
            data = NULL;
            *len = 0;
            break;

        case BOX_UART_VHOUSE_CMD_GET_COUNTRY_CODE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS + 1) = 0;//无
            *len = 2;
            break;

        case BOX_UART_VHOUSE_CMD_SET_COUNTRY_CODE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS + 1) = receive_cmd.data[1];
            *len = 2;
            break;

        case BOX_UART_VHOUSE_CMD_CLOSE_WIN_GET_EAR_CHARGE_STATE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            if (ux_get_battery_level_local() > 98) {
                *(data + BOX_ACK_DATA_POS + 1) = FULL_CHARGE;
            } else {
                *(data + BOX_ACK_DATA_POS + 1) = UNFULL_CHARGE;
            }
            *len = 2;
            break;
        
        case BOX_UART_SET_FACTORY_DIVIDE_SIDE:
            if(receive_cmd.data[1]==0)
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = 0;
                divide_side_flag = false;
                *len = 2;
            }
            else if(receive_cmd.data[1]==1)
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = 1;
                divide_side_flag = true;
                *len = 2;
            }
            else
            {
                return false;
            }
            break; 
            
        case BOX_UART_SET_AUDIO_BYPASS:
            if(receive_cmd.data[1]==1)
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = 1;
                audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
                audio_set_dynamic_audio_mode(AUDIO_DYNAMIC_MODE_BYPASS);
                audio_factory_eq_bypass_set(FACTORY_EQ_BYPASS_OPEN);
                *len = 2;
            }
            else
            {
                return false;
            }
            break;
        default:
            break;
    }
    return true;
}
#else
static bool box_cmd_handle(BOX_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    uint8_t state = 0;

    switch(receive_cmd.cmd) {
        case BOX_UART_OPEN:
            if (ux_box_lowbattery_poweroff) {
                BOX_TRACE(0, "ux_box_lowbattery_poweroff %d", ux_box_lowbattery_poweroff);
                ux_box_lowbattery_openbox = true;
            }
            system_event_send(UX_OPEN_BOX_EVENT);
            state = 0;
            device_msg_send(CAP_SET_BOX_STATE, &state, 1);
            #ifdef MASS_DATA_DOT_ENABLED
            mass_data_dot_add_event_info(EVENT_ID_POWER_BOX,EVENT_INFO1_BOX,EVENT_INFO2_EAR_OPEN_BOX,0);
            #endif

#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data));
            }
#endif
            *data = ux_get_battery_level_local();
            *len = 1;
            break;
        case BOX_UART_CLOSE:
            if (ux_box_lowbattery_poweroff) {
                BOX_TRACE(0, "ux_box_lowbattery_poweroff %d", ux_box_lowbattery_poweroff);
                ux_box_lowbattery_openbox = false;
            }
            system_event_send(UX_CLOSE_BOX_EVENT);
            state = 1;
            device_msg_send(CAP_SET_BOX_STATE, &state, 1);
#ifndef USER_STEREO_CFG
            if (receive_cmd.len > 0) {
                ux_set_battery_level_box_local(*(receive_cmd.data));
            }
#endif
            *data = ux_get_battery_level_local();
            *len = 1;
            break;
        case BOX_UART_AG_PAIR:
            system_event_send(UX_BT_PAIRING_EVENT);
            *data = 0x7d;
            *len = 1;
            break;
        case BOX_UART_BT_STATUS:
            *data = 0xff;
            //配对状态 0x7E
            if (bt_get_bt_status() == BT_PAIRING_STATUS) {
                *data &= (uint8_t)(~(1 << 0));
				*data &= (uint8_t)(~(1 << 7));
            }
            //和手机连接成功状态 0x7D
            else if (bt_get_bt_status() == BT_CONNECTED_STATUS) {
                *data &= (uint8_t)(~(1 << 1));
				*data &= (uint8_t)(~(1 << 7));
            }
            //tws配对状态 0x7B
            else if (bt_get_bt_status() == TWS_PAIRING_STATUS) {
                *data &= (uint8_t)(~(1 << 2));
				*data &= (uint8_t)(~(1 << 7));
            }
            *len = 1;
            if (receive_cmd.len > 0) {
#ifndef USER_STEREO_CFG
                ux_set_battery_level_box_local(*(receive_cmd.data));
#endif
                *(data + 1) = ux_get_battery_level_local();
                *len = 2;
            }
            system_event_send(UX_OPEN_BOX_EVENT);
            break;
        case BOX_UART_BATTERY_INFO:
            if (receive_cmd.len > 0) {
#ifndef USER_STEREO_CFG
                ux_set_battery_level_box_local(*(receive_cmd.data));
#endif
            }
            *data = ux_get_battery_level_local();
            *len = 1;
            break;
        case BOX_UART_POWEROFF:
            ux_box_lowbattery_poweroff = true;
            *data = ux_get_battery_level_local();
            if (app_battery_get_current_volt() > 4340)
            {
                *(data + 1) = 1;
            }
            else
            {
                *(data + 1) = 0;
            }
            *len = 2;
            ux_power_off(BOX_CMD_POWER_OFF);
            break;
        case BOX_UART_GET_TWS_ADDR:
            bt_get_local_mac_address(data);
            *len = 6;
            break;
        case BOX_UART_GET_LOCAL_MAC:
            bt_get_local_mac_address(data);
            *len = 6;
            break;
        case BOX_UART_SET_MAC:

            if (ux_get_ear_side() == UX_EAR_SIDE_LEFT) {
                bt_set_tws_mac_address(TWS_SLAVE_ROLE, receive_cmd.data);
            } else {
                bt_set_tws_mac_address(TWS_MASTER_ROLE, receive_cmd.data);
            }
            *data = 0xff;
            *len = 1;
            break;
        case BOX_UART_TWS_PAIR:
            system_event_send(UX_TWS_PAIRING_EVENT);
            *data = 0xff;
            *len = 1;
            break;
        default:
            return false;
            break;
    }

    return true;
}
#endif

#if defined(PRODUCT_PM136)
static bool fac_cmd_handle(BOX_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    TRACE(0, "fac_cmd_handle");
    TRACE(0, "cmd: %02X \r\nreceive_data:",receive_cmd.cmd);
    DUMP8("%02x ", receive_cmd.data, receive_cmd.len);
    static uint8_t CALIB_WEAR_STATUS = 0;
    uint8_t mic = 0;
    switch(receive_cmd.cmd) {
        case FACTORY_UART_GET_RIGHT_LEFT_ADDR_AND_TWS_ADDR:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            ux_bt_get_bt_mac_addr(data + BOX_ACK_DATA_POS+1);
            memcpy(data + BOX_ACK_DATA_POS+7, nv_record_get_ibrt_peer_addr(), 6);
            ux_app_protocol_manager_reverse_addr(data + BOX_ACK_DATA_POS+7);
            ux_bt_get_peer_mac_address(data + BOX_ACK_DATA_POS+13);
            *len = 19;
            break;

        case FACTORY_UART_CAPSENSOR_WEAR_AUTO_PLAY:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_TEST_MIC:
            mic = receive_cmd.data[1]+1;
            if(mic!=MIC_TEST_TALK&&mic!=MIC_TEST_FF)
            {
                return false;
            }
            SetMicResponse(mic);
            ux_factory_mic_test_tws_send_handle(&mic);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_CAPSENSOR_WEAR_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_CAPSENSOR_WEAR_STATUS:
            *(data + BOX_ACK_DATA_POS) = 1;
            *(data + BOX_ACK_DATA_POS + 1) = 1;
            *(data + BOX_ACK_DATA_POS + 2) = 1;
            *len = 3;
            break;

        case FACTORY_UART_TOUCH_FUNC_ENABLE:
            if(receive_cmd.data[1]==0)
            {
                touch_test_isRun = true;
                ux_factory_touch_test_tws_send_handle((uint8_t*)&touch_test_isRun);
            }
            else if(receive_cmd.data[1]==1)
            {
                touch_test_isRun = false;
                ux_factory_touch_test_tws_send_handle((uint8_t*)&touch_test_isRun);
            }
            return false;
            break;

        case FACTORY_UART_RW_EARCOLOR:
            if(receive_cmd.data[1]==0)
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = at_ear_color_read_to_flash();
                *len = 2;
            }
            else if(receive_cmd.data[1]==1)
            {
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                at_ear_color_write_to_flash(receive_cmd.data[2]);
                *(data + BOX_ACK_DATA_POS+1) = receive_cmd.data[2];
                *len = 2;
            }
            else
            {
                return false;
            }
            break;

            case FACTORY_UART_GET_CHIP_VERSION:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            memcpy(data + BOX_ACK_DATA_POS + 1, "BES2710IHC_6Z",  13);
            *len = 14;
            break;

        case FACTORY_UART_DOLBY_MODE_SWITCH:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_LOW_LATENCY_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_AUDIO_BASS_ENHANCER_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_SPEECH_TX_2MIC_NS8_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_SHIP_MODE_ENABLE:
            app_user_set_ux_enter_shipmode(UX_ENTER_SHIP_MODE);
            app_user_flash_refresh();
            power_cmd_tmode(POWER_ENTER_SHIPMODE);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_GET_BT_ADDR:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            ux_bt_get_bt_mac_addr(data + BOX_ACK_DATA_POS+1);
            *len = 7;
            break;

        case FACTORY_UART_GET_SW_VERSION:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            factory_system_sw_version_get(data + BOX_ACK_DATA_POS+1);
            *len = 7;
            break;

        case FACTORY_UART_GET_NTC_VALUE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS+1) = (uint8_t)power_get_data(POWER_BATTERY_TEMPERATURE);;
            *len = 2;
            break;

        case FACTORY_UART_GET_EAR_BATTERY_VALUE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *(data + BOX_ACK_DATA_POS+1) = (uint8_t)power_get_data(POWER_DSOC);
            *(data + BOX_ACK_DATA_POS+2) = power_get_data(POWER_BATTERY_VOLTAGE)>>8;
            *(data + BOX_ACK_DATA_POS+3) = power_get_data(POWER_BATTERY_VOLTAGE);
            *len = 4;
            break;

        case FACTORY_UART_SHUTDOWN:
            ux_power_off(PROTECT_POWER_OFF);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;
        
        case FACTORY_UART_DUT:
            system_event_send(UX_DUT_EVENT);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_RESET:
            ux_power_reset(NORMAL_RESET);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_CLEAR_TWS_RECORD:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            bt_clear_all_device_record(TWS_AND_BT_CLEAR_RECORD);
            *len = 1;
            break;

        case FACTORY_UART_GET_TWS_RECORD:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            ux_bt_get_peer_mac_address(data + BOX_ACK_DATA_POS + 1);
            *len = 7;
            break;

        case FACTORY_UART_FACTORY_RESET:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            bt_clear_all_device_record(TWS_AND_BT_CLEAR_RECORD);
            app_user_clear_all_data();
            if(receive_cmd.data[1] == 0)
            {
            }
            else if(receive_cmd.data[1] == 1)
            {
                power_cmd_tmode(POWER_ENTER_SHIPMODE);
            }
            else
            {
                return false;
            }
            *len = 1;
            break;

        case FACTORY_UART_PAIRING:
            system_event_send(UX_BT_PAIRING_EVENT);
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_DRC_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_EQ_ENABLE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;

        case FACTORY_UART_DLD_CMD:
            if (*(receive_cmd.data + 1) == 0x01) {
                system_event_send(UX_DLD_EVENT);
            }
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            *len = 1;
            break;
        
        case FACTORY_UART_GET_BT_NAME:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            memcpy((data + BOX_ACK_DATA_POS+1) , ux_bt_get_bt_name(), strlen((char const*)ux_bt_get_bt_name()));
            *len = 1+strlen((char const*)ux_bt_get_bt_name());
            break;

        case FACTORY_UART_R_SN:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            at_sn_read_to_flash(data + BOX_ACK_DATA_POS+1);
            *len = 17;
            break;
        
        case FACTORY_UART_W_SN:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            at_sn_write_to_flash(receive_cmd.data+1);
            memcpy((data + BOX_ACK_DATA_POS+1) , receive_cmd.data+1, 16);
            *len = 17;
            break;

        case FACTORY_UART_W_BT_ADDR:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
            ux_bt_set_bt_mac_addr(receive_cmd.data+1);
            memcpy((data + BOX_ACK_DATA_POS+1) , receive_cmd.data+1, 6);
            *len = 7;
            break;

        case FACTORY_UART_CALIB_WEAR_DETECT_CMD:
            if(receive_cmd.data[1]==1)
            {
                TRACE(0, "FACTORY_UART_CALIB_WEAR_CLEARANCE_CMD");
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = receive_cmd.data[1];
                factory_cap_get_wear_clearance_data(data + BOX_ACK_DATA_POS,len);
                CALIB_WEAR_STATUS = 1;
            }
            else if(receive_cmd.data[1]==2&&CALIB_WEAR_STATUS==1)
            {
                TRACE(0, "FACTORY_UART_CALIB_WEAR_DIFF_CMD");
                *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
                *(data + BOX_ACK_DATA_POS+1) = receive_cmd.data[1];
                factory_cap_get_wear_diff_data(data + BOX_ACK_DATA_POS,len);
                CALIB_WEAR_STATUS = 0;
            }
            else 
            {
                return false;
            }
            break;

        case FACTORY_UART_FREEMAN_MODE:
            *(data + BOX_ACK_DATA_POS) = receive_cmd.side;
#ifndef USER_STEREO_CFG
            user_timer_ctrl_stop((uint32_t)app_freeman_mode_enter); 
            user_timer_ctrl_start(1000, (uint32_t)app_freeman_mode_enter, 0, 0, 0);
#endif
            *len = 1;
            break;


        default:
            return false;
            break;
    }
    return true;
}
#else
static bool fac_cmd_handle(BOX_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    TRACE(0, "fac_cmd_handle");
    TRACE(0, "cmd: %02X \r\nreceive_data:",receive_cmd.cmd);
    DUMP8("%02x ", receive_cmd.data, receive_cmd.len);
    switch(receive_cmd.cmd) {
        case FACTORY_UART_DUT_CMD:
            system_event_send(UX_DUT_EVENT);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_FREEMAN_MODE:
            //bt_clear_all_device_record(true);
#ifndef USER_STEREO_CFG
            user_timer_ctrl_start(1000, (uint32_t)app_freeman_mode_enter, 0, 0, 0);
#endif
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_DLD_CMD:
            system_event_send(UX_DLD_EVENT);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_SET_TALK_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_TALK);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_SET_FF_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_FF);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_SET_FB_MIC_CMD:
            audio_sco_set_factory_select_mic(MIC_TEST_FB);
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_SHIP_CMD:
            system_event_send(UX_POWER_SHIP_MODE);
            *data = 0x7d;
            *len = 1;
            break;

        default:
            return false;
            break;
    }
    return true;
}
#endif

#ifndef PRODUCT_PM136
static bool faclog_cmd_handle(BOX_ANALYSIS_TYPE_T receive_cmd, uint8_t *data, uint8_t *len)
{
    switch(receive_cmd.cmd) {
        case FACTORY_UART_CMD_GET_LOG_SIZE:
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_CMD_LOG_START_TRANSIMT:
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_CMD_LOG_TRANSIMT:
            *data = 0x7d;
            *len = 1;
            break;
        case FACTORY_UART_CMD_LOG_END_TRANSIMT:
            *data = 0x7d;
            *len = 1;
            break;
        default:
            return false;
            break;
    }
    return true;
}
#endif

#ifdef PRODUCT_PM136
void ux_receive_from_box(uint8_t *data, uint8_t lenth)
{
    BOX_ANALYSIS_TYPE_T receive_box;
    BOX_ERROE_CODE_T ret = ux_box_data_decode_handle(data, lenth, &receive_box);
    if (ret == BOX_CMD_OK) {
        BOX_ANALYSIS_TYPE_T send_box;
        uint8_t buf[150];
        uint8_t pdata[150];
        uint8_t len = 0;
        bool result = false;

        send_box.id = receive_box.id;
        send_box.cmd = receive_box.cmd;
        send_box.side = (ux_get_ear_side() == UX_EAR_SIDE_LEFT) ? SIDE_LEFT : SIDE_RIGHT;
        send_box.len = 0;
        send_box.data = pdata;

        BOX_TRACE(0, "ux_receive_from_box id:[0x%02x], cmd:[0x%02x], side:[0x%02x], len:[0x%02x]", receive_box.id, receive_box.cmd, receive_box.side, receive_box.len);
        BOX_TRACE(0, "send_box.side side:[0x%02x]", send_box.side);

        if (receive_box.side == 0 || receive_box.cmd == 0) {
            return;
        }
        
        if (receive_box.cmd >= BOX_UART_CMD_START && receive_box.cmd <= BOX_UART_CMD_END) {
            if (receive_box.side != send_box.side) {
                //return;
            }
            result = box_cmd_handle(receive_box, send_box.data, &send_box.len);
        } else if (receive_box.cmd >= FACTORY_UART_CMD_START && receive_box.cmd <= FACTORY_UART_CMD_END) {
            if (receive_box.side != send_box.side) {
                //产测时，区分左右耳来进行指令收发
                if(divide_side_flag){
                    return;
                }
                receive_box.side = send_box.side;
            }
            result = fac_cmd_handle(receive_box, send_box.data, &send_box.len);
        }

        if (result == false) {
            return;
        }
        ux_box_data_code_handle(buf, &len, send_box);

        if(app_at_cmd_get_source() == AT_SOURCE_PATH_SPP)
        {
            send_msg_to_spp(buf, len);
            app_at_cmd_set_source(AT_SOURCE_PATH_UART);
            return;
        }

        ux_send_to_box(buf, len);
    } else {

        if(app_at_cmd_get_source() == AT_SOURCE_PATH_SPP)
        {
            return;
        }

        app_at_cmd_receive(AT_SOURCE_PATH_UART, data, lenth);
    }
}
#else
void ux_receive_from_box(uint8_t *data, uint8_t lenth)
{
    BOX_ANALYSIS_TYPE_T receive_box;
    BOX_ERROE_CODE_T ret = ux_box_data_decode_handle(data, lenth, &receive_box);
    if (ret == BOX_CMD_OK) {
        BOX_ANALYSIS_TYPE_T send_box;
        uint8_t buf[150];
        uint8_t pdata[150];
        uint8_t len = 0;
        bool result = false;

        send_box.cmd = receive_box.cmd;
        send_box.side = (ux_get_ear_side() == UX_EAR_SIDE_LEFT) ? SIDE_LEFT : SIDE_RIGHT;
        send_box.len = 0;
        send_box.data = pdata;


        BOX_TRACE(0, "ux_receive_from_box 0x%2x, 0x%2x, 0x%2x", receive_box.cmd, receive_box.side, receive_box.len);

        if (receive_box.side == 0 || receive_box.cmd == 0) {
            return;
        }
        
        if (receive_box.cmd >= BOX_UART_CMD_START && receive_box.cmd <= BOX_UART_CMD_END) {
            // if (receive_box.side != send_box.side) {
            //     return;
            // }
            result = box_cmd_handle(receive_box, send_box.data, &send_box.len);
        } else if (receive_box.cmd >= FACTORY_UART_CMD_START && receive_box.cmd <= FACTORY_UART_CMD_END) {
            if (receive_box.side != send_box.side) {
                receive_box.side = send_box.side;
            }
            result = fac_cmd_handle(receive_box, send_box.data, &send_box.len);
        }

        else if (receive_box.cmd >= FACTORY_LOG_UART_CMD_START && receive_box.cmd <= FACTORY_LOG_UART_CMD_END) {
            result = faclog_cmd_handle(receive_box, send_box.data, &send_box.len);
        }

        if (result == false) {
            return;
        }
        ux_box_data_code_handle(buf, &len, send_box);

        ux_send_to_box(buf, len);
    } else {
        app_at_cmd_receive(AT_SOURCE_PATH_UART, data, lenth);
    }
}
#endif
void ux_box_init(void)
{
    UART_OPERATE_T uart_op;
    uart_op.rx = ux_receive_from_box;
    uart_op.tx_done = ux_send_to_box_complete;
    uart_init(uart_op);
}


