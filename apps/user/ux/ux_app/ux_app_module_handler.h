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
/*file: ux_app_module_handler.h*/
/*brief: 功能层被业务层调用,业务层在此拿数据后返回业务层进行协议组包,不能直接被通信层调用*/

#ifndef __UX_APP_MODULE_HANDLER_H__
#define __UX_APP_MODULE_HANDLER_H__

#include "bluetooth_bt_api.h"
#include "app_user.h"

#ifdef __cplusplus
extern "C" {
#endif

// 宏区域
/****************************************************************************/
#define MAX_DATA_SIZE (350)
#define OTA_BUFFER_SIZE_MAX 512 // ota包raw_data大小
#define DYNAMIC_LEVEL_DEFAULT (0x06)
#define DEVICE_CONNECT_TIMEOUT 12000 // 连接/断连超时时间 12秒

#define MODULE_MAP_TABLE_SPATIAL_SOUND "spatial_sound"
#define MODULE_MAP_TABLE_EAR_COLOR "ear_color"
#define MODULE_MAP_TABLE_OPERATION "operation"

#define MAX_GESTURE_PER_EAR (9) //按键事件数量 

#define MAX_CUSTOME_EQ (20) //自定义eq最大频点数

#if defined(__SOUNDPEATS_APP_PROTOCOL__) || defined(__NOTHING_APP_PROTOCOL__)
typedef uint16_t ux_app_event_id_t; // 16位command id
#elif defined(__BASEUS_APP_PROTOCOL__) || defined(__BASEUS_APP_PROTOCOL_V2__)
typedef uint8_t ux_app_event_id_t; // 8位command id
#else
typedef uint8_t ux_app_event_id_t; // 默认8位command id
#endif

// 枚举区域
/****************************************************************************/
typedef enum module_validate_result
{
    VALIDATE_PASS = 0,
    VALIDATE_FAIL_IN_CALL,
    VALIDATE_FAIL_IN_MUSIC,
    VALIDATE_FAIL_TWS_NOT_CONNECTED,
    VALIDATE_FAIL_LOW_BATTERY,
    VALIDATE_FAIL_LDAC_IS_ON,
    VALIDATE_FAIL_OTHER
} module_validate_result_e;

typedef enum ux_app_noise_type
{
    UX_APP_NOISE_ERR,
    UX_APP_NOISE_STRONG, // 降噪模式:强降噪水平
    UX_APP_NOISE_NORMAL, // 降噪模式:中降噪水平
    UX_APP_NOISE_WEAK,   // 降噪模式:弱降噪水平
    UX_APP_NOISE_ADAPT,  // 降噪模式:自适应降噪
    UX_APP_NOISE_OFF,    // 关闭模式
    UX_APP_NOISE_RESERVED,
    UX_APP_NOISE_THROUGH, // 通透模式
    UX_APP_NOISE_MAX,
} ux_app_noise_type_e;

typedef enum ux_app_spatial_sound_mode
{
    UX_APP_SPATIAL_SOUND_NORMAL = 0x00,        // 正常模式
    UX_APP_SPATIAL_SOUND_MUSIC = 0x01,         // 音乐模式
    UX_APP_SPATIAL_SOUND_CINEMA = 0x02,        // 影院模式
    UX_APP_SPATIAL_SOUND_GAME = 0x03,          // 游戏模式
    UX_APP_SPATIAL_SOUND_FIXED = 0x04,         // 固定模式
    UX_APP_SPATIAL_SOUND_HEAD_TRACKING = 0x05, // 头部追踪模式
    UX_APP_SPATIAL_SOUND_MAX,
} ux_app_spatial_sound_mode_e;

typedef enum ux_app_device_type
{
    UX_APP_DEVICE_WATCH = 0x01,          // 手表
    UX_APP_DEVICE_LEFT_EAR = 0x02,       // 左耳
    UX_APP_DEVICE_RIGHT_EAR = 0x03,      // 右耳
    UX_APP_DEVICE_CAHRGER_BOX = 0x04,    // 充电盒
    UX_APP_DEVICE_TWS_EARBUDS = 0x05,    // TWS耳机
    UX_APP_DEVICE_STEREO_EARBUDS = 0x06, // 立体声耳机
    UX_APP_DEVICE_SPEAKER = 0x07,        // 扬声器
} ux_app_device_type_e;

typedef enum ux_app_button
{
    UX_APP_BUTTON_MFB = 0x01,          // 功能键
    UX_APP_BUTTON_VOLUME_UP = 0x02,    // 音量+键
    UX_APP_BUTTON_VOLUME_DOWN = 0x03,  // 音量-键
    UX_APP_BUTTON_ANC = 0x04,          // ANC键
    UX_APP_BUTTON_SWIPE_UP = 0x05,     // 上滑动键
    UX_APP_BUTTON_SWIPE_DOWN = 0x06,   // 下滑动键
    UX_APP_BUTTON_VOICE_WAKEUP = 0x07, // 语音唤醒键
    UX_APP_BUTTON_ROTATE = 0x08,       // 旋钮键
    UX_APP_BUTTON_CALL_CUSTOM = 0x09,  // 通话自定义键
    UX_APP_BUTTON_MAGIC = 0x0A         // Magic键
} ux_app_button_e;

typedef enum ux_app_ear_side
{
    UX_APP_EAR_SIDE_LEFT = 0x00,  // 左耳
    UX_APP_EAR_SIDE_RIGHT = 0x01, // 右耳
    UX_APP_EAR_SIDE_BOTH = 0x02,  // 双耳
} ux_app_ear_side_e;

// OTA状态码
typedef enum
{
    OTA_STATUS_BEGIN,

    OTA_STATUS_START_SUCCESS, // OTA启动成功
    OTA_STATUS_START_FAILED,  // OTA启动失败

    OTA_STATUS_DATA_PROCESS_FAILED,  // 数据处理失败
    OTA_STATUS_DATA_PROCESS_SUCCESS, // 数据处理成功

    OTA_STATUS_VERIFY_FAILED,  // 验证失败
    OTA_STATUS_VERIFY_SUCCESS, // 验证成功

    OTA_STATUS_APPLY_FAILED,  // 应用固件失败
    OTA_STATUS_APPLY_SUCCESS, // 应用固件成功

    OTA_STATUS_TIMEOUT,         // OTA超时
    OTA_STATUS_BUSY,            // 耳机忙(通话/音乐播放)
    OTA_STATUS_LOW_BATTERY,     // 电量低
    OTA_STATUS_PACKET_DISORDER, // 包序号乱序

    OTA_STATUS_WAITING_SLAVE_VERIFY, // 主耳等待从耳校验
    OTA_STATUS_WAITING_SLAVE_APPLY,  // 主耳等待从耳应用

    OTA_STATUS_END,
} ux_app_ota_status_e;

typedef enum
{
    UX_APP_STATETYPE_IN_PROGRESS = 0x01, // 进行中
    UX_APP_STATETYPE_SUCCESS = 0x02,     // 成功
    UX_APP_STATETYPE_FAILED = 0x03,      // 失败
} ux_app_state_type_e;

typedef enum
{
    UX_APP_DEVICE_TYPE_DEFAULT = 0x00,
    UX_APP_DEVICE_TYPE_PHONE = 0x01,
    UX_APP_DEVICE_TYPE_IPAD = 0x02,
} ux_app_device_type_enum_e;

// 设备连接状态
typedef enum
{
    UX_APP_DEVICE_CONNECT = 0x01,    // 连接蓝牙
    UX_APP_DEVICE_DISCONNECT = 0x02, // 断开蓝牙
    UX_APP_DEVICE_DELETE = 0x03,     // 删除单个蓝牙
    UX_APP_DEVICE_DELETE_ALL = 0x04, // 删除全部蓝牙
} ux_app_device_connect_enum_e;

// 耳机颜色
typedef enum
{
    UX_APP_EAR_COLOR_INVALID = 0,               // 无效
    UX_APP_EAR_COLOR_BLACK = 1,                 // 黑色
    UX_APP_EAR_COLOR_WHITE = 2,                 // 白色
    UX_APP_EAR_COLOR_GRAY = 3,                  // 灰色
    UX_APP_EAR_COLOR_BLUE = 4,                  // 蓝色
    UX_APP_EAR_COLOR_PINK = 5,                  // 粉色
    UX_APP_EAR_COLOR_GREEN = 6,                 // 绿色
    UX_APP_EAR_COLOR_PURPLE = 7,                // 紫色
    UX_APP_EAR_COLOR_RED = 8,                   // 红色
    UX_APP_EAR_COLOR_GOLD = 9,                  // 金色
    UX_APP_EAR_COLOR_SILVER = 10,               // 银色
    UX_APP_EAR_COLOR_GRADIENT = 11,             // 渐变色
    UX_APP_EAR_COLOR_TRANSPARENT_GRAY = 12,     // 透明灰色
    UX_APP_EAR_COLOR_TRANSLUCENT_WHITE = 13,    // 透白色
} ux_app_ear_color_enum_e;

//功能操作
typedef enum
{
    UX_APP_OPERATION_NONE = 0,             // 无功能
    UX_APP_OPERATION_VOLUME_UP,            // 增大音量
    UX_APP_OPERATION_VOLUME_DOWN,          // 降低音量
    UX_APP_OPERATION_PLAY_PAUSE,           // 播放/暂停
    UX_APP_OPERATION_LOW_LATENCY,          // 普通模式/低延时模式切换
    UX_APP_OPERATION_PREVIOUS_TRACK,       // 上一曲
    UX_APP_OPERATION_NEXT_TRACK,           // 下一曲
    UX_APP_OPERATION_OFF_NOISE_REDUCTION,  // 降噪切换(关闭-降噪) 
    UX_APP_OPERATION_VOICE_ASSISTANT,      // 激活语音助手
    UX_APP_OPERATION_SURROUND_SOUND,       // 全景声
    UX_APP_OPERATION_AMBIENT_SOUND,        // 环境音
    UX_APP_OPERATION_GAME_EFFECT,          // 游戏音效
    UX_APP_OPERATION_FAST_MODE,            // 极速模式
    UX_APP_OPERATION_LIGHT_EFFECT,         // 灯效切换
    UX_APP_OPERATION_BASS_BOOST,           // 低音增强
    UX_APP_OPERATION_SLEEP_MODE,           // 助眠模式
    UX_APP_OPERATION_ONE_CLICK_LISTEN,     // 小雅键（一键唤听）
    UX_APP_OPERATION_DYNAMIC_SOUND,        // 动态音效
    UX_APP_OPERATION_WAKE_UP_AI,           // 唤醒AI对话
} ux_app_key_operation_enum_e;

// 提示音语种类型
typedef enum
{
    UX_APP_TONE_TYPE_ENGLISH = 0x00,  // 英语
    UX_APP_TONE_TYPE_JAPANESE = 0x01, // 日语
} ux_app_tone_type_e;

// 结构体区域
/****************************************************************************/
// 耳机版本号
typedef struct
{
    uint8_t version[4];         // 系统版本号
    uint8_t build_date[32];     // 编译日期
    uint8_t version_string[32]; // 备用
} ux_app_device_version_t;

// 地址信息
typedef struct
{
    uint8_t left_ear_mac[6];
    uint8_t right_ear_mac[6];
    bool is_right_side;
    bool is_bt_connected;
} ux_app_device_mac_t;

// 电量
typedef struct
{
    uint8_t left_ear_battery;
    uint8_t right_ear_battery;
    uint8_t box_battery;

    bool left_ear_charging;
    bool right_ear_charging;
    bool box_charging;

    bool left_ear_in_box;
    bool right_ear_in_box;
} ux_app_module_battery_level_t;

// ANC
typedef struct
{
    uint8_t noise_mode;  // 三个可选值 关闭模式/通透模式/降噪模式(强/中/弱/自适应)
    uint8_t noise_level; // 降噪模式的等级 强/中/弱/自适应降噪
    bool is_anc_mode_switch_success;
} ux_app_anc_mode_t;

// 恢复出厂设置
typedef struct
{
    bool is_support;
    bool is_reset_success;
} ux_app_factory_reset_t;

// 低延迟
typedef struct
{
    bool is_low_latency;
    bool is_low_latency_switch_success;
} ux_app_low_latency_switch_t;

// 查找耳机
typedef struct
{
    uint8_t ear_side; // see ux_app_ear_side_e
    bool is_start;
    bool is_set_success;
    bool is_left_start;
    bool is_right_start;
} ux_app_find_earbuds_t;

// 低音增强
typedef struct
{
    bool is_bass_boost;
    uint8_t bass_boost_level;
    bool is_bass_boost_switch_success;
} ux_app_bass_boost_switch_t;

// LDAC
typedef struct
{
    bool is_ldac;
    bool is_ldac_switch_success;
} ux_app_ldac_switch_t;

// 空间音频/杜比音效
typedef struct
{
    uint8_t spatial_sound_mode;
    bool is_enable;             // 是否启用空间音效
    bool is_switch_success;
} ux_app_spatial_sound_switch_t;

// 手机是否支持dolby
typedef struct
{
    bool is_dolby_support; // true: 支持 Dolby音效 false: 不支持 Dolby音效
    bool is_success;       // 设定成功
} ux_app_dolby_support_t;

// 动态音效
typedef struct
{
    uint8_t dynamic_sound_mode;
    bool is_switch_success;
} ux_app_dynamic_sound_switch_t;

// 听力保护
typedef struct
{
    bool is_hearing_protection;
    uint8_t level_state; // db分贝值  50~100
    bool is_switch_success;
} ux_app_hearing_protection_switch_t;

// 抗风噪
typedef struct
{
    bool is_wind_noise;
    bool is_switch_success;
} ux_app_wind_noise_switch_t;

// 助眠模式
typedef struct
{
    bool is_sleep_mode;
    uint8_t music_index;
    bool is_switch_success;
} ux_app_sleep_mode_t;

#if defined(__SOUNDPEATS_APP_PROTOCOL__) || defined(__NOTHING_APP_PROTOCOL__)
typedef struct
{
    uint8_t device_type; // ux_app_device_type_e
    uint8_t gesture;     // ux_key.h key_event
    uint8_t button;      // ux_app_button_e
    uint8_t operation;   // ux_key.h WearSdkKeyOperation
} ux_app_gesture_config_t;

//按键配置
typedef struct
{
    ux_app_gesture_config_t gesture_configs[MAX_GESTURE_PER_EAR]; // 每种手势的配置
    uint8_t gesture_count;                                        // 实际的手势数量
} ux_app_ear_config_t;

// 按键
typedef struct
{
    ux_app_ear_config_t ear_configs[2]; // 0:左耳 1:右耳
    uint8_t is_set_success;
    uint8_t is_reset;                   //是否是重置，这个决定设置按键时是否走双向转换表
} ux_app_custom_key_t;
#else
typedef struct
{
    uint8_t device_type; // ux_app_device_type_e
    uint8_t gesture;     // ux_key.h key_event
    uint8_t button;      // ux_app_button_e
    uint8_t operation;   // ux_key.h WearSdkKeyOperation
} ux_app_ear_config_t;

// 按键
typedef struct
{
    ux_app_ear_config_t ear_configs[2]; // 0:左耳 1:右耳
    bool is_set_success;
} ux_app_custom_key_t;
#endif


// 耳机颜色
typedef struct
{
    uint8_t color_id;
} ux_app_device_color_id_t;

/*
//EQ band参数
    uint8_t filter_type; // 1字节滤波器类型，PEAK（峰型滤波）、LOW_SHELF（低搁架）、HIGH_SHELF（高搁架）、LOW_PASS（低通）、HIGH_PASS（高通）
    float freq;          // 4字节中心频率 / 截止频率 (Hz)
    float gain;          // 4字节增益 (dB)，正值表示提升、负值表示衰减
    float Q_factor;      // 4字节 Q 值（带宽/品质因数） 常见是用浮点（如 0.7、1.0、1.4 等）或将其再乘以 10、100 后以整形存储。

// EQ配置
    uint8_t num_bands;                          // 实际启用的 EQ 段数，最大不超过 MAX_EQ_BANDS
    float master_gain;                          // 可选的总增益 (dB)，用于整体补偿 master_gain（total_gain) 没定义时可传0
    ux_app_eq_band_param_t bands[MAX_EQ_BANDS]; // 多段 EQ 参数数组
*/

// EQ 模式
typedef struct
{
    uint8_t rev_num;          //接收频点序号(从1开始)，表示本次接收的是第几条频点数据 503-11项目使用
    uint8_t last_rev_num;     //上次接收频点序号(从1开始)，表示上次次接收的是第几条频点数据 503-11项目使用
    uint8_t eq_mode; // user_audio.h EQ_MODE_E
    APP_IIR_CFG_CUSTOM_T eq_config;
    bool is_switch_success;
} ux_app_eq_mode_t;

// ota buffer
typedef struct
{
    uint8_t data[OTA_BUFFER_SIZE_MAX];
    uint16_t len;
} ux_app_ota_buffer_t;

// ota信息
typedef struct
{
    bool is_ota_transfer;     // 是否处于ota分包传输中
    bool is_transfer_success; // ota单包是否传输成功
    bool is_success;          // 用于回复app下发的ota相关命令如发送固件大小和版本号/固件传输完成
    bool is_need_resend;      // 是否需要重传
    bool is_left_side;        // 左右耳标识
    bool need_reply_app;      // 是否需要回复给App
    uint8_t ota_status;       // OTA状态
    uint8_t version_h;
    uint8_t version_l;
    uint8_t packet_num_h;            // 用于正常的收包成功
    uint8_t packet_num_l;            // 用于正常的收包成功
    uint32_t file_total_size;        // 固件大小
    uint8_t last_processed_packet_h; // 记录最后成功处理的包号 用于重传
    uint8_t last_processed_packet_l; // 记录最后成功处理的包号 用于重传
    bool last_is_left_side;          // 记录最后成功处理的包的左右耳标识 用于重传
    ux_app_ota_buffer_t ota_buffer;  // ota原始数据 raw data
} ux_app_ota_info_t;

// 双连接
typedef struct
{
    bool is_multipoint;
    bool is_switch_success;
} ux_app_multipoint_switch_t;

// 查询耳机已连接设备数量
typedef struct
{
    bool is_connected_full;  // 是否已连满
    uint8_t connected_count; // 当前已经连接的个数
} ux_app_device_connection_state_t;

// 设置耳机进入配对状态
typedef struct
{
    bool is_pairing_mode; // 是否进入配对模式
    bool is_set_success;  // 是否设置成功
} ux_app_set_pairing_mode_t;

// 设置耳机与经典蓝牙连接的状态
typedef struct
{
    uint8_t operation_type;    // 操作类型：1连接、2断开、3删除单个、4删除全部
    uint8_t mac_addr[6];       // 目标设备MAC地址
    uint8_t state_type;        // 状态类型：1进行中 2成功 3失败
    bool is_operation_success; // 操作是否成功
    bool need_reply;           // 是否需要回复APP
} ux_app_device_connect_state_t;

// 连接列表中的设备信息
typedef struct
{
    uint8_t index;        // 展示序号（第几个蓝牙）
    bool is_connected;    // 连接状态：true-已连接，false-未连接
    uint8_t device_type;  // 主机类型：01-手机、02-iPad
    char device_name[32]; // 蓝牙设备名称
    uint8_t mac_addr[6];  // 设备MAC地址
} ux_app_bt_device_info_t;

// 连接列表数据
typedef struct
{
    uint8_t send_index;                     // 当前发送数据的序号
    uint8_t total_count;                    // 连接列表的总个数
    ux_app_bt_device_info_t device_list[8]; // 最多支持8个设备
} ux_app_paired_list_t;

// 禁用触摸开关
typedef struct
{
    bool is_disable_touch;
    bool is_disable_touch_success;
} ux_app_disable_touch_switch_t;

// 入耳检测开关
typedef struct
{
    bool is_open; // 是否是开启入耳检测，false 关闭，true-开启
    bool is_success;
} ux_app_wear_check_switch_t;

// 动态eq开关
typedef struct
{
    bool is_open; // 是否开启动态eq，false 关闭，true-开启
    bool is_success;
} ux_app_dynamic_eq_switch_t;

// 排水提示音开关
typedef struct
{
    bool is_open; // 是否开启排水提示音，false 关闭，true-开启
    bool is_success;
} ux_app_pumpWater_switch_t;

// 提示音语种
typedef struct
{
    uint8_t type; // 英，日（503-11项目使用）
    bool is_success;
} ux_app_tone_language_t;

// 提示音音亮大小
typedef struct
{
    uint8_t level; // 音量大小 0~100
    bool is_success;
} ux_app_tone_level_t;

// 自适应开关
typedef struct
{
    bool is_open; // 是否开启自适应，false 关闭，true-开启
    bool is_success;
} ux_app_adaptive_switch_t;

// 人声增强
typedef struct
{
    uint8_t is_open; // 是否人声增强，false 关闭，true-开启
    uint8_t is_success;
} ux_app_call_switch_t;

// 续航增强模式
typedef struct
{
    bool is_battery_saver_mode; // 是否开启续航增强模式，false 关闭，true-开启
    bool is_success;            // 设置是否成功
} ux_app_battery_saver_mode_t;

// 支持的功能 根据需要添加
typedef struct
{
    ux_app_module_battery_level_t battery_level;
    ux_app_spatial_sound_switch_t spatial_sound;
    ux_app_eq_mode_t eq_mode;
    ux_app_low_latency_switch_t low_latency_switch;
    ux_app_device_version_t device_version;
    ux_app_factory_reset_t factory_reset;
    ux_app_ldac_switch_t ldac_switch;
    ux_app_dynamic_sound_switch_t dynamic_sound;
    ux_app_device_color_id_t device_color_id;
    ux_app_multipoint_switch_t multipoint_switch;
    ux_app_wear_check_switch_t wear_check_switch;
    ux_app_battery_saver_mode_t battery_saver_mode;
    ux_app_call_switch_t call_switch;
} ux_app_all_features_t;

// 模块数据用于功能层与业务层传输
typedef struct
{
    uint8_t module_data[MAX_DATA_SIZE];
    uint16_t len;
} ux_app_module_data_t;

// 业务层解析的payload参数传给功能层
typedef union
{
    ux_app_device_version_t device_version;
    ux_app_device_mac_t device_mac;
    ux_app_module_battery_level_t battery_level;
    ux_app_anc_mode_t anc_mode;
    ux_app_factory_reset_t factory_reset;
    ux_app_low_latency_switch_t low_latency_switch;
    ux_app_bass_boost_switch_t bass_boost_switch;
    ux_app_ldac_switch_t ldac_switch;
    ux_app_spatial_sound_switch_t spatial_sound;
    ux_app_wind_noise_switch_t wind_noise_switch;
    ux_app_sleep_mode_t sleep_mode;
    ux_app_custom_key_t custom_key;
    ux_app_eq_mode_t eq_mode;
    ux_app_ota_info_t ota_info;
    ux_app_hearing_protection_switch_t hearing_protection;
    ux_app_multipoint_switch_t multipoint_switch;
    ux_app_wear_check_switch_t wear_check_switch;
    ux_app_dynamic_eq_switch_t dynamic_eq_switch;
    ux_app_pumpWater_switch_t pumpWater_switch;
    ux_app_find_earbuds_t find_earbuds;
    ux_app_device_color_id_t device_color_id;
    ux_app_dynamic_sound_switch_t dynamic_sound_switch;
    ux_app_paired_list_t paired_list;
    ux_app_device_connection_state_t device_connection_state;
    ux_app_set_pairing_mode_t set_pairing_mode;
    ux_app_device_connect_state_t device_connect_state;
    ux_app_disable_touch_switch_t disable_touch_switch;
    ux_app_dolby_support_t dolby_support;
    ux_app_battery_saver_mode_t battery_saver_mode;
    ux_app_all_features_t all_features;
    ux_app_tone_language_t tone_language;
    ux_app_tone_level_t tone_level;
    ux_app_adaptive_switch_t adaptive_switch;
} cmd_params;

typedef void (*module_func_handle_t)(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
typedef struct
{
    module_func_handle_t module_func_handle;
    ux_app_event_id_t event_id;
} ux_app_module_func_handle_t;

typedef module_validate_result_e (*module_validator_func_t)(ux_app_event_id_t event_id, const cmd_params *params);
typedef struct
{
    module_validator_func_t validator; // 验证函数
    void *context;
} ux_app_module_validator_t;

// 双向转换表用于 功能层与外部(audio/bt)之间的枚举值转换
typedef struct
{
    int src_value;
    int dst_value;
} ux_app_module_table_value_t;

typedef struct
{
    const void *map_table;
    size_t table_size;
    const char *table_name;
    size_t entry_size;
} ux_app_module_map_table_t;

// 函数原型区域
/****************************************************************************/
void ux_app_module_handle_get_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_left_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_right_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_box_battery_level(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_anc_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_firmware_transfer_progress(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_spatial_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_eq_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_dynamic_sound(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_device_mac(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_paired_list(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_multipoint_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_low_latency_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_ldac_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_button(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_bt_state(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_wear_check_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_pumpwater_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_find_left_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_find_right_earbuds(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_battery_saver_mode(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_adaptive_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_call_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
#if defined(PRODUCT_BO1165)
void ux_app_module_handle_get_dynamic_eq_switch(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
void ux_app_module_handle_get_tone_language(bt_bdaddr_t remote, cmd_params *params, ux_app_module_data_t *ux_app_module_data);
#endif

void ux_app_module_int_validator(module_validator_func_t validator, void *context);
void ux_app_module_deint_validator(void);
bool ux_app_module_validate(ux_app_event_id_t event_id, const cmd_params *params);
module_validate_result_e ux_app_module_get_last_validate_result(void);

int ux_app_module_convert_from_module_to_extern_by_table(int src_value, int default_value, const char* table_name);
int ux_app_module_convert_from_extern_to_module_by_table(int dst_value, int default_value, const char* table_name);

// 外部变量区域
/****************************************************************************/
extern ux_app_ota_info_t g_ota_info;
extern ux_app_module_func_handle_t ux_app_module_func_handle[];
extern const size_t ux_app_module_func_handle_size;
extern const ux_app_module_map_table_t g_module_map_table_groups[];
extern const size_t g_module_map_table_count;
extern ux_app_device_connect_state_t g_device_connect_state;
#ifdef __cplusplus
}
#endif
#endif //__UX_APP_MODULE_HANDLER_H__