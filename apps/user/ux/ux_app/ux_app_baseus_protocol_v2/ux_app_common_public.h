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

// 宏区域
/****************************************************************************/
#define PAYLOAD_MAX_SIZE (OTA_BUFFER_SIZE_MAX + 11) // 最大的payload大小512+11包头crc等
#define PAYLOAD_MIN_SIZE 256                        // 最小payload大小 用于空间压缩
#define RECEIVE_QUEUE_SIZE 2048                     // 接收队列大小 足够容纳多个包
#define TEST_RETRANSMIT 0                           // 用于测试重传 默认关闭
#define BLOCK_LEN_MAX 128
#define OTA_BUFFER_SIZE_MAX 512 // ota包raw_data大小
#define MAX_EQ_BANDS 14         // 倍思协议定义最多14个频点
#define MAX_BLOCK_COUNT 12

#define BASEUS_HEADER_1 0x78
#define BASEUS_HEADER_2 0x9C
#define FEATURE_VALUE 0x02 // 特征值
#define FUNC_CODE_GET 0x01
#define FUNC_CODE_SET 0x03
#define FUNC_CODE_OTA 0x1B

#define OTA_TRANSMIT_TIMEOUT 6000   // ota传输超时时间
#define OTA_RETRANSMIT_TIMEOUT 3000 // ota重传超时时间
#define OTA_MIN_BATTERY_LEVEL 20    // ota升级最低电量要求

#define PAYLOAD_MAP_TABLE_EAR_COLOR "ear_color"

// 枚举区域
/****************************************************************************/
typedef enum
{
    //------------------- 电量相关 -------------------
    GET_BATTERY_LEVEL_EVENT = 0X02,       // 获取设备电量
    GET_LEFT_BATTERY_LEVEL_EVENT = 0XF1,  // 获取左耳电量 no use
    GET_RIGHT_BATTERY_LEVEL_EVENT = 0XF1, // 获取右耳电量 no use
    GET_BOX_BATTERY_LEVEL_EVENT = 0X27,   // 获取充电盒电量

    //------------------- 音频功能相关 -------------------
    // EQ设置
    GET_EQ_MODE_EVENT = 0X30, // 获取当前EQ模式 ////
    SET_EQ_MODE_EVENT = 0X31, // 设置EQ模式 ////
#ifdef A2DP_LDAC_ON

    // 音频编码
    GET_LDAC_SWITCH_EVENT = 0X74, // 获取LDAC开关状态
    SET_LDAC_SWITCH_EVENT = 0X75, // 设置LDAC开关状态
#endif

    // 音效增强
    GET_BASS_BOOST_SWITCH_EVENT = 0X53, // 获取低音增强开关状态
    SET_BASS_BOOST_SWITCH_EVENT = 0X54, // 设置低音增强开关状态
    GET_SPATIAL_SOUND_EVENT = 0X42,     // 获取空间音效
    SET_SPATIAL_SOUND_EVENT = 0X43,     // 设置空间音效
    SET_DOLBY_SUPPORT_EVENT = 0X5E,     // 手机是否支持 Dolby音效
    SWITCH_SPATIAL_SOUND_EVENT = 0XF1,  // 切换空间音效模式 no use

    GET_DYNAMIC_SOUND_EVENT = 0X91, // 获取动态音效状态
    SET_DYNAMIC_SOUND_EVENT = 0X92, // 设置动态音效状态

    // 听力保护
    GET_HEARING_PROTECTION_EVENT = 0X93, // 获取听力保护状态
    SET_HEARING_PROTECTION_EVENT = 0X94, // 设置听力保护状态

    //自适应开关
    GET_ADAPTIVE_SWITCH_EVENT = 0X3F, // 获取自适应开关状态
    SET_ADAPTIVE_SWITCH_EVENT = 0X4A, // 设置自适应开关状态

    //通话人生增强
     GET_CALL_SWITCH_EVENT = 0X4B, // 获取通话人生增强
     SET_CALL_SWITCH_EVENT = 0X4C, // 设置通话人生增强

    //------------------- 降噪功能 -------------------
    GET_ANC_MODE_EVENT = 0X33,          // 获取ANC模式
    SET_ANC_MODE_EVENT = 0X34,          // 设置ANC模式
    GET_WIND_NOISE_SWITCH_EVENT = 0X51, // 获取抗风噪开关状态
    SET_WIND_NOISE_SWITCH_EVENT = 0X52, // 设置抗风噪开关状态

    //------------------- 设备功能配置 -------------------
    GET_BUTTON_EVENT = 0X21,                // 获取按键事件
    SET_BUTTON_EVENT = 0X22,                // 设置按键事件
    SET_RESET_BUTTONS_EVENT = 0XF1,         // 重置按键事件，no use
    GET_DISABLE_TOUCH_SWITCH_EVENT = 0XF1,  // 获取[禁用全部触摸功能]开关状态,no use
    SET_DISABLE_TOUCH_SWITCH_EVENT = 0XF1,  // 设置[禁用全部触摸功能]开关状态,no use
    GET_FACTORY_RESET_SUPPORT_EVENT = 0X36, // 查询耳机是否支持"恢复出厂设置"功能
    SET_FACTORY_RESET_EVENT = 0X37,         // 恢复出厂设置
    GET_LOW_LATENCY_SWITCH_EVENT = 0X23,    // 获取低延时开关状态
    SET_LOW_LATENCY_SWITCH_EVENT = 0X24,    // 设置低延时开关状态
    SET_FIND_EARBUDS_EVENT = 0X10,          // 设置查找耳机
    GET_BATTERY_SAVER_MODE_EVENT = 0X6C,    // 获取续航增强模式
    SET_BATTERY_SAVER_MODE_EVENT = 0X6D,    // 设置续航增强模式

    GET_FIND_LEFT_EARBUDS_EVENT = 0XF1,  // 获取左耳机响铃状态，no use
    SET_FIND_LEFT_EARBUDS_EVENT = 0XF1,  // 设置左耳机响铃开关，no use
    GET_FIND_RIGHT_EARBUDS_EVENT = 0XF1, // 获取右耳机响铃状态，no use
    SET_FIND_RIGHT_EARBUDS_EVENT = 0XF1, // 设置右耳机响铃开关，no use

    GET_MULTIPOINT_SWITCH_EVENT = 0X96,      // 获取双连接开关状态
    SET_MULTIPOINT_SWITCH_EVENT = 0X97,      // 设置双连接开关状态
    GET_DEVICE_CONNECTED_COUNT_EVENT = 0X3B, // 查询耳机已连接设备数量
    SET_PAIRING_MODE_EVENT = 0X3C,           // 设置耳机进入配对状态
    SET_DEVICE_CONNECT_STATE_EVENT = 0X3D,   // 设置耳机与经典蓝牙连接的状态
    GET_PAIRED_LIST_EVENT = 0X3E,            // 获取连接列表数据

    SET_RESTART_EVENT = 0XF1,           // 设置重启,no use
    GET_WEAR_CHECK_SWITCH_EVENT = 0X25, // 获取入耳检测开关状态
    SET_WEAR_CHECK_SWITCH_EVENT = 0X26, // 设置入耳检测开关
    GET_PUMPWATER_SWITCH_EVENT = 0XF1,  // 获取排水提示音开关状态,no use
    SET_PUMPWATER_SWITCH_EVENT = 0XF1,  // 设置排水提示音开关状态,no use
    GET_TONE_LANGUAGE_EVENT = 0XF1,     // 获取提示音语言,no use
    SET_TONE_LANGUAGE_EVENT = 0XF1,     // 设置提示音语言,no use
    GET_TONE_LEVEL_EVENT = 0XF1,        // 获取提示音音量大小,no use
    SET_TONE_LEVEL_EVENT = 0XF1,        // 设置提示音音量大小,no use

    //------------------- 助眠功能 -------------------
    GET_SLEEP_MODE_EVENT = 0X78, // 获取助眠模式
    SET_SLEEP_MODE_EVENT = 0X79, // 设置助眠模式

    //------------------- OTA升级 -------------------
    SEND_FIRMWARE_SIZE_VERSION_EVENT = 0X1A, // 发固件大小和版本号
    FIRMWARE_TRANSFER_PROGRESS_EVENT = 0X1B, // 固件数据传输
    FIRMWARE_TRANSFER_FINISH_EVENT = 0X1C,   // 固件传输完成

    //------------------- 基础设备信息 -------------------
    GET_DEVICE_MAC_EVENT = 0X12,      // 获取耳机地址
    GET_DEVICE_VERSION_EVENT = 0X19,  // 获取耳机版本号
    GET_BT_STATE_EVENT = 0X80,        // 获取经典蓝牙状态
    GET_ALL_FEATURES_EVENT = 0XFF,    // 查询耳机支持的所有功能
    GET_DEVICE_COLOR_ID_EVENT = 0X3A, // 获取耳机颜色
} common_event_id_e;

typedef enum
{
    KEY_OPERATION_NONE = 0,         // 无功能
    KEY_OPERATION_PLAY_PAUSE,       // 播放/暂停
    KEY_OPERATION_PREVIOUS_TRACK,   // 上一曲
    KEY_OPERATION_NEXT_TRACK,       // 下一曲
    KEY_OPERATION_VOICE_ASSISTANT,  // 激活语音助手
    KEY_OPERATION_LOW_LATENCY,      // 普通模式/低延时模式切换
    KEY_OPERATION_AMBIENT_SOUND,    // 环境音
    KEY_OPERATION_SURROUND_SOUND,   // 全景声
    KEY_OPERATION_GAME_EFFECT,      // 游戏音效
    KEY_OPERATION_FAST_MODE,        // 极速模式
    KEY_OPERATION_LIGHT_EFFECT,     // 灯效切换
    KEY_OPERATION_VOLUME_UP,        // 增大音量
    KEY_OPERATION_VOLUME_DOWN,      // 降低音量
    KEY_OPERATION_BASS_BOOST,       // 低音增强
    KEY_OPERATION_SLEEP_MODE,       // 助眠模式
    KEY_OPERATION_ONE_CLICK_LISTEN, // 小雅键（一键唤听）
    KEY_OPERATION_DYNAMIC_SOUND,    // 动态音效
    KEY_OPERATION_WAKE_UP_AI,       // 唤醒AI对话
} common_key_operation_e;

typedef enum
{
    COMMON_RET_CODE_NORMAL_FAIL = 0X00,        // 普通失败
    COMMON_RET_CODE_SUCCESS = 0X01,            // 成功
    COMMON_RET_CODE_LHDC_FAIL = 0X0A,          // 因为LHDC导致失败
    COMMON_RET_CODE_LDAC_FAIL = 0X0B,          // 因为LDAC导致失败
    COMMON_RET_CODE_MONO_FAIL = 0X0C,          // 单耳连接导致失败
    COMMON_RET_CODE_CALL_FAIL = 0X0D,          // 手机通话中导致失败
    COMMON_RET_CODE_SPATIAL_SOUND_FAIL = 0X0E, // 与空间音频功能失败
    COMMON_RET_CODE_BASS_BOOST_FAIL = 0X0F,    // 与低音增强功能冲突
    COMMON_RET_CODE_LOW_LATENCY_FAIL = 0X10,   // 与低延迟功能冲突
    COMMON_RET_CODE_MULTIPOINT_FAIL = 0X11,    // 与双设备直连功能冲突
    COMMON_RET_CODE_MUSIC_FAIL = 0X12,         // 因为正在播放音乐导致的失败
} common_ret_code;

typedef enum
{
    COMMON_DYNAMIC_SOUND_NORMAL = 0x00,     // 正常模式
    COMMON_DYNAMIC_SOUND_BASS_BOOST = 0x01, // 低音增强
    COMMON_DYNAMIC_SOUND_DYNAMICEQ = 0x02,  // 动态均衡
} common_dynamic_sound_mode_e;

typedef enum
{
    COMMON_SPATIAL_SOUND_NORMAL = 0x00,        // 正常模式
    COMMON_SPATIAL_SOUND_MUSIC = 0x01,         // 音乐模式
    COMMON_SPATIAL_SOUND_CINEMA = 0x02,        // 影院模式
    COMMON_SPATIAL_SOUND_GAME = 0x03,          // 游戏模式
    COMMON_SPATIAL_SOUND_FIXED = 0x04,         // 固定模式
    COMMON_SPATIAL_SOUND_HEAD_TRACKING = 0x05, // 头部追踪模式
    COMMON_SPATIAL_SOUND_DOLBY = 0x06          // 杜比音效模式
} common_spatial_sound_mode_e;

typedef enum
{
    COMMON_EQ_MODE_DEFAULT = 0,            // 默认 / 正常/ 倍思经典 / Bose模式
    COMMON_EQ_MODE_BASS_BOOST = 1,         // 超重低音 / 电竞 / 人声模式 / 澎湃低音
    COMMON_EQ_MODE_CINEMA = 2,             // 影院音效 / 环绕空间 / 户外模式
    COMMON_EQ_MODE_HIFI = 3,               // HIFI现场 / 重低音
    COMMON_EQ_MODE_CLEAR_VOICE = 4,        // 清澈人声
    COMMON_EQ_MODE_DJ = 5,                 // DJ音效
    COMMON_EQ_MODE_POP = 6,                // 流行
    COMMON_EQ_MODE_JAZZ = 7,               // 爵士
    COMMON_EQ_MODE_CLASSICAL = 8,          // 古典
    COMMON_EQ_MODE_TREBLE_BOOST = 9,       // 高音增强
    COMMON_EQ_MODE_ORIGINAL = 10,          // 原声
    COMMON_EQ_MODE_ROCK = 11,              // 摇滚经典
    COMMON_EQ_MODE_VOCAL_BOOST = 12,       // 人声增强
    COMMON_EQ_MODE_SOUND_BY_BOSE = 13,     // Sound by bose
    COMMON_EQ_MODE_BASS_REDUCE = 14,       // 低频减弱
    COMMON_EQ_MODE_TREBLE_REDUCE = 15,     // 高音减弱
    COMMON_EQ_MODE_IMMERSIVE_PODCAST = 16, // 沉浸播客
    COMMON_EQ_MODE_LATIN_DANCE = 17,       // 拉丁舞曲
    COMMON_EQ_MODE_HIPHOP_RHYTHM = 18,     // 嘻哈律动
    COMMON_EQ_MODE_DYNAMIC_EDM = 19,       // 动感电音
    COMMON_EQ_MODE_BALANCED = 20,          // 三频均衡
    COMMON_EQ_MODE_BLUES = 21,             // 蓝调魅音
    COMMON_EQ_MODE_PSYCHEDELIC_EDM = 22,   // 迷幻电音
    COMMON_EQ_MODE_PANORAMIC = 23,         // 震撼全景
    COMMON_EQ_MODE_CHINESE_STYLE = 24,     // 婉约古风
    COMMON_EQ_MODE_CHURCH_REVERB = 25,     // 教堂混响
    COMMON_EQ_MODE_FOLK = 26,              // 民谣音效
    COMMON_EQ_MODE_VINTAGE_VINYL = 27,     // 怀旧黑胶
    COMMON_EQ_MODE_PIANO = 28,             // 钢琴悦动
    COMMON_EQ_MODE_RETRO_PHONOGRAPH = 29,  // 复古留声
    COMMON_EQ_MODE_CUSTOM = 101,           // 自定义
    COMMON_EQ_MODE_INVAILD = 0xFF          // 未开启EQ
} common_eq_mode_e;

// 耳机颜色
typedef enum
{
    COMMON_EAR_COLOR_INVALID = 0,            // 无效
    COMMON_EAR_COLOR_BLACK = 1,              // 黑色
    COMMON_EAR_COLOR_WHITE = 2,              // 白色
    COMMON_EAR_COLOR_GRAY = 3,               // 灰色
    COMMON_EAR_COLOR_BLUE = 4,               // 蓝色
    COMMON_EAR_COLOR_PINK = 5,               // 粉色
    COMMON_EAR_COLOR_GREEN = 6,              // 绿色
    COMMON_EAR_COLOR_PURPLE = 7,             // 紫色
    COMMON_EAR_COLOR_RED = 8,                // 红色
    COMMON_EAR_COLOR_GOLD = 9,               // 金色
    COMMON_EAR_COLOR_SILVER = 10,            // 银色
    COMMON_EAR_COLOR_GRADIENT = 11           // 渐变色
} common_ear_color_enum_t;

typedef enum
{
    COMMON_KEY_GESTURE_DOUBLE_CLICK = 0, // 双击
    COMMON_KEY_GESTURE_TRIPLE_CLICK,     // 三击
    COMMON_KEY_GESTURE_LONG_PRESS,       // 长按
    COMMON_KEY_GESTURE_SINGLE_CLICK,     // 单击
} common_key_gesture_e;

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
    uint8_t block_len;            // L: 块长度 包括target和value
    ux_app_event_id_t target;               // T: 即命令ID
    uint8_t value[BLOCK_LEN_MAX]; // V: 数据
    uint8_t value_len;            // 数据长度 = block_len - 1
} common_block_t;

typedef struct
{
    uint8_t header[2];                           // 0x79, 0x8C
    uint16_t total_len;                          // 大端，协议中的数据总长度
    uint8_t feature;                             // 特征 第1个bit：0：数据块不加密，1：数据块加密  第2-5个bit：协议版本（当前版本定为1）
    uint8_t func_code;                           // 功能码 app读或者耳机主动上报R:0x01 写数据W:0x03 ota升级W:0x1B
    uint8_t block_count;                         // 实际块数量
    common_block_t blocks[MAX_BLOCK_COUNT];      // 支持最多10个块
    uint8_t ota_buffer[OTA_BUFFER_SIZE_MAX + 3]; // ota数据包缓存 + 3字节 is_left_side  packet_num_h packet_num_l 此处大小设置错误会导致数据被覆盖 3字节在payload解析使用
    uint16_t ota_buffer_len;                     // ota数据包缓存长度
} common_packet_format;

typedef void (*build_func_handle_t)(bt_bdaddr_t remote, common_packet_format *receive_packet, ux_app_module_data_t *ux_app_module_data);
typedef struct
{
    build_func_handle_t build_func_handle;
    ux_app_event_id_t event_id;
} ux_app_common_build_func_handle_t;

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

typedef struct
{
    const void *map_table;
    size_t table_size;
    const char *table_name;
    size_t entry_size;
} ux_app_payload_map_table_t;

// 双向转换表用于 协议层与功能层之间的枚举值转换
typedef struct
{
    int src_value;
    int dst_value;
} ux_app_payload_table_value_t;
// 函数原型区域
/****************************************************************************/
void ux_app_common_parse_packet(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length);

void ux_app_common_build_get_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_box_battery_level(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_anc_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_firmware_transfer_progress(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_spatial_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_eq_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_dynamic_sound(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_paired_list(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_set_device_connect_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_multipoint_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_device_mac(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_low_latency_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_ldac_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_button(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_set_factory_reset(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_bt_state(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_wear_check_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_firmware_transfer_finish(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_battery_saver_mode(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_send_firmware_size_version(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_adaptive_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);
void ux_app_common_build_get_call_switch(bt_bdaddr_t remote, common_packet_format *pkt, ux_app_module_data_t *ux_app_module_data);

bool ux_app_common_notify_battery_level(void);
bool ux_app_common_notify_left_battery_level(void);
bool ux_app_common_notify_right_battery_level(void);
bool ux_app_common_notify_box_battery_level(void);
bool ux_app_common_notify_anc_mode(void);
bool ux_app_common_notify_spatial_sound(void);
bool ux_app_common_notify_eq_mode(void);
bool ux_app_common_notify_dynamic_sound(void);
bool ux_app_common_notify_paired_list(void);
bool ux_app_common_notify_device_connected_state(bt_bdaddr_t *addr, bool is_success);
bool ux_app_common_notify_device_disconnected_state(bt_bdaddr_t *addr, bool is_success);
bool ux_app_common_notify_multipoint_switch(void);
bool ux_app_common_notify_device_mac(void);
void ux_app_common_notify_ota_failed(void);
void ux_app_common_notify_ota_transfer_finish(bool success);
bool ux_app_common_notify_send_firmware_size_version(void);
bool ux_app_common_notify_low_latency_switch(void);
bool ux_app_common_notify_ldac_switch(void);
bool ux_app_common_notify_button(key_event gesture);
bool ux_app_common_notify_factory_reset(void);
bool ux_app_common_notify_bt_state(bool is_connected);
bool ux_app_common_notify_wear_check_switch(void);
bool ux_app_common_notify_battery_saver_mode(void);
bool ux_app_common_notify_adaptive_switch(void);
bool ux_app_common_notify_call_switch(void);

void ux_app_common_ota_transfer_fail(void);
void ux_app_common_ota_retransmit_timeout(void);
void ux_app_common_ota_timeout_handler(void);

void ux_app_common_queue_clear(void);
void ux_app_common_ota_data_recv(uint8_t *buf, uint16_t len);
void ux_app_common_ota_reset_all_env(void);
void ux_app_common_init_validator(void);
void ux_app_common_deinit_validator(void);

const char *ux_app_parse_payload_convert_common_eq_mode_to_string(common_eq_mode_e eq_mode);
const char *ux_app_parse_payload_convert_audio_eq_mode_to_string(EQ_MODE_E eq_mode);

int ux_app_parse_payload_convert_from_payload_to_module_by_table(int src_value, int default_value, const char *table_name);
int ux_app_parse_payload_convert_from_module_to_payload_by_table(int dst_value, int default_value, const char *table_name);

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

#endif //__UX_APP_COMMON_PUBLIC_H__