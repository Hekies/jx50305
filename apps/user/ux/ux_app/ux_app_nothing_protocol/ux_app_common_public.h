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
#define PROTOCOL_VERSION "4.0"
#define NOTHING_HEADER 0x55
#define PACKET_MIN_SIZE 8 // SOF(1) + Control(2) + Command(2) + Length(2) + FSN(1)

typedef struct
{
    uint8_t sof;                       // SOF = 0x55
    uint16_t control;                  // Control 字段(2字节)
    uint16_t command;                  // Command 字段(2字节)
    uint16_t length;                   // Length 字段(2字节)
    uint8_t fsn;                       // FSN(1字节)
    uint8_t payload[PAYLOAD_MAX_SIZE]; // 可变长度 payload
} common_packet_format;

// rsp packet构建表
typedef void (*build_func_handle_t)(bt_bdaddr_t remote, common_packet_format *receive_packet, ux_app_module_data_t *ux_app_module_data);
typedef struct
{
    build_func_handle_t build_func_handle;
    uint16_t event_id;
} ux_app_common_build_func_handle_t;
extern const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[];
extern const size_t ux_app_common_build_func_handle_size;

// payload解析表
typedef bool (*parse_payload_func_t)(uint8_t *payload, uint16_t payload_len, cmd_params *params);
typedef struct
{
    parse_payload_func_t parse_payload_func;
    uint16_t command;
} ux_app_parse_payload_func_handle_t;
extern ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[];
extern const size_t ux_app_parse_payload_func_handle_size;

typedef enum
{
    //------------------- 电量相关 -------------------
    GET_BATTERY_LEVEL_EVENT = 0XC007,           // 获取设备电量
    NOTIFY_BATTERY_LEVEL_CHANGE_EVENT = 0XE001, // 电量变化通知

    //------------------- 音频功能相关 -------------------
    // EQ设置
    GET_EQ_MODE_EVENT = 0XC044,             // 获取当前EQ模式
    SET_EQ_MODE_EVENT = 0XF041,             // 设置EQ模式
    GET_DIRAC_OPTEO_EQ_MODE_EVENT = 0XC050, // 获取Dirac Opteo EQ模式
    SET_DIRAC_OPTEO_EQ_MODE_EVENT = 0XF01D, // 设置Dirac Opteo EQ模式

    // 音频编码
    GET_HIRES_CODEC_EVENT = 0XC029, // 获取高清音频编码格式
    SET_HIRES_CODEC_EVENT = 0XF01C, // 设置高清音频编码格式

    // 音效增强
    GET_BASS_BOOST_SWITCH_EVENT = 0XC04E, // 获取低音增强开关状态
    SET_BASS_BOOST_SWITCH_EVENT = 0XF051, // 设置低音增强开关状态
    GET_SPATIAL_SOUND_EVENT = 0XC04F,     // 获取空间音效
    SET_SPATIAL_SOUND_EVENT = 0XF052,     // 设置空间音效

    // AudioDo音效
    GET_AUDIODO_SOUND_SWITCH_EVENT = 0XC05A,           // 获取AudioDo音效开关状态
    SET_AUDIODO_SOUND_SWITCH_EVENT = 0XF05C,           // 设置AudioDo音效开关状态
    GET_AUDIODO_SOUND_CONNECTED_EVENT = 0XC05B,        // 获取AudioDo音效连接状态
    SET_AUDIODO_SOUND_CONNECTED_EVENT = 0XF05D,        // 设置AudioDo音效连接状态
    NOTIFY_AUDIODO_SOUND_STATUS_CHANGE_EVENT = 0XE019, // AudioDo音效状态变化通知

    //------------------- 降噪功能 -------------------
    GET_ANC_MODE_EVENT = 0XC01E,           // 获取ANC模式
    SET_ANC_MODE_EVENT = 0XF00F,           // 设置ANC模式
    NOTIFY_ANC_MODE_CHANGE_EVENT = 0XE003, // ANC模式变化通知

    //------------------- 连接相关 -------------------
    GET_PAIRED_DEVICE_LIST_EVENT = 0XC028,                // 获取耳机配对连接列表
    GET_MULTIPOINT_SWITCH_EVENT = 0XC027,                 // 获取双连接开关状态
    SET_MULTIPOINT_SWITCH_EVENT = 0XF01A,                 // 设置双连接开关状态
    SET_DEViCE_CONNECT_EVENT = 0XF01B,                    // 设置设备连接或断开
    NOTIFY_TWS_CONNECTED_STATUS_CHANGE_EVENT = 0XE00A,    // TWS连接状态变化通知
    NOTIFY_DEVICE_CONNECTED_STATUS_CHANGE_EVENT = 0XE00E, // 设备连接状态变化通知

    //------------------- 设备功能配置 -------------------
    GET_EXTRA_FEATURE_STATUS_EVENT = 0XC00E, // 获取耳机特殊功能状态
    SET_EXTRA_FEATURE_STATUS_EVENT = 0XF004, // 设置耳机特殊功能状态
    GET_BUTTON_EVENT = 0XC018,               // 获取按键事件
    SET_BUTTON_EVENT = 0XF003,               // 设置按键事件
    GET_LOW_LATENCY_SWITCH_EVENT = 0XC041,   // 获取低延时开关状态
    SET_LOW_LATENCY_SWITCH_EVENT = 0XF040,   // 设置低延时开关状态

    //------------------- 其他功能 -------------------
    SET_FIND_EARBUDS_EVENT = 0XF002,              // 设置耳机查找功能
    SET_EAR_LEAK_DETECT_EVENT = 0XF014,           // 设置耳道检测功能
    NOTIFY_EAR_LEAK_DETECT_RESULT_EVENT = 0XE00D, // 耳漏检测结果通知
    NOTIFY_DEVICE_STATUS_CHANGE_EVENT = 0XE002,   // 设备状态变化通知
    NOTIFY_NEWS_WIDGET_EVENT = 0XE014,            // 新闻资讯通知

    //------------------- 基础设备信息 -------------------
    GET_PROTOCOL_VERSION_EVENT = 0XC001, // 获取协议版本号
    GET_DEVICE_VERSION_EVENT = 0XC042,   // 获取耳机版本号
    GET_DEVICE_CONFIG_EVENT = 0XC006,    // 获取设备配置信息
    GET_DEVICE_STATUS_EVENT = 0XC00A,    // 获取设备状态
    GET_DEVICE_NAME_EVENT = 0XC01B,      // 获取耳机蓝牙名称
    GET_DEVICE_MODEL_ID_EVENT = 0XC01C,  // 获取耳机型号
    GET_DEVICE_COLOR_ID_EVENT = 0XC00C,  // 获取耳机颜色
    GET_ALL_FEATURES_EVENT = 0XC00D,     // 查询耳机支持的所有功能

//------------------- 调试功能相关 -------------------
#ifdef DUMP_NORMAL_LOG
                                     // 日志调试功能
    LOG_DUMP_DEBUG_COMMANDS_EVENT = 0XFC00,           // 调试命令
    LOG_DUMP_ENTER_TEST_MODE_EVENT = 0XFC01,          // 进入测试模式
    LOG_DUMP_PARAMETER_NEGOTIATION_EVENT = 0XFC02,    // 参数协商
    LOG_DUMP_GET_DEBUG_FILE_LIST_EVENT = 0XFC03,      // 获取调试文件列表
    LOG_DUMP_QUERY_SINGLE_FILE_INFO_EVENT = 0XFC04,   // 查询单个文件信息
    LOG_DUMP_REQUEST_SINGLE_FILE_INFO_EVENT = 0XFC05, // 请求单个文件信息
    LOG_DUMP_DEVICE_SEND_DATA_EVENT = 0XFC06,         // 设备发送数据
    LOG_DUMP_EXIT_TEST_MODE_EVENT = 0XFC07,           // 退出测试模式
    LOG_DUMP_SET_DEBUG_INFO_EVENT = 0XFC08,           // 设置调试信息
    LOG_DUMP_GET_DEBUG_INFO_EVENT = 0XFC09,           // 获取调试信息
#endif

#ifdef MASS_DATA_DOT_ENABLED
                                            // 大数据传输功能
    ENTER_TEST_MODE_FC20 = 0XFC20, // 设备连接后主动向app发起数据请求
    ENTER_TEST_MODE_FC21 = 0XFC21, // app主动发起数据请求
    ENTER_TEST_MODE_FC22 = 0XFC22, // 数据传输
#endif
} common_event_id_e;

typedef enum
{
    KEY_OPERATION_NONE = 0,               // 无功能
    KEY_OPERATION_PLAY_PAUSE,             // 播放/暂停
    KEY_OPERATION_HANG_UP_ANSWER,         // 接听/挂断
    KEY_OPERATION_REJECT,                 // 拒接
    KEY_OPERATION_KEEP_THREE_WAY_CALL,    // 保持三方通话
    KEY_OPERATION_VOLUME_UP,              // 增大音量
    KEY_OPERATION_VOLUME_DOWN,            // 减小音量
    KEY_OPERATION_PREVIOUS_TRACK,         // 上一曲
    KEY_OPERATION_NEXT_TRACK,             // 下一曲
    KEY_OPERATION_NOISE_MODE_SWITCH,      // 降噪模式切换(OFF+ANC+通透)
    KEY_OPERATION_START_VOICE_ASSISTANT,  // 启动自定义语音助手
    KEY_OPERATION_START_GOOGLE_ASSISTANT, // 启动Google语音助
    KEY_OPERATION_START_BISTO,            // 启动Bisto
    KEY_OPERATION_START_ALEXA,            // 启动Alexa
    KEY_OPERATION_COLLECT_FAVORITE,       // 播放收藏歌曲
    KEY_OPERATION_TOGGLE_EQ,              // 舒适噪音
    KEY_OPERATION_TOGGLE_ANC,             // 设置降噪
    KEY_OPERATION_VOLUME_UP_LOOP,         // 持续增大音量
    KEY_OPERATION_VOLUME_DOWN_LOOP,       // 持续减小音量
    KEY_OPERATION_ANC_OFF_ANC,            // 降噪模式切换(OFF+ANC)
    KEY_OPERATION_ANC_OFF_TRANS,          // 降噪模式切换(OFF+通透)
    KEY_OPERATION_ANC_ANC_TRANS,          // 降噪模式切换(ANC+通透)
    KEY_OPERATION_DIALOG_MODE,            // 降噪通话音效
    KEY_OPERATION_PHOTO_MODE,             // 拍照功能
    KEY_OPERATION_WIND_NOISE_CONTROL,     // 支持风控制
    KEY_OPERATION_HANG_UP_REJECT,         // 挂断/拒接
    KEY_OPERATION_SPATIAL_AUDIO,          // Spatial audio切换
    KEY_OPERATION_BASS_ENHANCEMENT,       // Bass Enhancement开关
    KEY_OPERATION_MIC_TEST,               // MIC静音模式开关
    KEY_OPERATION_MEDIA_APP,              // Media app切换
    KEY_OPERATION_NEWS_WIDGET,            // Nothing News Widget
    KEY_OPERATION_RADIO                   // Nothing Radio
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
    COMMON_EQ_MODE_OPTEO = 0,      // Opteo
    COMMON_EQ_MODE_ROCK,           // 摇滚
    COMMON_EQ_MODE_ELECTRONIC,     // 电音
    COMMON_EQ_MODE_POP,            // 流行
    COMMON_EQ_MODE_ENHANCE_VOCALS, // 增强人声
    COMMON_EQ_MODE_CLASSICAL,        // 古典
    COMMON_EQ_MODE_CUSTOM_EQ,      // 自定义
    COMMON_EQ_MODE_BYPASS          // 默认
} common_eq_mode_e;

typedef struct
{
    EQ_MODE_E audio_eq_mode;
    common_eq_mode_e common_eq_mode;
} common_eq_mode_map_entry_t;

extern common_eq_mode_map_entry_t common_eq_mode_map_entry[];
extern const size_t ux_app_parse_payload_eq_mode_map_size;

void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
// void ux_app_common_build_firmware_transfer_progress(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);

bool ux_app_common_notify_battery_level(void);
bool ux_app_common_notify_anc_mode(void);
bool ux_app_common_notify_spatial_sound(void);
bool ux_app_common_notify_eq_mode(void);

// void ux_app_common_ota_transfer_fail(void);
// void ux_app_common_stop_sleep_mode(void);

#endif //__UX_APP_COMMON_PUBLIC_H__