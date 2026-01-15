#ifdef MODULE_UX_KEY
#include <string.h>
#include "stdio.h"
#include "apps.h"
#include "besbt.h"
#include "app_bt.h"
#include "nvrecord_extension.h"
#include "app_ibrt_nvrecord.h"
#include "assert.h"
#include "app_anc.h"
#include "hal_timer.h"
#include "nvrecord_bt.h"
#include "app_bt_func.h"
#include "besaud_api.h"
#include "ux_bt.h"
#include "ux_key.h"
#include "btapp.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "ux_sdk_adapt.h"
#include "system_chip.h"
#include "ux_main.h"
#include "app_user.h"
#include "audio_anc.h"
#include "bt.h"
#include "user_audio.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "mass_data_dot.h"
#endif
#ifdef PRODUCT_LAVA
#include "app_ibrt_customif_cmd.h"
#include "system.h"
#include "ux_tone.h"
#endif
#ifdef BOX_V3_BASEUS
#include "ux_box.h"
#endif
#if defined(PRODUCT_PM136)
#include "ux_app_protocol_manager.h"
#endif
#include "system.h"
#include "cwm_port.h"
// #include "gsensor.h"
#include "ux_app_protocol_manager.h"

#ifdef BOX_V3_BASEUS
extern bool touch_test_isRun;
#endif

uint16_t keyval_first_outbox_giveup = 0; // 防止误触，屏蔽掉耳机出盒5s内的第一次按键消息
uint8_t over_distance_segment_connection = false; // 跟手机超距断连标志

#ifdef PRODUCT_LAVA
extern uint32_t out_box_time;
#define ALLOW_TO_ENTER_PAIR_TIME_MS 60000
uint8_t enter_pair_medium = 0;
#endif

osMutexDef(KEY_INFO_MUTEX);
void *user_key_cfg_mutex = NULL;
user_key_cfg g_user_key_cfg = {0};

#ifdef PRODUCT_LAVA
user_key_press_t g_user_key_press_info;
const user_key_cfg g_user_key_default_cfg = {
    //left val, rsp
    0 , 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_LAST_MUSIC | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_ANC | KEY_RESIST_ANSWER | KEY_DIAL_HUNG_UP, 1, // long press
    0, 0, // long long press
    0, 1, // repeat press

    //right val, rsp
    0 , 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP |KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_LAST_MUSIC | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_ANC | KEY_RESIST_ANSWER | KEY_DIAL_HUNG_UP, 1, // long press
    0, 0, // long long press
    0, 1, // repeat press
};
#else
const user_key_cfg g_user_key_default_cfg = {
    //left val, rsp
#ifdef PRODUCT_PM136
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // click
    KEY_NEXT_MUSIC, 1, // double click
    KEY_LAST_MUSIC, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER, 1, // long press
    0, 0, // long long press
    0, 0, // repeat press

    //right val, rsp
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // click
    KEY_NEXT_MUSIC, 1, // double click
    KEY_LAST_MUSIC, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER, 1, // long press
    0, 0, // long long press
    0, 0, // repeat press
#else
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // double click
    KEY_LAST_MUSIC | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    0, 0, // long press
    0, 0, // long long press
    0, 0, // repeat press

    //right val, rsp
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // double click
    KEY_NEXT_MUSIC | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    0, 0, // long press
    0, 0, // long long press
    0, 0, // repeat press
#endif
};
#endif

/******************************************************************/
//内部变量定义

/******************************************************************/

extern void app_key_handle_clear(void);
extern int app_key_handle_registration(const APP_KEY_HANDLE *key_handle);

extern uint8_t avrcp_get_media_status(void);

extern void app_user_bt_volume_up();
extern void app_user_bt_volume_down();


#if defined(IBRT)
const APP_KEY_HANDLE user_app_ibrt_key_handle_cfg[] = {
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_CLICK},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_TRIPLECLICK},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_ULTRACLICK},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_RAMPAGECLICK},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGLONGPRESS},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_INITLONGLONGPRESS},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_REPEAT},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
#endif
#if defined(PRODUCT_PM136)
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_REPEAT},"user_app_ibrt_ui_test_key",user_key_ibrt_normal_ui_handle, NULL},
#endif
};
#else
const APP_KEY_HANDLE user_app_key_handle_cfg[] = { //todo

};
#endif


/******************************************************************/
//其他功能函数

//app_key按键事件->user_key按键事件定义
key_event user_key_convert_event(uint8_t event)
{
    switch(event)
    {
        case APP_KEY_EVENT_CLICK:                return KEY_CLICK_EVENT;
        case APP_KEY_EVENT_DOUBLECLICK:          return KEY_DOUBLECLICK_EVENT;
        case APP_KEY_EVENT_TRIPLECLICK:          return KEY_TRIPLECLICK_EVENT;
        case APP_KEY_EVENT_ULTRACLICK:           return KEY_ULTRACLICK_EVENT;
        case APP_KEY_EVENT_RAMPAGECLICK:         return KEY_FIVECLICK_EVENT;
        case APP_KEY_EVENT_LONGPRESS:            return KEY_LONGPRESS_EVENT;
        case APP_KEY_EVENT_LONGLONGPRESS:        return KEY_LONGLONGPRESS_EVNET;
        case APP_KEY_EVENT_REPEAT:               return KEY_EVENT_REPEAT_EVNET;
        default:                                 return KEY_MAX_NUM_EVENT;
    }
}

/******************************************************************/
//

//切换歌曲
POSSIBLY_UNUSED static void app_user_switch_song(bool sw_direction)
{
    if(sw_direction == false)
    {
        ux_a2dp_handleKey(AVRCP_KEY_BACKWARD);
    }
    else
    {
        ux_a2dp_handleKey(AVRCP_KEY_FORWARD);
    }
}

//检测版本
void user_key_ibrt_version_check(APP_KEY_STATUS *status, void *param)
{
    //ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    //TRACE(0,"%s %d,%d,%d",__func__, status->code, status->event,p_ibrt_ctrl->current_role);
    //app_voice_report(APP_STATUS_INDICATION_VERSION_REPORT, 0);
}

//进入dut模式
void user_key_ibrt_enter_dut_mode(APP_KEY_STATUS *status, void *param)
{
    TRACE(0,"----------Enter user_key_ibrt_enter_dut_mode-------");
}

//重启前刷新flash，保存数据
void user_save_data_for_reboot(void)
{

}

#define plug_out_max_time 61
//out box time 
static uint32_t plug_out_time = 0;
//start factory reset time
static uint32_t T200ms_count = 0;
//switch mobile
btif_device_record_t mobile_record_first = {0};
btif_device_record_t mobile_record_second = {0};
//static uint16_t mobile_index = 0;
//按键同步
uint32_t peer_key_sync_time = 0;
uint32_t local_key_sync_time = 0;

//tws connect anc sync
uint8_t tws_connect_sync_anc_mode = 0;


uint32_t app_get_T200ms_count(void)
{
	return T200ms_count;
}

//重置出盒时间
void user_reset_plug_out_time(uint32_t time) 
{
    TRACE(0, "%s ---: %d--%d",__func__,plug_out_time,time);
    plug_out_time = time;
}

static void user_key_func_voice_proc(void)
{
	uint8_t device_id = ux_bt_audio_get_device_for_user_action();
	struct BT_DEVICE_T* curr_device = ux_bt_get_device(device_id);
	TRACE(1, "user_key_func_voice_proc %d", curr_device->hf_audio_state);
	if (curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON) {
        ux_set_open_siri_flag(0);
        ux_app_hfp_siri_voice(true);
    } else {
        ux_set_open_siri_flag(1);
        ux_app_hfp_siri_voice(false);
    }
}


/******************************************************************/


//处理按键single click事件逻辑，根据具体UI制定

void user_key_handle_bt_func_click(APP_KEY_STATUS *status)
{
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(1,"hfcall_machine_click:[%d]",hfcall_machine);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_NUM:
        case HFCALL_MACHINE_CURRENT_IDLE:
            break;
        case HFCALL_MACHINE_CURRENT_INCOMMING:
            //TRACE(0,"HFCALL_MACHINE_CURRENT_INCOMMING");
            ux_hfp_handle_key(HFP_KEY_ANSWER_CALL);
            break;                    
        case HFCALL_MACHINE_CURRENT_OUTGOING:
            //TRACE(0,"HFCALL_MACHINE_CURRENT_OUTGOING");
            //ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;
        case HFCALL_MACHINE_CURRENT_CALLING:    
            //TRACE(0,"HFCALL_MACHINE_CURRENT_CALLING");
            //ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;  
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
            //TRACE(1,"3WAY_INCOMMING---HFP_KEY_THREEWAY_HANGUP_AND_ANSWER!!");
            //ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
            //TRACE(1,"3WAY_CALLING---HFP_KEY_THREEWAY_HANGUP_AND_ANSWER!!");
            //ux_hfp_handle_key(HFP_KEY_THREEWAY_HANGUP_AND_ANSWER);
            break;
        default:
            break;
    }
}

/******************************************************************/
//处理按键double click事件逻辑，根据具体UI制定

void user_key_handle_bt_func_doubleclick(APP_KEY_STATUS *status)
{
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(1,"%s hfcall_machine:[%d]",__func__, hfcall_machine);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_CURRENT_IDLE:
        //WCW 20220924 +++
        if(avrcp_get_media_status() == BTIF_AVRCP_MEDIA_PLAYING) {
                if (status->param != true) { /* left ear */
                    ux_a2dp_handleKey(AVRCP_KEY_BACKWARD);//上一曲
                } else { /* right ear */
                    ux_a2dp_handleKey(AVRCP_KEY_FORWARD);//下一曲
                }
        }
            break;
        default:
            break;

    }

}

/******************************************************************/
//处理按键triple click事件逻辑，根据具体UI制定

void user_key_handle_bt_func_tripleclick(APP_KEY_STATUS *status)
{
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(1,"%s hfcall_machine:[%d]",__func__,hfcall_machine);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_NUM:
        case HFCALL_MACHINE_CURRENT_IDLE:
            break;
        case HFCALL_MACHINE_CURRENT_INCOMMING:
            break;
        case HFCALL_MACHINE_CURRENT_OUTGOING:
            break;
        case HFCALL_MACHINE_CURRENT_CALLING:
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
            break;
        default:
            break;
    }
}

/******************************************************************/
//处理按键long press事件逻辑，根据具体UI制定

void user_key_handle_bt_func_longpress(APP_KEY_STATUS *status){
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(1,"%s hfcall_machine:[%d]",__func__,hfcall_machine);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_CURRENT_IDLE:
            break;
        case HFCALL_MACHINE_CURRENT_CALLING:
            ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;
        case HFCALL_MACHINE_CURRENT_OUTGOING:
            ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;
        case HFCALL_MACHINE_CURRENT_INCOMMING:
            ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;      
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
            ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
            ux_hfp_handle_key(HFP_KEY_THREEWAY_HANGUP_AND_ANSWER);
            break;
        default:
            break;
            
    }
}

/******************************************************************/
//处理按键long long press事件逻辑，根据具体UI制定
void user_key_handle_bt_func_longlongpress(APP_KEY_STATUS *status)
{

}

void user_key_handle_bt_func_repeat(APP_KEY_STATUS *status){
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(1,"%s hfcall_machine:[%d]",__func__,hfcall_machine);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_CURRENT_IDLE:
            if (avrcp_get_media_status() == BTIF_AVRCP_MEDIA_PLAYING) {
                if (status->param != true) { /* left ear */
                    ux_app_bt_volumedown();

                } else { /* right ear */
                    ux_app_bt_volumeup();
                }
            }
            break;
        default:
            break;

    }
}


/**********/
u32 user_key_get_register_info(bool is_right_ear, bool is_tws_mode, key_event key_reg_event)
{
    osMutexWait((osMutexId)user_key_cfg_mutex, osWaitForever);

    user_key_funtion *user_key_event = NULL;
    u32  key_reg_info = 0;

    if (is_right_ear) {
        user_key_event = g_user_key_cfg.ear_role + 1;
    } else {
        user_key_event = g_user_key_cfg.ear_role;
    }

    for (uint8_t i = 0; i < KEY_MAX_NUM_EVENT; i++) {
        if ((uint8_t)key_reg_event == i) {
            key_reg_info = user_key_event->key_attr[i].key_val;
            break;
        }
    }

    osMutexRelease((osMutexId)user_key_cfg_mutex);

    return key_reg_info;
}

void user_key_anc_switch(void)
{
    app_anc_loop_switch();
}

static void user_key_play_call_common_func(bool is_right_side, u32 play_call_func, HFCALL_MACHINE_ENUM hfcall_machine)
{
    switch(play_call_func) {
        case KEY_VOLUME_UP:
			app_user_bt_volume_up();
            app_ibrt_sync_volume_info();
        break;
	    case KEY_VOLUME_DOWN:
			app_user_bt_volume_down();
	        app_ibrt_sync_volume_info();
	        break;
#ifdef ANC_ENABLE
	    case KEY_ANC:
	        audio_anc_switch(USER_ANC_SWITCH_KEY);
	        break;
#endif
        case KEY_VOICE_ASSIST:
            user_key_func_voice_proc();
            break;
	    default:
	        break;
    }
}

#ifdef MASS_DATA_DOT_ENABLED
static void user_key_mass_music_data_dot_add_item(bool is_right_side,key_event key_reg_event, u32 play_func)
{
    u32 info1= EVENT_INFO1_KEY;
    u32 info2=0;
    u32 info3=0;
    
    if(is_right_side)
    {
		info2 = EVENT_INFO2_RIGHT_KEY;
        
    }
    else
    {
        info2 = EVENT_INFO2_LEFT_KEY;
    }
            
    if(KEY_DOUBLECLICK_EVENT == key_reg_event)
    {
        if(KEY_LAST_MUSIC == play_func)
        {
            info3 = EVENT_INFO3_2_CLICK_PREVIOUS;
        }
        else if(KEY_NEXT_MUSIC == play_func)
        {
            info3 = EVENT_INFO3_2_CLICK_NEXT;
        }
    }
    else if(KEY_TRIPLECLICK_EVENT == key_reg_event)
    {
        if(KEY_LAST_MUSIC == play_func)
        {
            info3 = EVENT_INFO3_3_CLICK_PREVIOUS;
        }
        else if(KEY_NEXT_MUSIC == play_func)
        {
            info3 = EVENT_INFO3_3_CLICK_NEXT;
        }
    }
    else if(KEY_EVENT_REPEAT_EVNET == key_reg_event)
    {
        if(KEY_VOLUME_UP == play_func)
        {
            info3 = EVENT_INFO3_LONG_VOL_UP;
        }
        else if(KEY_VOLUME_DOWN == play_func)
        {
            info3 = EVENT_INFO3_LONG_VOL_DOWN;
        }
        
    }
	else if(KEY_LONGPRESS_EVENT == key_reg_event)
    {
        if(KEY_ANC == play_func)
        {
            info3 = EVENT_INFO3_LONG_ANC;
        }
	}
    
    if((0 != info3) && (0 != info2))
    {
        mass_data_dot_add_event_info(EVENT_ID_EAR, info1, info2, info3);
    }
}


void user_key_func_voice_mass_data_dot_add_item(bool is_right_ear, key_event key_reg_event)
{
    int info2 =0;
    int info3 =0;
    
    if(is_right_ear)
    {
		info2 = EVENT_INFO2_RIGHT_KEY; 
    }
    else
    {
        info2 = EVENT_INFO2_LEFT_KEY;
    }
        
    if(KEY_DOUBLECLICK_EVENT == key_reg_event)
    {
        info3 = EVENT_INFO3_2_CLICK_SIRI; 
    }
    else if(KEY_TRIPLECLICK_EVENT == key_reg_event)
    {
        info3 = EVENT_INFO3_3_CLICK_SIRI;
    }
    else if(KEY_LONGPRESS_EVENT == key_reg_event)
    {
        info3 = EVENT_INFO3_LONG_SIRI; 
    }
	else if(KEY_EVENT_REPEAT_EVNET == key_reg_event)
    {
        info3 = EVENT_INFO3_REPEAT_SIRI; 
    }
    
    if((0 != info3) && (0 != info2))
    {
        mass_data_dot_add_event_info(EVENT_ID_EAR, EVENT_INFO1_KEY, info2, info3);
    }
               
}

#endif

#ifdef SDK_WITH_USER_PROGRAM
#ifdef PRODUCT_PM136
static bool g_is_ear_press_send_key = false;
void app_user_set_is_ear_press_send_key_status(bool key_status)
{
    g_is_ear_press_send_key = key_status;
}

bool app_user_get_is_ear_press_send_key_status(void)
{
    return g_is_ear_press_send_key;
}
#endif
#endif

#define KEY_FUNC_INFO_MASK (KEY_PLAY_PAUSE | KEY_VOLUME_UP | KEY_VOLUME_DOWN | KEY_NEXT_MUSIC | KEY_LAST_MUSIC | KEY_VOICE_ASSIST  \
                            | KEY_EQ_SWITCH | KEY_ANC | KEY_MUSIC_GAME | KEY_SWITCH_DEVICE | KEY_NEWS_WIDGET | KEY_DYNAMIC_SOUND | KEY_WAKE_UP_AI | KEY_SYRROND_SWITCH)

static int user_key_func_play_proc(bool is_right_side,key_event key_reg_event, u32 key_func_info)
{
    int ret = 0;
    u32 play_func = key_func_info & KEY_FUNC_INFO_MASK;
    TRACE(0, "play_func:0x%x", play_func);

#ifdef MASS_DATA_DOT_ENABLED
    user_key_mass_music_data_dot_add_item(is_right_side,key_reg_event, play_func);
#endif

    switch(play_func) {
        case KEY_PLAY_PAUSE:
    	{
    		uint8_t device_id = ux_bt_audio_get_device_for_user_action();
			struct BT_DEVICE_T* curr_device = ux_bt_get_device(device_id);
#ifdef SDK_WITH_USER_PROGRAM
#ifdef PRODUCT_PM136
            app_user_set_is_ear_press_send_key_status(true);
#endif
#endif
			if (curr_device->a2dp_play_pause_flag) {
                ux_a2dp_handleKey(AVRCP_KEY_PAUSE);
            } else {
                ux_a2dp_handleKey(AVRCP_KEY_PLAY);
            }
        }
            break;
        case KEY_NEXT_MUSIC:
            ux_a2dp_handleKey(AVRCP_KEY_FORWARD);
            break;
        case KEY_LAST_MUSIC:
            ux_a2dp_handleKey(AVRCP_KEY_BACKWARD);
            break;
        case KEY_EQ_SWITCH:

            break;
		case KEY_SWITCH_DEVICE:

            break;
		case KEY_MUSIC_GAME:
        {
            bool is_open_latency = audio_get_latency_mode();
            is_open_latency = !is_open_latency;
            audio_set_app_latency_mode(is_open_latency);
        }
            break;
        case KEY_VOLUME_UP:
        case KEY_VOLUME_DOWN:
        case KEY_ANC:
            user_key_play_call_common_func(is_right_side,play_func, HFCALL_MACHINE_CURRENT_IDLE);
            break;
        case KEY_NEWS_WIDGET:
#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
            ux_app_notify_news_widget_button_event();
#endif
            break;
        case KEY_DYNAMIC_SOUND:
            TRACE(0, "KEY_DYNAMIC_SOUND"); 
            break;
        case KEY_WAKE_UP_AI:
            TRACE(0, "KEY_WAKE_UP_AI");
            break;
        case KEY_SYRROND_SWITCH:
        {
            AUDIO_DOLBY_MODE_T audio_mode = (AUDIO_DOLBY_MODE_T)dolby_get_current_mode();
            if(audio_mode == AUDIO_DOLBY_MODE_CLOSE){
                app_user_set_dolby_switch(true);
            }else{
                app_user_set_dolby_switch(false);
            }
            TRACE(0, "KEY_SYRROND_SWITCH");
        }
            break;
        default:
            TRACE(0, "PLAY FUNC NOT FOUND!");
            ret = -1;
            break;
    }

    return ret;
}

static void  user_key_func_call_proc(bool is_right_side, HFCALL_MACHINE_ENUM hfcall_machine, u32 key_func_info)
{
    u32 play_func = key_func_info & 0x00FF;
    TRACE(0, "user_key_func_call_proc:0x%x", play_func);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_CURRENT_INCOMMING:
#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
            if (key_func_info & KEY_RESIST_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            } else 
#endif
            if (key_func_info & KEY_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_ANSWER_CALL);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_IDLE:
		TRACE(0, "HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_IDLE\n");
            if (key_func_info & KEY_RESIST_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            } else if (key_func_info & KEY_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_ANSWER_CALL);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_INCOMMING:
			TRACE(0, "HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_INCOMMING\n");
            if (key_func_info & KEY_ANSWER) {
				ux_hfp_handle_key(HFP_KEY_DUAL_HF_ANSWER_LATER_INCOMING);//双设备来电优先接电后来电设备
            } 
			else if (key_func_info & KEY_RESIST_ANSWER) {  
                ux_hfp_handle_key(HFP_KEY_DUAL_HF_REJECT_LATER_INCOMING);//双设备来电优先拒绝后来电设备
            }
			else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
        case HFCALL_MACHINE_CURRENT_OUTGOING:
        case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_CALLING:
            if (key_func_info & KEY_DIAL_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_IDLE:
            if (key_func_info & KEY_HUNG_UP) {
				ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }else if (key_func_info & KEY_MUSIC_GAME) {

            }
            break;
        case HFCALL_MACHINE_CURRENT_CALLING:
            if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }else if (key_func_info & KEY_MUSIC_GAME) {

            }
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
		case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_IDLE:
        case HFCALL_MACHINE_CURRENT_3WAY_CALLING_ANOTHER_CALLING_HUNG:
            if (key_func_info & KEY_3WAY_CALLING_HUNG_UP_SWITCH_OVER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HANGUP_AND_ANSWER);
            } else if (key_func_info & KEY_3WAY_CALLING_SWITCH_OVER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }else if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING_ANOTHER_IDLE:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_IDLE:
#ifdef PRODUCT_LAVA
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN) {
#else
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
#endif
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            } else if (key_func_info & KEY_DIAL_HUNG_UP) {
                TRACE(0, "!!!!KEY_DIAL_HUNG_UP123\n");
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_CALLING:
            if (key_func_info & KEY_RESIST_ANSWER) {
                //ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
                ux_hfp_handle_key(HFP_KEY_DUAL_HF_HANGUP_CURR);

            } else if (key_func_info & KEY_ANSWER) {
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
                ux_hfp_handle_key(HFP_KEY_DUAL_HF_HANGUP_ANOTHER);
#else
				ux_hfp_handle_key(HFP_KEY_ANSWER_CALL);
#endif
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
			break;
		case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_CHANGETOPHONE:
            if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
			break;
		case HFCALL_MECHINE_CURRENT_3WAY_HOLD_ANOTHER_INCOMMING:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_HOLD:
            if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
			break;
		case HFCALL_MECHINE_CURRENT_INCOMMING_ANOTHER_3WAY_HOLD:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING_ANOTHER_CALLING:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                ux_hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
            } else if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
		case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_3WAY_HOLD:
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            } else if (key_func_info & KEY_DIAL_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_HOLD:
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            } else if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_HOLD_ANOTHER_3WAY_HOLD_CALLING:
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            } else if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_CALLING:
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            } else if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
		case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_3WAY_HOLD_CALLING:
            if (key_func_info & KEY_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_CALLING_HUNG_ANOTHER_CALLING:
            if (key_func_info & KEY_DIAL_HUNG_UP) {
                ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            }
            break;
        case HFCALL_MACHINE_CURRENT_HFP_AUDIO_CON:
            if (key_func_info & KEY_VOLUME_UP || key_func_info & KEY_VOLUME_DOWN || key_func_info & KEY_ANC) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;

        case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_OUTGOING:
            ux_hfp_handle_key(HFP_KEY_HANGUP_CALL);
            break;

        default:
            if (key_func_info & KEY_VOICE_ASSIST) {
                user_key_play_call_common_func(is_right_side, play_func, hfcall_machine);
            }
            break;
    }
}

static void  user_key_func_proc(bool is_right_ear, key_event key_reg_event, u32 key_func_info)
{
    int ret = -1;
    HFCALL_MACHINE_ENUM hfcall_machine = ux_app_get_hfcall_machine();
    TRACE(0,"%s enter...hfcall_machine %d, key_func_info 0x%x",__func__, hfcall_machine, key_func_info);

    if(hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE || hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
    {
#if defined(PRODUCT_BO1165)
        int rsp = 1;//默认有效
        //禁用按键触摸
        rsp = g_user_key_cfg.ear_role[is_right_ear].key_attr[key_reg_event].key_rsp;
        if(!rsp){
            TRACE(0, "user_key_func_proc ear=%d,key_event=%d,rsp=%d invalid", is_right_ear, key_reg_event, rsp);
            return;
        }
#endif
        ret = user_key_func_play_proc(is_right_ear, key_reg_event, key_func_info); //音乐场景
        if ((ret != 0) && (key_func_info & KEY_VOICE_ASSIST) && (user_best_ibrt_struct.repeat_event_no_keep_voice_assist == false))
        {
            user_key_func_voice_proc(); //语音助手
            #ifdef MASS_DATA_DOT_ENABLED
            user_key_func_voice_mass_data_dot_add_item(is_right_ear, key_reg_event);
            #endif
        }
    }
    else
    {
        user_key_func_call_proc(is_right_ear, hfcall_machine, key_func_info); //通话场景
    }
}

/******************************************************************/
//公共处理函数
#ifdef PRODUCT_LAVA
void user_key_factory_reset(void)
{
    uint8_t factory_sync = 2;

    TRACE(2, "lava local %d, peer %d", g_user_key_press_info.local_is_press_10s, g_user_key_press_info.peer_is_press_10s);
    if (g_user_key_press_info.local_is_press_10s && g_user_key_press_info.peer_is_press_10s) {
        audio_anc_close_anc_for_app(false);
        if (TWS_SLAVE_ROLE != bt_conn_get_ui_role()) {
            app_ibrt_customif_factory_reset_cmd_send((uint8_t *)&factory_sync, 1);
            user_timer_ctrl_stop((uint32_t)factory_reset_and_tone_play);
            user_timer_ctrl_start(50, (uint32_t)factory_reset_and_tone_play, 0, 0, 0);
        }
    }
    g_user_key_press_info.local_is_press_10s = false;
    g_user_key_press_info.peer_is_press_10s = false;
}
void set_peer_is_press_10s_state(bool state)
{
    g_user_key_press_info.peer_is_press_10s = state;
}
void factory_reset_and_tone_play(void)
{
    TRACE(2, "lava factory_reset"); 

    if (TWS_SLAVE_ROLE != bt_conn_get_ui_role()) {
        user_timer_ctrl_stop((uint32_t)ux_factory_reset_tone_play);
        user_timer_ctrl_start(1300, (uint32_t)ux_factory_reset_tone_play, 0, 0, 0);  //等ANC关闭后播放提示音
    }
    user_timer_ctrl_stop((uint32_t)ux_bt_clear_reset_event);
    user_timer_ctrl_start(3000, (uint32_t)ux_bt_clear_reset_event, 0, 0, 0);  //播放完提示音之后恢厂
}

uint8_t user_key_event_count = 0;
static osTimerId user_play_pairing_tone_timer = NULL;
static void user_play_pairing_tone_timeout_handler(void const *param);
osTimerDef (USER_PLAY_TONE_HANDLER, user_play_pairing_tone_timeout_handler);
void user_play_pairing_tone_timer_start(void)
{
    TRACE(0,"user_play_pairing_tone_timer_start");
    if (user_play_pairing_tone_timer == NULL) {
        user_play_pairing_tone_timer = osTimerCreate (osTimer(USER_PLAY_TONE_HANDLER), osTimerPeriodic, NULL);
    }
    if(user_play_pairing_tone_timer != NULL){
        osTimerStop(user_play_pairing_tone_timer);
        osTimerStart(user_play_pairing_tone_timer, 3000);
    }
}

void user_play_pairing_tone_timer_stop(void)
{
    if(user_play_pairing_tone_timer != NULL) {
        osTimerStop(user_play_pairing_tone_timer);
        osTimerDelete(user_play_pairing_tone_timer);
        user_play_pairing_tone_timer = NULL;
    }
}

static void user_play_pairing_tone_timeout_handler(void const *param)
{
    TRACE(0,"%s",__func__);

    if(!bt_is_in_pairing_mode())
    {
        TRACE(0,"not in pairing mode, return");
        user_play_pairing_tone_timer_stop();
        user_key_event_count = 0;
        return;
    }

    if (bt_get_tws_role() != TWS_SLAVE_ROLE)
    {
        ux_tone_enter_pairing_play();
        TRACE(0, "play_tone_master done!!!");
    }
    else//如果定时器期间发生了主从切换，成为从耳
    {
        enter_pair_medium = BT_PLAY_PAIRING_TONE;
        app_ibrt_enter_pairing_cmd_send(&enter_pair_medium, 1);
    }

    user_key_event_count ++;
    if(user_key_event_count >= 5)
    {
        user_play_pairing_tone_timer_stop();
        user_key_event_count = 0;
    }
}

void user_pair_sync_handle(uint8_t data)
{
    TRACE(2, "user_pair_sync_event_type %d", data);
    switch(data)
    {
        case BT_ENTER_PAIR_SYNC_START:
            TRACE(2, "BT_ENTER_PAIR_SYNC_START");
            ux_bt_enter_bt_pair_event();
            break;
        case BT_PLAY_PAIRING_TONE:
            TRACE(2, "BT_PLAY_PAIRING_TONE");
            ux_tone_enter_pairing_play();
            break;
        default:
            break;
    }
}
#endif
//主耳连接手机时的处理函数
void user_key_connected_Master_handle(APP_KEY_STATUS *status, void *param)
{
    key_event key_reg_event = KEY_MAX_NUM_EVENT;
    u32 key_func_info = 0;

    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
#ifdef PRODUCT_PM136
    ux_sync_reconn_mobile();
#endif
    key_reg_event = user_key_convert_event(status->event);
    key_func_info = user_key_get_register_info(status->param, ux_app_tws_ibrt_tws_link_connected(), key_reg_event);
    user_key_func_proc(status->param, key_reg_event, key_func_info);

    return;
}


int user_key_common_handle(APP_KEY_STATUS *status, void *param)
{
    int ret = 0;

	TRACE(2, "%s %d",__func__,status->event);
#ifdef CYWEE_KEY_TEST
    if (status->event == APP_KEY_EVENT_CLICK) {
        TRACE(0, "[user_key_common_handle]DEVICE_TIMER_GSENSOR STOP");
        ux_cywee_algo_detect_stop();
    }
    if (status->event == APP_KEY_EVENT_DOUBLECLICK) {
        TRACE(0, "[user_key_common_handle]DEVICE_TIMER_GSENSOR START");
        ux_cywee_algo_detect_start();
    }
#endif
#ifdef PRODUCT_LAVA
    if (status->event == APP_KEY_EVENT_LONGLONGPRESS)
    {
        if(TICKS_TO_MS(hal_sys_timer_get() - out_box_time) <= ALLOW_TO_ENTER_PAIR_TIME_MS)
        {
            if (bt_get_tws_role() != TWS_SLAVE_ROLE)
            {
                ux_bt_enter_bt_pair_event();
            }
            else
            {
                enter_pair_medium = BT_ENTER_PAIR_SYNC_START;
                app_ibrt_enter_pairing_cmd_send(&enter_pair_medium, 1);
            }
        }
        else
        {
            TRACE(2, "do not allow longpress to pair by timeout 60s");
        }
    }else if (status->event == APP_KEY_EVENT_INITLONGLONGPRESS) {
        if (bts_tws_if_is_tws_link_connected()) {
            g_user_key_press_info.local_is_press_10s = true;
            app_ibrt_customif_factory_reset_cmd_send((uint8_t *)&(g_user_key_press_info.local_is_press_10s), 1);
            user_timer_ctrl_stop((uint32_t)user_key_factory_reset);
            user_timer_ctrl_start(1000, (uint32_t)user_key_factory_reset, 0, 0, 0);
        }
    }
#else
#if !defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165)
    if (status->event == APP_KEY_EVENT_INITLONGLONGPRESS) {
        if (TWS_SLAVE_ROLE != bt_conn_get_ui_role()) {
            app_user_bt_volume_up();
            app_ibrt_sync_volume_info();
        }
    }else if(status->event == APP_KEY_EVENT_RAMPAGECLICK) {
        app_dut_mode_enter();
    }else if(status->event == APP_KEY_EVENT_LONGLONGPRESS) {
        if (TWS_SLAVE_ROLE != bt_conn_get_ui_role()) { 
            app_user_bt_volume_down();
            app_ibrt_sync_volume_info();
        }
    }
#endif
#endif
	TRACE(1,"user_key_common_handle: %d",ret);
    return ret;
}

void at_user_key_handle(key_event key_value)
{
    APP_KEY_STATUS key_status = {APP_KEY_CODE_FN1, APP_KEY_EVENT_NONE, (ux_get_ear_side() == UX_EAR_SIDE_RIGHT) ? true : false};
    switch(key_value) {
        case KEY_CLICK_EVENT:
            key_status.event = APP_KEY_EVENT_CLICK;
            break;
        case KEY_DOUBLECLICK_EVENT:
            key_status.event = APP_KEY_EVENT_DOUBLECLICK;
            break;
        case KEY_TRIPLECLICK_EVENT:
            key_status.event = APP_KEY_EVENT_TRIPLECLICK;
            break;
        case KEY_LONGPRESS_EVENT:
            key_status.event = APP_KEY_EVENT_LONGPRESS;
            break;
        default:
            return;
            break;
    }
    user_key_ibrt_normal_ui_handle(&key_status, NULL);
}
#ifdef CYWEE_ALGO
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
#define KEY_FOLLOW_SENSOR //按键跟随声道自适应
#include "gsensor.h" 
#endif
#endif

//按键功能回调函数
void user_key_ibrt_normal_ui_handle(APP_KEY_STATUS *status, void *param)
{
    uint8_t device_id = ux_bt_audio_get_device_for_user_action();
    struct BT_DEVICE_T *curr_device = ux_bt_get_device(device_id);
    TRACE(0,"%s %d,%d,%d",__func__, status->code, status->event,ux_tws_get_ibrt_role(&curr_device->remote));
    status->param = (ux_get_ear_side() == UX_EAR_SIDE_RIGHT) ? true : false;
#if defined(CYWEE_ALGO) && defined(KEY_FOLLOW_SENSOR)
    u8 gside = gsensor_side_local_get();
    if(CYWEE_SIDE_LEFT == gside || CYWEE_SIDE_RIGHT == gside)
        status->param = (gside == CYWEE_SIDE_RIGHT) ? true : false;
#endif

#if defined(PRODUCT_PM136)
    //产测按键测试
    if(touch_test_isRun)
    {
        factory_touch_test(status->event);
    }    
    // ota过程中禁止按键功能
    if(ux_app_protocol_manager_ota_is_in_progress())
    {
        TRACE(0,"%s OTA prohibits buttons",__func__);
        return;
    }
    if(ux_get_ear_inbox_local_state()) {
        TRACE(0, "[%s]ear in box", __func__);
        return;
    }
#endif

#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
    if (!(status->event == APP_KEY_EVENT_INITLONGLONGPRESS
        || status->event == APP_KEY_EVENT_LONGLONGPRESS)) {
        if(ux_get_ear_inbox_local_state()) {
            TRACE(0, "[%s]ear in box", __func__);
            return;
        }

        TRACE(0, "%s onearstate  %d-%d", __func__, ux_get_ear_wear_local_state(), audio_get_app_wear_check());
        if (!ux_get_ear_wear_local_state() && audio_get_app_wear_check()) { //开启佩戴检测，并且出耳状态
            TRACE(0, "out ear return key");
            return;
        }
    }
#endif

    if(user_key_common_handle(status, param) == 1) {
        return;
    }
    
    TRACE(0, "user_key_ibrt_normal_ui_handle");

    if (IBRT_SLAVE == ux_tws_get_ibrt_role(&curr_device->remote))
    {
        ux_app_ibrt_if_keyboard_notify_v2(&curr_device->remote, status, param);
    }
    else
    {
        user_key_connected_Master_handle(status,param);
    }


}

void user_key_at_volume_up(void)
{
    send_key_event(HAL_KEY_CODE_FN1, HAL_KEY_EVENT_INITLONGLONGPRESS);
}

void user_key_at_volume_down(void)
{
    send_key_event(HAL_KEY_CODE_FN1, HAL_KEY_EVENT_LONGLONGPRESS);
}

/******************************************************************/
//外设触摸模块函数
/******************************************************************/
//按键功能注册
static void user_key_ibrt_handle_init(void)
{
    app_key_handle_clear();
    for (uint8_t i = 0; i < ARRAY_SIZE(user_app_ibrt_key_handle_cfg); i++) {
        app_key_handle_registration(&user_app_ibrt_key_handle_cfg[i]);
    }
}

static void user_key_handle_registration(void)
{
#if defined(IBRT)
    user_key_ibrt_handle_init();
#else
    uint8_t i = 0;
    TRACE(1,"%s",__func__);

    app_key_handle_clear();
    for (i = 0; i < (sizeof(user_app_key_handle_cfg) / sizeof(APP_KEY_HANDLE)); i++) {
        app_key_handle_registration(&user_app_key_handle_cfg[i]);
    }
#endif
}

key_fun_value user_key_userdata_val_to_key_val(uint8_t val)
{
	uint32_t key_val = 0x0;
	TRACE(1,"honor_double:%d", val);
	switch (val) {
		case WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION:
		case WEARSDK_OFF_NOISE_REDUCTION:
		case WEARSDK_PASSTHROUGH_OFF:
		case WEARSDK_PASSTHROUGH_NOISE_REDUCTION:
			key_val |= KEY_ANC;
			break;
		case WEARSDK_NONE:
			key_val = KEY_FUNC_NONE;
			break;
		case WEARSDK_SIRI:
			key_val |= KEY_VOICE_ASSIST;
			break;
		case WEARSDK_PLAY_PAUSE:
			key_val |= KEY_PLAY_PAUSE;
			break;
		case WEARSDK_FORWARD_SONG:
			key_val |= KEY_NEXT_MUSIC;
			break;
		case WEARSDK_BACK_SONG:
			key_val |= KEY_LAST_MUSIC;
			break;
		case WEARSDK_VOLUME_UP:
			key_val |= KEY_VOLUME_UP;
			break;
		case WEARSDK_VOLUME_DOWN:
			key_val |= KEY_VOLUME_DOWN;
			break;
		case WEARSDK_KEEP_VOLUME_UP:
			key_val |= KEY_VOLUME_UP;
			break;
		case WEARSDK_KEEP_VOLUME_DOWN:
			key_val |= KEY_VOLUME_DOWN;
			break;
		case WEARSDK_NT_NEWS_WIDGET:
			key_val |= KEY_NEWS_WIDGET;
			break;
        case WEARSDK_DYNAMIC_SOUND:
            key_val |= KEY_DYNAMIC_SOUND;
            break;
        case WEARSDK_WAKE_UP_AI:
            key_val |= KEY_WAKE_UP_AI;
            break;
        case WEARSDK_GAME_MODE:
            key_val |= KEY_MUSIC_GAME;
            break;
        case WEARSDK_SYRROND_SWITCH:
            key_val |= KEY_SYRROND_SWITCH;
            break;
		default:
			TRACE(1,"keyvalerr");
			return KEY_FUNC_INVALID;
	}
	return (key_fun_value)key_val;
}

/********************************************************
 * @brief set key mode
 * @param role:right or left; key:key type; key_val:key function
 */
void user_key_set_click_mode(user_key_ear_type role, key_event key, uint8_t app_key_val)
{

    if (key == KEY_CLICK_EVENT)
    {
        // 通话操作均要保留
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
    }
    else if (key == KEY_DOUBLECLICK_EVENT)
    {
#ifdef PRODUCT_BO1165
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
#else
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= 0x00;
#endif
    }
    else if (key == KEY_TRIPLECLICK_EVENT)
    {
#ifdef PRODUCT_BO1165
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
#else
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= 0x00;
#endif
    }

    key_fun_value key_val = user_key_userdata_val_to_key_val(app_key_val); // app_key_val(WearSdkKeyOperation枚举)
    TRACE(1, "KEY_DBG user_key_set_click_mode key_val:%d role:%d key_event:%d ", key_val, role, key);

    g_user_key_cfg.ear_role[role].key_attr[key].key_val |= key_val;
    nv_userdata_set_key_val(role, key, app_key_val);
}

void user_key_set_long_mode(user_key_ear_type role, key_event key, uint8_t app_key_val)
{
    g_user_key_cfg.ear_role[role].key_attr[key].key_val &= KEY_RESIST_ANSWER;

    key_fun_value key_val = user_key_userdata_val_to_key_val(app_key_val); // app_key_val(WearSdkKeyOperation枚举)
    TRACE(1, "KEY_DBG user_key_set_long_mode key_val:%d role:%d key_event:%d ", key_val, role, key);

    g_user_key_cfg.ear_role[role].key_attr[key].key_val |= key_val;
    nv_userdata_set_key_val(role, key, app_key_val);

#if defined(PRODUCT_PM136)
    if ((key == KEY_LONGPRESS_EVENT) && (key_val == KEY_VOLUME_UP || key_val == KEY_VOLUME_DOWN)) {
        g_user_key_cfg.ear_role[role].key_attr[KEY_EVENT_REPEAT_EVNET].key_val = key_val;
    } else {
        g_user_key_cfg.ear_role[role].key_attr[KEY_EVENT_REPEAT_EVNET].key_val = KEY_FUNC_INVALID;
    }
#endif
}

void user_key_set_special_mode(user_key_ear_type role, key_event key, uint8_t app_key_val)
{
#ifdef PRODUCT_BO1165
        g_user_key_cfg.ear_role[role].key_attr[key].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
#else
	g_user_key_cfg.ear_role[role].key_attr[key].key_val &= 0x0;
#endif
	g_user_key_cfg.ear_role[role].key_attr[key].key_val |= user_key_userdata_val_to_key_val(app_key_val);
    nv_userdata_set_key_val(role, key, app_key_val);
}

void user_key_set_key_rsp(user_key_ear_type role, key_event key,user_key_rsp_type rsp){
    g_user_key_cfg.ear_role[role].key_attr[key].key_rsp = rsp;
#if defined(PRODUCT_BO1165)
    nv_userdata_set_key_rsp(role, key, rsp);
#endif
}

#if (!defined(PRODUCT_PM136) && !defined(PRODUCT_BO1165))
static void user_key_honor_params_load(void)
{
	key_fun_value key_val = KEY_FUNC_INVALID;
#ifdef PRODUCT_LAVA
	TRACE(0,"%s", __func__);
	//左耳双击按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_DOUBLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
    }

	//右耳双击按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_DOUBLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
    }

	//左耳三击
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_TRIPLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_RESERVE_HUNG_UP | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
    }

	//右耳三击
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_TRIPLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_RESERVE_HUNG_UP | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
    }

	//左耳长按按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_LONGPRESS_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
    }

	//右耳长按按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_LONGPRESS_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
    }
#else
	//左耳双击按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_DOUBLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
    }

	//右耳双击按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_DOUBLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_3WAY_INCALLING_RESERVE_ANSWER;
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
    }

	//左耳三击
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_TRIPLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_HUNG_UP | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
    }

	//右耳三击
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_TRIPLECLICK_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_HUNG_UP | KEY_DIAL_HUNG_UP;
	    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
    }

	//左耳长按按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_LONGPRESS_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
    }

	//右耳长按按键
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_LONGPRESS_EVENT));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER;
	    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
    }

	//左耳单击后长按
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_EVENT_REPEAT_EVNET));	//单击后长按为repeat事件
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
    }

	//右耳单击后长按
	key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_EVENT_REPEAT_EVNET));
    if(key_val != KEY_FUNC_INVALID)
    {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
    }
#endif
}
#endif

static void user_key_baseus_params_load(void)
{
    key_fun_value key_val = KEY_FUNC_INVALID;
#ifdef PRODUCT_PM136
    // 左单击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_CLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_CLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_CLICK_EVENT].key_val |= key_val;

    // 右单击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_CLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_CLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_CLICK_EVENT].key_val |= key_val;

    // 左双击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_DOUBLECLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= 0x00;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

    // 右双击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_DOUBLECLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= 0x00;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

    // 左三击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_TRIPLECLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= 0x00;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

    // 右三击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_TRIPLECLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= 0x00;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

    // 左长按
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_LONGPRESS_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
#if defined(PRODUCT_PM136)
    if ((key_val == KEY_VOLUME_UP) || (key_val == KEY_VOLUME_DOWN)) {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
    } else {
        g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val = KEY_FUNC_INVALID;
    }
#endif

    // 右长按
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_LONGPRESS_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= KEY_RESIST_ANSWER;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val |= key_val;
#if defined(PRODUCT_PM136)
    if ((key_val == KEY_VOLUME_UP) || (key_val == KEY_VOLUME_DOWN)) {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
    } else {
        g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_EVENT_REPEAT_EVNET].key_val = KEY_FUNC_INVALID;
    }
#endif
#else
    user_key_rsp_type key_rsp = NOT_RESPONDED;

    // 左单击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_CLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_CLICK_EVENT].key_val &= 0;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(LEFT_KEY, KEY_CLICK_EVENT);
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_CLICK_EVENT].key_rsp = key_rsp;

    // 右单击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_CLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_CLICK_EVENT].key_val &= 0;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(RIGHT_KEY, KEY_CLICK_EVENT);
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_CLICK_EVENT].key_rsp = key_rsp;

    // 左双击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_DOUBLECLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER|KEY_HUNG_UP|KEY_DIAL_HUNG_UP;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(LEFT_KEY, KEY_DOUBLECLICK_EVENT);
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_rsp = key_rsp;

    // 右双击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_DOUBLECLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER|KEY_HUNG_UP|KEY_DIAL_HUNG_UP;;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(RIGHT_KEY, KEY_DOUBLECLICK_EVENT);
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_DOUBLECLICK_EVENT].key_rsp = key_rsp;

    // 左三击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_TRIPLECLICK_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_ANSWER|KEY_HUNG_UP|KEY_DIAL_HUNG_UP;;
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(LEFT_KEY, KEY_TRIPLECLICK_EVENT);
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_rsp = key_rsp;

    // 右三击
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_TRIPLECLICK_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_ANSWER|KEY_HUNG_UP|KEY_DIAL_HUNG_UP;;
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(RIGHT_KEY, KEY_TRIPLECLICK_EVENT);
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_TRIPLECLICK_EVENT].key_rsp = key_rsp;

    // 左长按
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(LEFT_KEY, KEY_LONGPRESS_EVENT));
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= 0;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(LEFT_KEY, KEY_LONGPRESS_EVENT);
    g_user_key_cfg.ear_role[LEFT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_rsp = key_rsp;

    // 右长按
    key_val = user_key_userdata_val_to_key_val(nv_userdata_get_key_val(RIGHT_KEY, KEY_LONGPRESS_EVENT));
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_val &= 0;

    key_rsp = (user_key_rsp_type)nv_userdata_get_key_rsp(RIGHT_KEY, KEY_LONGPRESS_EVENT);
    g_user_key_cfg.ear_role[RIGHT_KEY].key_attr[KEY_LONGPRESS_EVENT].key_rsp = key_rsp;
#endif
}

static void user_key_default_func_load(void)
{
    osMutexWait((osMutexId)user_key_cfg_mutex, osWaitForever);

    g_user_key_cfg = g_user_key_default_cfg;

    osMutexRelease((osMutexId)user_key_cfg_mutex);
}

static void user_key_function_load_init(void)
{
    user_key_default_func_load();
    APP_LOG_DBG(0, "user_key_function_load_init");
    // ux_app_protocol_manager_printf_user_key_info();
#if defined(PRODUCT_PM136) || defined(PRODUCT_BO1165)
    user_key_baseus_params_load();
    APP_LOG_DBG(0, "user_key_baseus_params_load");
    // ux_app_protocol_manager_printf_user_key_info();
#endif
}

void user_key_function_init(void)
{
    user_key_handle_registration();
    user_key_function_load_init();
}

void app_reset_factory_default_cfg_gesture(void)
{
#ifdef PRODUCT_BO1165
    user_key_set_click_mode(LEFT_KEY, KEY_DOUBLECLICK_EVENT, WEARSDK_PLAY_PAUSE);
    user_key_set_click_mode(RIGHT_KEY, KEY_DOUBLECLICK_EVENT, WEARSDK_PLAY_PAUSE);
    user_key_set_click_mode(LEFT_KEY, KEY_TRIPLECLICK_EVENT, WEARSDK_BACK_SONG);
    user_key_set_click_mode(RIGHT_KEY, KEY_TRIPLECLICK_EVENT, WEARSDK_FORWARD_SONG);
#else
    user_key_set_click_mode(LEFT_KEY, KEY_CLICK_EVENT, WEARSDK_PLAY_PAUSE);
    user_key_set_click_mode(RIGHT_KEY, KEY_CLICK_EVENT, WEARSDK_PLAY_PAUSE);
    user_key_set_long_mode(LEFT_KEY, KEY_LONGPRESS_EVENT, WEARSDK_VOLUME_DOWN);
    user_key_set_long_mode(RIGHT_KEY, KEY_LONGPRESS_EVENT, WEARSDK_VOLUME_UP);
    user_key_set_click_mode(LEFT_KEY, KEY_DOUBLECLICK_EVENT, WEARSDK_FORWARD_SONG);
    user_key_set_click_mode(RIGHT_KEY, KEY_DOUBLECLICK_EVENT, WEARSDK_FORWARD_SONG);
    user_key_set_click_mode(LEFT_KEY, KEY_TRIPLECLICK_EVENT, WEARSDK_BACK_SONG);
    user_key_set_click_mode(RIGHT_KEY, KEY_TRIPLECLICK_EVENT, WEARSDK_BACK_SONG);
#endif
}
#endif

