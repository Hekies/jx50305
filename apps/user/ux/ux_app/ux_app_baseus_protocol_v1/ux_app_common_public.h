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
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_common_public.cpp*/
/*brief: 业务层的公共头文件 供ux_app_common_build_packet.cpp和ux_app_common_handle_packet.cpp存放声明 */

#ifndef __UX_APP_COMMON_PUBLIC_H__
#define __UX_APP_COMMON_PUBLIC_H__

#include "bluetooth_bt_api.h"
#include "ux_app_common_public.h"
#include "ux_key.h"
#include "user_audio.h"

#define PAYLOAD_MAX_SIZE 128 * 3
#define SOF_RECV_CMD 0xBA
#define SOF_SEND_RSP 0xAA
#define SLEEP_MODE_TIMER 60 * 1000
#define MAX_EQ_BANDS 14 // 倍思协议定义最多14个频点

typedef struct
{
    uint8_t sof;                       // 0xBA 表示 App 发送命令，0xAA 表示 Device 响应
    uint8_t command;                   // 命令ID，例如 0x01, 0x02 等
    uint16_t payload_len;              // payload 长度
    uint8_t payload[PAYLOAD_MAX_SIZE]; // 参数或响应数据
} common_packet_format;

typedef void (*build_func_handle_t)(bt_bdaddr_t remote, common_packet_format *receive_packet, ux_app_module_data_t *ux_app_module_data);

typedef struct
{
    build_func_handle_t build_func_handle;
    uint8_t event_id;
} ux_app_common_build_func_handle_t;

extern const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[];
extern const size_t ux_app_common_build_func_handle_size;

// 定义解析函数类型
typedef bool (*parse_payload_func_t)(uint8_t* payload, uint16_t payload_len, cmd_params* params);

// 定义解析函数处理结构体
typedef struct {
    parse_payload_func_t parse_payload_func;
    uint8_t command;
} ux_app_parse_payload_func_handle_t;

// 声明解析函数表和大小
extern ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[];
extern const size_t ux_app_parse_payload_func_handle_size;

typedef enum
{
    // 电量显示
    GET_BATTERY_LEVEL_EVENT = 0x02, // 获取设备电量

    // EQ模式
    GET_EQ_MODE_EVENT = 0x30, // 获取当前EQ模式
    SET_EQ_MODE_EVENT = 0x31, // 设置EQ模式

    // 按键功能配置
    GET_BUTTON_EVENT = 0x21, // 获取按键事件
    SET_BUTTON_EVENT = 0x22, // 设置按键事件

    // 恢复出厂设置
    GET_FACTORY_RESET_SUPPORT_EVENT = 0x36, // 查询耳机是否支持"恢复出厂设置"功能
    SET_FACTORY_RESET_EVENT = 0x37,         // 恢复出厂设置

    // 低延时开关
    GET_LOW_LATENCY_SWITCH_EVENT = 0x23, // 获取低延时开关状态
    SET_LOW_LATENCY_SWITCH_EVENT = 0x24, // 设置低延时开关状态

    // ANC
    GET_ANC_MODE_EVENT = 0x33, // 获取ANC模式
    SET_ANC_MODE_EVENT = 0x34, // 设置ANC模式

    // 空间音效
    GET_SPATIAL_SOUND_EVENT = 0x42, // 获取空间音效
    SET_SPATIAL_SOUND_EVENT = 0x43, // 设置空间音效

    // 抗风噪开关
    GET_WIND_NOISE_SWITCH_EVENT = 0x51, // 获取抗风噪开关状态
    SET_WIND_NOISE_SWITCH_EVENT = 0x52, // 设置抗风噪开关状态

    // 助眠模式
    GET_SLEEP_MODE_EVENT = 0x78, // 获取助眠模式
    SET_SLEEP_MODE_EVENT = 0x79, // 设置助眠模式

    // 听力保护

    // OTA
    GET_DEVICE_VERSION_EVENT = 0x19,         // 获取耳机版本号
    SEND_FIRMWARE_SIZE_VERSION_EVENT = 0x1A, // 发固件大小和版本号
    SEND_FIRMWARE_DATA_EVENT = 0x1B,         // 传输固件数据
    CONFIRM_FIRMWARE_TRANSFER_EVENT = 0x1C,  // 确认传输完成

    // LDAC
    GET_LDAC_SWITCH_EVENT = 0x74, // 获取LDAC开关状态
    SET_LDAC_SWITCH_EVENT = 0x75, // 设置LDAC开关状态

    // 低音增强
    GET_BASS_BOOST_SWITCH_EVENT = 0x53, // 获取低音增强开关状态
    SET_BASS_BOOST_SWITCH_EVENT = 0x54, // 设置低音增强开关状态
} common_event_id_e;

typedef enum
{
    KEY_OPERATION_NONE = 0,        // 无功能
    KEY_OPERATION_PLAY_PAUSE,      // 播放/暂停
    KEY_OPERATION_PREVIOUS_TRACK,  // 上一曲
    KEY_OPERATION_NEXT_TRACK,      // 下一曲
    KEY_OPERATION_VOICE_ASSISTANT, // 激活语音助手
    KEY_OPERATION_LOW_LATENCY,     // 普通模式/低延时模式切换
    KEY_OPERATION_AMBIENT_SOUND,   // 环境音
    KEY_OPERATION_SURROUND_SOUND,  // 全景声
    KEY_OPERATION_GAME_EFFECT,     // 游戏音效
    KEY_OPERATION_FAST_MODE,       // 极速模式
    KEY_OPERATION_LIGHT_EFFECT,    // 灯效切换
    KEY_OPERATION_VOLUME_UP,       // 增大音量
    KEY_OPERATION_VOLUME_DOWN,     // 降低音量
    KEY_OPERATION_BASS_BOOST,      // 低音增强
    KEY_OPERATION_SLEEP_MODE,      // 助眠模式
    KEY_OPERATION_ONE_CLICK_LISTEN // 小雅键（一键唤听）
} common_key_operation_e;

typedef struct
{
    WearSdkKeyOperation wear_operation;
    common_key_operation_e key_operation;
} common_operation_map_entry_t;

extern common_operation_map_entry_t common_operation_map_entry[];
extern const size_t ux_app_parse_payload_key_operation_map_size;

typedef enum
{
    COMMON_EQ_MODE_DEFAULT = 0,  // 默认 / 正常 0x00
    COMMON_EQ_MODE_BASS_BOOST,   // 超重低音 / 电竞 / 人声模式
    COMMON_EQ_MODE_CINEMA,       // 影院音效 / 环绕空间 / 户外模式
    COMMON_EQ_MODE_HIFI,         // HIFI现场 / 重低音
    COMMON_EQ_MODE_CLEAR_VOICE,  // 清澈人声
    COMMON_EQ_MODE_DJ,           // DJ音效 0x05
    COMMON_EQ_MODE_POP,          // 流行
    COMMON_EQ_MODE_JAZZ,         // 爵士
    COMMON_EQ_MODE_CLASSICAL,    // 古典
    COMMON_EQ_MODE_TREBLE_BOOST, // 高音增强
    COMMON_EQ_MODE_ORIGINAL,     // 原声  0x0a
    COMMON_EQ_MODE_ROCK,         // 摇滚经典
    COMMON_EQ_MODE_CUSTOM = 101  // 自定义 0x65
} common_eq_mode_e;

typedef struct
{
    EQ_MODE_E audio_eq_mode;
    common_eq_mode_e common_eq_mode;
} common_eq_mode_map_entry_t;

extern common_eq_mode_map_entry_t common_eq_mode_map_entry[];
extern const size_t ux_app_parse_payload_eq_mode_map_size;

bool ux_app_common_try_find_full_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length, uint8_t *out_buf, uint16_t *full_packet_len);
bool ux_app_common_calc_checksum(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t full_packet_len);
bool ux_app_common_handle_business(bt_bdaddr_t remote, uint8_t *ptrData, uint16_t *full_packet_len);
bool ux_app_common_build_rsp(bt_bdaddr_t remote, common_packet_format *ptrData, uint16_t *full_packet_len);
void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
bool ux_app_common_notify_battery_level(void);
bool ux_app_common_notify_anc_mode(void);

#endif //__UX_APP_COMMON_PUBLIC_H__