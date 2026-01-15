#ifndef __UX_KEY_H__
#define __UX_KEY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tgt_hardware.h"
#include "app_key.h"

typedef enum {
    KEY_CLICK_EVENT = 0, 
    KEY_DOUBLECLICK_EVENT,
    KEY_TRIPLECLICK_EVENT,
    KEY_ULTRACLICK_EVENT,
    KEY_FIVECLICK_EVENT,
    KEY_LONGPRESS_EVENT,
    KEY_LONGLONGPRESS_EVNET,
    KEY_EVENT_REPEAT_EVNET,
    KEY_MAX_NUM_EVENT,
} key_event;

typedef enum {
    KEY_PLAY_PAUSE    = 0x00000001,     // 音乐接听播放     1<<0
    KEY_VOLUME_UP     = 0x00000002,     // 增大音量         1<<1
    KEY_VOLUME_DOWN   = 0x00000004,     // 减小音量         1<<2
    KEY_NEXT_MUSIC    = 0x00000008,     // 音乐下一首       1<<3
    KEY_LAST_MUSIC    = 0x00000010,     // 音乐上一首       1<<4
    KEY_VOICE_ASSIST  = 0x00000020,     // 语音助手         1<<5
    KEY_EQ_SWITCH     = 0x00000040,     // EQ切换           1<<6
    KEY_ANC           = 0x00000080,     // trans            1<<7
    KEY_ANSWER        = 0x00000100,     // 电话接听         1<<8
    KEY_RESIST_ANSWER = 0x00000200,     // 电话拒接         1<<9
    KEY_HUNG_UP       = 0x00000400,     // 电话挂断         1<<10
    KEY_DIAL_HUNG_UP  = 0x00000800,     // 去电挂断         1<<11
    KEY_3WAY_INCALLING_RESERVE_ANSWER    = 0x00001000,   // 第三方来电:保留A通话，接听B来电         1<<12
    KEY_3WAY_INCALLING_HUNGUP_ANSWER     = 0x00002000,   // 第三方来电:挂断A通话，接听B来电         1<<13
    KEY_3WAY_CALLING_SWITCH_OVER         = 0x00004000,   // 第三方通话:在A与B中相互切换通话         1<<14
    KEY_3WAY_CALLING_HUNG_UP_SWITCH_OVER = 0x00008000,   // 第三方通话:挂断当前通话,切换另1方通话    1<<15
    KEY_3WAY_INCALLING_RESERVE_HUNG_UP   = 0x00010000,   // 第三方来电:保留A通话，拒接第3方来电     1<<16
    KEY_MUSIC_GAME    = 0x00020000,   // 音乐-游戏 模式切换      1<<17
    KEY_SWITCH_DEVICE = 0x00040000,   // 切换连接设备           1<<18
    KEY_NEWS_WIDGET   = 0x00080000,   // 新闻小窗口             1<<19
    KEY_DYNAMIC_SOUND = 0x00100000,   // 动态音效               1<<20
    KEY_WAKE_UP_AI    = 0x00200000,   // 唤醒AI对话             1<<21
    KEY_SYRROND_SWITCH = 0x00400000,  // 空间音频切换           1<<22
    KEY_FUNC_NONE = 0x00000000,                                 
    KEY_FUNC_INVALID  = 0x10000000,
} key_fun_value;

typedef enum
{
    WEARSDK_NONE = 1,                        // 无功能                                   //1
    WEARSDK_PLAY_PAUSE,                      // 音乐播放/暂停
    WEARSDK_HUNGUP_ANSWER,                   // 接听/挂断
    WEARSDK_REJECT,                          // 拒接
    WEARSDK_KEEP_THREE_WAY,                  // 保持三方通话                             //5
    WEARSDK_VOLUME_UP,                       // 增大音量
    WEARSDK_VOLUME_DOWN,                     // 减小音量
    WEARSDK_BACK_SONG,                       // 上一曲
    WEARSDK_FORWARD_SONG,                    // 下一曲
    WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION, // 降噪切换(关闭-降噪-通透)  //10
    WEARSDK_SIRI,                            // 自定义语音助手
    WEARSDK_GOOGLE_SIRI,                     // 谷歌助手
    WEARSDK_BISTO,                           // 启动Bisto
    WEARSDK_ALEXA,                           // 启动Alexa
    WEARSDK_PLAY_COLLECTION_SONG,            // 播放收藏歌曲                            //15
    WEARSDK_CONFORTABLE_VIOCE,               // 舒适噪音
    WEARSDK_GAME_MODE,                       // 游戏模式
    WEARSDK_KEEP_VOLUME_UP,                  // 持续增大音量
    WEARSDK_KEEP_VOLUME_DOWN,                // 持续减小音量
    WEARSDK_OFF_NOISE_REDUCTION,             // 降噪切换(关闭-降噪)                      //20
    WEARSDK_PASSTHROUGH_OFF,                 // 降噪切换(关闭-通透)
    WEARSDK_PASSTHROUGH_NOISE_REDUCTION,     // 降噪切换(降噪-通透)
    WEARSDK_SYRROND_SWITCH,                  // 空间音频切换
    WEARSDK_BASS_ENHANCEMENT,                // 低音增强
    WEARSDK_DYNAMIC_SOUND,                   // 动态音效
    WEARSDK_WAKE_UP_AI,                      // 唤醒AI对话
    WEARSDK_NT_NEWS_WIDGET = 0x1f,           // 新闻小助手
} WearSdkKeyOperation;

typedef enum {
    PHONE_ACTIVE_MUSIC = 0, //音乐状态
    PHONE_ACTIVE_CALL,      //单方通话
    PHONE_ACTIVE_3WALLCALL, //三方通话
    PHONE_ACTIVE_INVAILD,
} phone_active_state;


typedef enum {
    EAR_MODE_SINGLE = 0,    // 单耳模式
    EAR_MODE_TWS,           // tws模式
    EAR_MODE_NUM,
} user_key_ear_mode;

typedef enum {
    LEFT_KEY = 0,    // 左耳
    RIGHT_KEY,        // 右耳
} user_key_ear_type;

typedef enum {
    NOT_RESPONDED = 0,   //不响应
    RESPONDED = 1,       //响应
} user_key_rsp_type;

typedef struct {
    uint32_t key_val;       //功能数值
    uint16_t key_rsp;       //按键是否响应,0x00：不响应；0x01：响应。不响应时，用户触发按键无功能；响应时，用户触发按键执行对应功能。
} user_key_attr_t;

typedef struct {
    user_key_attr_t key_attr[KEY_MAX_NUM_EVENT];
} user_key_funtion;

#if 1
typedef struct {
    user_key_funtion ear_role[2]; //耳机事件      数组    0:左耳按键事件        1:右耳按键事件
} user_key_cfg;
#else
typedef struct {
    user_key_funtion ear_role[2]; //耳机事件      数组    0:左耳按键事件        1:右耳按键事件
} user_key_use_mode;

typedef struct {
    user_key_use_mode ear_mode[EAR_MODE_NUM]; //使用模式      数组    0:单耳模式        1:双耳模式
} user_key_cfg;
#endif

#ifdef PRODUCT_LAVA
typedef struct {
    bool local_is_press_10s;     //本机按键是否按压10s
    bool peer_is_press_10s;      //对耳按键是否按压10s
} user_key_press_t;

typedef enum {
    BT_ENTER_PAIR_SYNC_START = 0,    // 进配对
    BT_PLAY_PAIRING_TONE,            // 播放配对提示音
} user_pair_sync_event_type;

void user_key_factory_reset(void);
void set_peer_is_press_10s_state(bool state);
void factory_reset_and_tone_play(void);
void user_pair_sync_handle(uint8_t data);
void user_play_pairing_tone_timer_start(void);
#endif

extern uint16_t keyval_first_outbox_giveup; 
extern uint8_t over_distance_segment_connection;
extern uint8_t slave_rssi_val_buf[4];
extern user_key_cfg g_user_key_cfg;
bool bt_tws_switch_base_rssi(void);

/******************************************************************
 * user_key:按键检测
 * 第一种方式：PWRKEY检测按键是否按下
 ******************************************************************/



void user_key_switch_mic_test(void);
void user_key_ibrt_enter_dut_mode(APP_KEY_STATUS *status, void *param);
void user_key_start_power_off(void);

void user_key_handle_bt_func_fiveclick(APP_KEY_STATUS *status);
void user_key_connected_Master_handle(APP_KEY_STATUS *status, void *param);
void user_key_ibrt_normal_ui_handle(APP_KEY_STATUS *status, void *param);
void user_key_function_init(void);
void user_key_switch_eq_mode(void);

void app_mic_open(void);
void app_mic_close(void);

void user_key_power_off_timer_start(uint16_t millisec);
void user_key_power_off_timer_stop(void);
void user_save_data_for_reboot(void);

void slave_time_set(void);
void user_set_factory_reset_time(void);
void user_reset_plug_out_time(uint32_t time);
void factory_reset_timer_out(void);
void user_key_anc_switch(void);

key_fun_value user_key_userdata_val_to_key_val(uint8_t val);
void user_key_set_left_double(uint8_t val);
void user_key_set_right_double(uint8_t val);
void user_key_set_left_triple(uint8_t val);
void user_key_set_right_triple(uint8_t val);
void user_key_set_left_longpress(uint8_t val);
void user_key_set_right_longpress(uint8_t val);
void user_key_set_left_click_and_press(uint8_t val);
void user_key_set_right_click_and_press(uint8_t val);

void user_key_set_click_mode(user_key_ear_type role, key_event key, uint8_t key_val);
void user_key_set_long_mode(user_key_ear_type role, key_event key, uint8_t key_val);
void user_key_set_special_mode(user_key_ear_type role, key_event key, uint8_t key_val);

void user_key_set_key_rsp(user_key_ear_type role, key_event key,user_key_rsp_type rsp);

void user_key_at_volume_up(void);
void user_key_at_volume_down(void);
void at_user_key_handle(key_event key_value);
void app_reset_factory_default_cfg_gesture(void);
#ifdef SDK_WITH_USER_PROGRAM
#ifdef PRODUCT_PM136
void app_user_set_is_ear_press_send_key_status(bool key_status);
bool app_user_get_is_ear_press_send_key_status(void);
#endif
#endif
#ifdef __cplusplus
}
#endif

#endif //__UX_KEY_H__
