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
#include "ux_key.h"
#include "user_audio.h"

// 宏区域
/****************************************************************************/
#define SOUNDPEATS_SOF 0xFF              // 包头
#define SOUNDPEATS_PROTOCOL_VERSION 0x04 // 协议版本
#define SOUNDPEATS_VENDOR_ID 0x000A      // 厂商ID
#define SOUNDPEATS_EQ_VENDOR_ID 0x001D   // eq厂商ID

#define OTA_BUFFER_SIZE_MAX 512 // ota包raw_data大小
#ifndef PAYLOAD_MAX_SIZE
#define PAYLOAD_MAX_SIZE (OTA_BUFFER_SIZE_MAX + 8)
#endif
#define PAYLOAD_MIN_SIZE 256

#define RECEIVE_QUEUE_SIZE 2048

#define OTA_TRANSMIT_TIMEOUT 6000   // ota传输超时时间
#define OTA_RETRANSMIT_TIMEOUT 3000 // ota重传超时时间

#define PAYLOAD_MAP_TABLE_SPATIAL_SOUND "spatial_sound"
#define PAYLOAD_MAP_TABLE_EAR_COLOR "ear_color"
#define PAYLOAD_MAP_TABLE_OPERATION "operation"
#define PAYLOAD_MAP_TABLE_TONE_LANGUAGE "tone_language"

#define SET_MAX_MIN(max, min, value) ((value) > (max)? (max) : ((value) < (min)? (min) : (value)))  //设置边界
// 枚举区域
/****************************************************************************/
typedef enum
{
    //------------------- 电量相关 -------------------
    GET_BATTERY_LEVEL_EVENT = 0X0302,       // 获取设备电量
    GET_LEFT_BATTERY_LEVEL_EVENT = 0X0306,  // 获取左耳电量
    GET_RIGHT_BATTERY_LEVEL_EVENT = 0X0307, // 获取右耳电量
    GET_BOX_BATTERY_LEVEL_EVENT = 0X0323,   // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    GET_EQ_MODE_EVENT = 0X03F6,           // 获取当前EQ模式 no use
    SET_EQ_MODE_EVENT = 0X0E02,           // 设置EQ模式
    GET_DYNAMIC_EQ_SWITCH_EVENT = 0X0331, // 获取动态EQ开关状态
    SET_DYNAMIC_EQ_SWITCH_EVENT = 0X0332, // 设置动态EQ开关状态
#ifdef A2DP_LDAC_ON

    // 音频编码
    GET_LDAC_SWITCH_EVENT = 0X0338, // 获取LDAC开关状态
    SET_LDAC_SWITCH_EVENT = 0X0339, // 设置LDAC开关状态
#endif

    // 音效增强
    GET_BASS_BOOST_SWITCH_EVENT = 0X03FF, // 获取低音增强开关状态 no use
    SET_BASS_BOOST_SWITCH_EVENT = 0X03F1, // 设置低音增强开关状态 no use
    GET_SPATIAL_SOUND_EVENT = 0X0348,     // 获取空间音效
    SET_SPATIAL_SOUND_EVENT = 0X0354,     // 设置空间音效
    SWITCH_SPATIAL_SOUND_EVENT = 0X0349,  // 切换空间音效模式
    SET_DOLBY_SUPPORT_EVENT = 0X0362,     // 手机是否支持 Dolby音效

    GET_DYNAMIC_SOUND_EVENT = 0X03FF, // 获取动态音效状态 no use
    SET_DYNAMIC_SOUND_EVENT = 0X03F2, // 设置动态音效状态 no use

    // 听力保护
    GET_HEARING_PROTECTION_EVENT = 0X03FF, // 获取听力保护状态 no use
    SET_HEARING_PROTECTION_EVENT = 0X03FF, // 设置听力保护状态 no use

    GET_ADAPTIVE_SWITCH_EVENT = 0X03FF, // 获取自适应开关状态 no use
    SET_ADAPTIVE_SWITCH_EVENT = 0X03FF, // 设置自适应开关状态 no use

    //------------------- 降噪功能 -------------------
    GET_ANC_MODE_EVENT = 0X03FF,          // 获取ANC模式 no use
    SET_ANC_MODE_EVENT = 0X03F3,          // 设置ANC模式 no use
    GET_WIND_NOISE_SWITCH_EVENT = 0X03FF, // 获取抗风噪开关状态 no use
    SET_WIND_NOISE_SWITCH_EVENT = 0X03FF, // 设置抗风噪开关状态 no use

    //------------------- 设备功能配置 -------------------
    GET_BUTTON_EVENT = 0X03AA,                // 获取按键事件
    SET_BUTTON_EVENT = 0X03AB,                // 设置按键事件
    SET_RESET_BUTTONS_EVENT = 0X03AC,         // 重置按键事件
    GET_DISABLE_TOUCH_SWITCH_EVENT = 0X0312,  // 获取[禁用全部触摸功能]开关状态
    SET_DISABLE_TOUCH_SWITCH_EVENT = 0X0313,  // 设置[禁用全部触摸功能]开关状态
    GET_FACTORY_RESET_SUPPORT_EVENT = 0X03FF, // 查询耳机是否支持"恢复出厂设置"功能 no use
    SET_FACTORY_RESET_EVENT = 0X0305,         // 恢复出厂设置
    GET_LOW_LATENCY_SWITCH_EVENT = 0X030E,    // 获取低延时开关状态
    SET_LOW_LATENCY_SWITCH_EVENT = 0X030F,    // 设置低延时开关状态
    SET_FIND_EARBUDS_EVENT = 0X03FF,          // 设置查找耳机 no use
    GET_BATTERY_SAVER_MODE_EVENT = 0X03FF,    // 获取续航增强模式 no use
    SET_BATTERY_SAVER_MODE_EVENT = 0X03FF,    // 设置续航增强模式 no use

    GET_FIND_LEFT_EARBUDS_EVENT = 0X034A,  // 获取左耳机响铃状态
    SET_FIND_LEFT_EARBUDS_EVENT = 0X033A,  // 设置左耳机响铃开关
    GET_FIND_RIGHT_EARBUDS_EVENT = 0X034B, // 获取右耳机响铃状态
    SET_FIND_RIGHT_EARBUDS_EVENT = 0X033B, // 设置右耳机响铃开关

    GET_MULTIPOINT_SWITCH_EVENT = 0X0314,      // 获取双连接开关状态
    SET_MULTIPOINT_SWITCH_EVENT = 0X0315,      // 设置双连接开关状态
    GET_DEVICE_CONNECTED_COUNT_EVENT = 0X03FF, // 查询耳机已连接设备数量 no use
    SET_PAIRING_MODE_EVENT = 0X03FF,           // 设置耳机进入配对状态 no use
    SET_DEVICE_CONNECT_STATE_EVENT = 0X0353,   // 设置耳机与经典蓝牙连接的状态
    GET_PAIRED_LIST_EVENT = 0X0352,            // 获取连接列表数据

    SET_RESTART_EVENT = 0X0316,           // 设置重启
    GET_WEAR_CHECK_SWITCH_EVENT = 0X030C, // 获取入耳检测开关状态
    SET_WEAR_CHECK_SWITCH_EVENT = 0X030D, // 设置入耳检测开关
    GET_PUMPWATER_SWITCH_EVENT = 0X0350,  // 获取排水提示音开关状态
    SET_PUMPWATER_SWITCH_EVENT = 0X033E,  // 设置排水提示音开关状态
    GET_TONE_LANGUAGE_EVENT = 0X0321,     // 获取提示音语言
    SET_TONE_LANGUAGE_EVENT = 0X0322,     // 设置提示音语言
    GET_TONE_LEVEL_EVENT = 0X0319,        // 获取提示音音量大小
    SET_TONE_LEVEL_EVENT = 0X0320,        // 设置提示音音量大小

    //------------------- 助眠功能 -------------------
    GET_SLEEP_MODE_EVENT = 0X03FF, // 获取助眠模式 no use
    SET_SLEEP_MODE_EVENT = 0X03F5, // 设置助眠模式 no use

    //------------------- OTA升级 -------------------
    SEND_FIRMWARE_SIZE_VERSION_EVENT = 0X031A, // 发固件大小和版本号 no use
    FIRMWARE_TRANSFER_PROGRESS_EVENT = 0X031B, // 固件数据传输 no use
    FIRMWARE_TRANSFER_FINISH_EVENT = 0X031C,   // 固件传输完成 no use

    //------------------- 基础设备信息 -------------------
    GET_DEVICE_MAC_EVENT = 0X0351,      // 获取耳机地址
    GET_DEVICE_VERSION_EVENT = 0X0309,  // 获取耳机版本号
    GET_BT_STATE_EVENT = 0X0317,        // 获取经典蓝牙状态
    GET_ALL_FEATURES_EVENT = 0X03FF,    // 查询耳机支持的所有功能 no use
    GET_DEVICE_COLOR_ID_EVENT = 0X0326, // 获取耳机颜色
} common_event_id_e;

typedef enum
{
    KEY_OPERATION_NONE = 0,             // 无功能
    KEY_OPERATION_VOLUME_UP,            // 增大音量
    KEY_OPERATION_VOLUME_DOWN,          // 降低音量
    KEY_OPERATION_PLAY_PAUSE,           // 播放/暂停
    KEY_OPERATION_LOW_LATENCY,          // 普通模式/低延时模式切换
    KEY_OPERATION_PREVIOUS_TRACK,       // 上一曲
    KEY_OPERATION_NEXT_TRACK,           // 下一曲
    KEY_OPERATION_OFF_NOISE_REDUCTION,  // 降噪切换(关闭-降噪) 
    KEY_OPERATION_VOICE_ASSISTANT,      // 激活语音助手
    KEY_OPERATION_SURROUND_SOUND,       // 全景声
    KEY_OPERATION_AMBIENT_SOUND,        // 环境音
    KEY_OPERATION_GAME_EFFECT,          // 游戏音效
    KEY_OPERATION_FAST_MODE,            // 极速模式
    KEY_OPERATION_LIGHT_EFFECT,         // 灯效切换
    KEY_OPERATION_BASS_BOOST,           // 低音增强
    KEY_OPERATION_SLEEP_MODE,           // 助眠模式
    KEY_OPERATION_ONE_CLICK_LISTEN,     // 小雅键（一键唤听）
    KEY_OPERATION_DYNAMIC_SOUND,        // 动态音效
    KEY_OPERATION_WAKE_UP_AI,           // 唤醒AI对话
} common_key_operation_e;

typedef enum
{
    COMMON_KEY_GESTURE_DOUBLE_CLICK = 0, // 双击
    COMMON_KEY_GESTURE_TRIPLE_CLICK,     // 三击
    COMMON_KEY_GESTURE_LONG_PRESS,       // 长按
    COMMON_KEY_GESTURE_SINGLE_CLICK,     // 单击
} common_key_gesture_e;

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
    COMMON_EQ_MODE_VOCAL_BOOST,  // 人声增强
    COMMON_EQ_MODE_CUSTOM = 101  // 自定义 0x65
} common_eq_mode_e;

typedef enum
{
    COMMON_RET_CODE_NORMAL_FAIL = 0X00, // 普通失败
    COMMON_RET_CODE_SUCCESS = 0X01,     // 成功
    COMMON_RET_CODE_LHDC_FAIL = 0X0A,   // 因为LHDC导致失败
    COMMON_RET_CODE_LDAC_FAIL = 0X0B,   // 因为LDAC导致失败
    COMMON_RET_CODE_MONO_FAIL = 0X0C,   // 单耳连接导致失败
    COMMON_RET_CODE_CALL_FAIL = 0X0D,   // 手机通话中导致失败
} common_ret_code;

typedef enum
{
    COMMON_DYNAMIC_SOUND_NORMAL = 0x00,     // 正常模式
    COMMON_DYNAMIC_SOUND_BASS_BOOST = 0x01, // 低音增强
    COMMON_DYNAMIC_SOUND_DYNAMICEQ = 0x02,  // 动态均衡
} common_dynamic_sound_mode_e;

typedef enum
{
    COMMON_SPATIAL_SOUND_NORMAL = 0x00, // 正常模式
    COMMON_SPATIAL_SOUND_MUSIC = 0x01,  // 音乐模式
    COMMON_SPATIAL_SOUND_CINEMA = 0x02, // 影院模式
} common_spatial_sound_mode_e;

// 耳机颜色color_id 0xF1`~`FF`代表需求文档中不存在颜色
typedef enum
{
    COMMON_EAR_COLOR_INVALID = 0xFF,             // 无效
    COMMON_EAR_COLOR_BLACK = 0,                  // 黑色
    COMMON_EAR_COLOR_WHITE = 1,                  // 白色
    COMMON_EAR_COLOR_GRAY = 8,                   // 灰色
    COMMON_EAR_COLOR_BLUE = 7,                   // 蓝色
    COMMON_EAR_COLOR_PINK = 3,                   // 粉色
    COMMON_EAR_COLOR_GREEN = 0xF1,               // 绿色
    COMMON_EAR_COLOR_PURPLE = 2,                 // 紫色 
    COMMON_EAR_COLOR_RED = 0xF2,                 // 红色
    COMMON_EAR_COLOR_GOLD = 4,                   // 金色
    COMMON_EAR_COLOR_SILVER = 0xF3,              // 银色
    COMMON_EAR_COLOR_GRADIENT = 0xF4,            // 渐变色
    COMMON_EAR_COLOR_TRANSPARENT_GRAY = 0x05,    // 透明灰色
    COMMON_EAR_COLOR_TRANSLUCENT_WHITE = 0x06,   // 透白色
} common_ear_color_enum_e;

//soundpeats协议的按键手势
typedef enum
{
    COMMON_KEY_EVENT_NONE = 0,               // 无事件
    COMMON_LEFT_CLICK_EVENT = 1,             // 左单击
    COMMON_RIGHT_CLICK_EVENT,                // 右单击
    COMMON_LEFT_DOUBLECLICK_EVENT,           // 左双击
    COMMON_RIGHT_DOUBLECLICK_EVENT,          // 右双击
    COMMON_LEFT_TRIPLECLICK_EVENT,           // 左三击
    COMMON_RIGHT_TRIPLECLICK_EVENT,          // 右三击
    COMMON_LEFT_LONGPRESS_EVENT,             // 左长按
    COMMON_RIGHT_LONGPRESS_EVENT,            // 右长按
} common_key_event_enum_e;

// 提示音语种类型
typedef enum
{
    COMMON_TONE_TYPE_ENGLISH = 0x00,    // 英语
    COMMON_TONE_TYPE_CHINESE,           // 中语
    COMMON_TONE_TYPE_GERMAN,            // 德语
    COMMON_TONE_TYPE_JAPANESE,          // 日语
} common_tone_type_e;

// 结构体区域
/****************************************************************************/
typedef struct
{
    uint8_t buffer[RECEIVE_QUEUE_SIZE]; // 环形队列缓冲区
    uint16_t head;                      // 队列头索引
    uint16_t tail;                      // 队列尾索引
    uint16_t size;                      // 当前队列中的数据量
} common_receive_queue_t;

typedef struct
{
    uint8_t sof;                       // 1字节 起始头: 0xFF
    uint8_t version;                   // 1字节 协议版本: 0x04
    uint8_t flags;                     // 1字节 标志: 0x00
    uint8_t len;                       // 1字节 PAYLOAD的长度
    uint16_t vendor_id;                // 2字节 厂商ID: 0x000A
    ux_app_event_id_t command;                  // 2字节 功能指令
    uint8_t payload[PAYLOAD_MAX_SIZE]; // 可选的参数
    uint16_t payload_len;              // 内部使用, 记录实际的payload长度
} common_packet_format;

typedef struct
{
    uint8_t sof;          // 1字节 起始头: 0xFF
    uint8_t version;      // 1字节 协议版本: 0x04
    uint8_t flags;        // 1字节 标志: 0x00
    uint8_t len;          // 1字节 PAYLOAD的长度
    uint16_t vendor_id;   // 2字节 厂商ID: 0x000A
    ux_app_event_id_t command;     // 2字节 功能指令
    uint8_t payload[128];  // 精简的payload缓冲区
    uint16_t payload_len; // 内部使用, 记录实际的payload长度
} slim_common_packet_format_t;

// 构建response packet
typedef void (*build_func_handle_t)(bt_bdaddr_t remote, common_packet_format *receive_packet, ux_app_module_data_t *ux_app_module_data);
typedef struct
{
    build_func_handle_t build_func_handle;
    ux_app_event_id_t event_id;
} ux_app_common_build_func_handle_t;

// 解析packet payload
typedef bool (*parse_payload_func_t)(uint8_t *payload, uint16_t payload_len, cmd_params *params);
typedef struct
{
    parse_payload_func_t parse_payload_func;
    ux_app_event_id_t command;
} ux_app_parse_payload_func_handle_t;

typedef struct
{
    WearSdkKeyOperation wear_operation;
    common_key_operation_e key_operation;
} common_operation_map_entry_t;

typedef struct
{
    EQ_MODE_E audio_eq_mode;
    common_eq_mode_e common_eq_mode;
} common_eq_mode_map_entry_t;

// 双向转换表用于 协议层与功能层之间的枚举值转换
typedef struct
{
    int src_value;
    int dst_value;
} ux_app_payload_table_value_t;

typedef struct
{
    const void *map_table;
    size_t table_size;
    const char *table_name;
    size_t entry_size;
} ux_app_payload_map_table_t;

typedef struct
{
    common_key_event_enum_e common_key_event;
    user_key_ear_type ear;     
    key_event gesture;
} common_ear_gesture_map_entry_t;

extern const ux_app_payload_map_table_t g_payload_map_table_groups[];
extern const size_t g_payload_map_table_count;

// 函数原型区域
/****************************************************************************/
void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_left_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_right_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_firmware_transfer_progress(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_paired_list(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_set_device_connect_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_device_mac(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_pumpwater_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_find_left_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_find_right_earbuds(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_dynamic_eq_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_tone_language(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);

bool ux_app_common_notify_battery_level(void);
bool ux_app_common_notify_left_battery_level(void);
bool ux_app_common_notify_right_battery_level(void);
bool ux_app_common_notify_box_battery_level(void);
bool ux_app_common_notify_anc_mode(void);
bool ux_app_common_notify_dynamic_eq(void);
bool ux_app_common_notify_spatial_sound(void);
bool ux_app_common_notify_eq_mode(void);
bool ux_app_common_notify_dynamic_sound(void);
bool ux_app_common_notify_paired_list(void);
bool ux_app_common_notify_pumpwater(void);
bool ux_app_common_notify_find_earbuds(uint8_t ear_side);
bool ux_app_common_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success);
bool ux_app_common_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success);
void ux_app_common_notify_ota_failed(void);
void ux_app_common_notify_ota_transfer_finish(bool success);
bool ux_app_common_notify_send_firmware_size_version(void);
bool ux_app_common_notify_multipoint_switch(void);
bool ux_app_common_notify_device_mac(void);
bool ux_app_common_notify_low_latency_switch(void);
bool ux_app_common_notify_ldac_switch(void);
bool ux_app_common_notify_button(key_event gesture);
bool ux_app_common_notify_factory_reset(void);
bool ux_app_common_notify_bt_state(bool is_connected);
bool ux_app_common_notify_wear_check_switch(void);
bool ux_app_common_notify_battery_saver_mode(void);
bool ux_app_common_notify_tone_language(void);

void ux_app_common_ota_transfer_fail(void);
void ux_app_common_ota_retransmit_timeout(void);
void ux_app_common_ota_timeout_handler(void);
void ux_app_common_ota_reset_all_env(void);

void ux_app_common_queue_clear(void);
void ux_app_common_ota_data_recv(uint8_t *buf, uint16_t len);

void ux_app_common_init_validator(void);
void ux_app_common_deinit_validator(void);

const char *ux_app_parse_payload_convert_common_eq_mode_to_string(common_eq_mode_e eq_mode);
const char *ux_app_parse_payload_convert_audio_eq_mode_to_string(EQ_MODE_E eq_mode);

int ux_app_parse_payload_convert_from_payload_to_module_by_table(int src_value, int default_value, const char* table_name);
int ux_app_parse_payload_convert_from_module_to_payload_by_table(int dst_value, int default_value, const char* table_name);

common_key_event_enum_e ux_app_parse_payload_convert_ear_key_event_to_common_key_event(user_key_ear_type ear, key_event gesture);
bool ux_app_parse_payload_convert_common_key_event_to_ear_key_event(common_key_event_enum_e common_event,user_key_ear_type* ear,key_event* gesture);

// 外部变量区域
/****************************************************************************/
extern const ux_app_common_build_func_handle_t ux_app_common_build_func_handle[];
extern const size_t ux_app_common_build_func_handle_size;
extern ux_app_parse_payload_func_handle_t ux_app_parse_payload_func_handle[];
extern const size_t ux_app_parse_payload_func_handle_size;
extern common_operation_map_entry_t common_operation_map_entry[];
extern const size_t ux_app_parse_payload_key_operation_map_size;
extern common_eq_mode_map_entry_t common_eq_mode_map_entry[];
extern const size_t ux_app_parse_payload_eq_mode_map_size;
extern common_ear_gesture_map_entry_t common_ear_gesture_map_entry[];
extern const size_t ux_app_parse_payload_ear_gesture_map_size;
extern ux_app_paired_list_t g_paired_list;

#endif //__UX_APP_COMMON_PUBLIC_H__