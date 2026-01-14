#ifndef __APP_USER_H__
#define __APP_USER_H__

#include <stdio.h>


#ifdef __cplusplus
extern "C" {
#endif

#if defined(PRODUCT_BO1165)
#define IIR_PARAM_CUSTOM_NUM    (20)
#else
#define IIR_PARAM_CUSTOM_NUM    (8)
#endif

typedef enum {
    APP_AUDIO_INTI = 0,
    APP_AUDIO_CHECK_EAR,
    APP_AUDIO_EQ,         
    APP_AUDIO_DYNAMIC_ONOFF,
    APP_AUDIO_DYNAMIC_LEVEL,       
    APP_AUDIO_VIRTUAL,
    APP_AUDIO_HIRSE,
    APP_AUDIO_ANC_MODE_SINGLE,
    APP_AUDIO_ANC_MODE_DOUBLE,
    APP_AUDIO_ANC_ON_LEVEL,
    APP_AUDIO_ANC_LIST,	
    APP_AUDIO_CUSTOM_EQ,
#ifdef VOICE_ASSIST_FF_FIR_LMS
    APP_AUDIO_FIR,
    APP_AUDIO_FIR_COEF,
#endif
#ifdef SDK_WITH_USER_PROGRAM
    APP_AUDIO_DYNAMIC,
#endif
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
	APP_AUDIO_DOLBY,
#endif
#ifdef PRODUCT_BO1165
    APP_AUDIO_DYNAMIC_EQ,
    APP_TONE_LANGUAGE,
    APP_TONE_VOL,
#endif
#ifdef PRODUCT_PM136
    APP_AUDIO_LOW_POWER,
    APP_AUDIO_CYWEE_ALGO,
    APP_CALL_INCREASE,
#endif
    APP_AUDIO_MAX,
}APP_AUDIO_CFG_E;

typedef enum {
    SWITCH_OFF = 0,
    SWITCH_ON,
}SWITCH_ONOFF_E;

#ifdef PRODUCT_PM136
typedef enum {
    LOW_POWER_OFF = 0,
    LOW_POWER_ON,
}LOW_POWER_ONOFF_E;
#endif

typedef enum {
    HIRSE_CODE_AAC = 0,
    HIRSE_CODE_LHDC,
    HIRSE_CODE_LDAC,
}HIRSE_CODE_MODE_E;

#pragma pack(1)
typedef struct {
    uint8_t  	type;
    float       gain;
    float       fc;
    float       Q;
} APP_IIR_PARAM_T;

typedef struct {
    uint8_t num;
    float   gain;
    APP_IIR_PARAM_T param[IIR_PARAM_CUSTOM_NUM];
} APP_IIR_CFG_CUSTOM_T;
#pragma pack()

#define APS_DATA_BLOB_SIZE 465
typedef struct NV_APS_CONFIG_ST
{
    uint8_t aps_data_blob[APS_DATA_BLOB_SIZE];
} NV_APS_CONFIG_T;

typedef struct
{
    int capsensor_offset0;
    int capsensor_offset1; 
}CAPSENSOR_OFFSET_DATA_T;

#define DELETE_NOUSE_FUNCDATA
typedef struct
{
#ifndef DELETE_NOUSE_FUNCDATA
    uint8_t DateValid;
    uint8_t tws_random_num;  //工厂保存TWS组队随机数

    uint8_t charging_first_run;  //nouse, but cannot delete
#endif

    CAPSENSOR_OFFSET_DATA_T capsensor_offset;
#ifndef DELETE_NOUSE_FUNCDATA
    uint8_t left_bt_addr[6];
#endif
    /*********保存荣耀app的设置********************/
    uint8_t case_rotary;
    uint8_t case_click;

    uint8_t left_click; // 保存app设置的左耳单击
    uint8_t right_click;

    uint8_t left_double;	//保存app设置的左耳双击
    uint8_t right_double;
    uint8_t case_double;

    uint8_t left_triple;	//保存app设置的左耳三击
    uint8_t right_triple;
    uint8_t case_triple;

    uint8_t left_longpress;	//保存app设置的左耳长按
    uint8_t right_longpress;
    uint8_t case_longpress;

    uint8_t left_click_and_press;	//保存app设置的左耳单击后长按
    uint8_t right_click_and_press;
    uint8_t case_click_and_press;

#if defined(PRODUCT_BO1165)
    uint8_t left_click_rsp;	//保存app设置的左耳单击是否有效响应
    uint8_t right_click_rsp;

    uint8_t left_double_rsp;	//保存app设置的左耳双击是否有效响应
    uint8_t right_double_rsp;

    uint8_t left_triple_rsp;	//保存app设置的左耳三击是否有效响应
    uint8_t right_triple_rsp;

    uint8_t left_longpress_rsp;	//保存app设置的左耳长按是否有效响应
    uint8_t right_longpress_rsp;
#endif
    /**********************************************/
    // Huangjh 
    // unsigned int last_mode;
#ifndef DELETE_NOUSE_FUNCDATA
    uint8_t peer_addr[6];
    uint8_t battery_control_flag;
    uint8_t get_peer_addr_flag; //true: peer by box     false: peer not by box
#endif
    uint8_t	connect_type;		//连接模式,0单连接,1双连接

#if defined(PRODUCT_BO1165)
    uint8_t toneLanguage;
    uint8_t toneVol;
#else
    uint8_t case_call_double;	//充电盒旋钮通话双击
    uint8_t case_call_triple;	//充电盒旋钮通话三击	
#endif
    uint8_t capacity_peer;

    uint8_t check_in_out_flag; 		//自动检测入耳功能标志位 0关闭 1打开
    uint8_t eq_mode;				//多EQ模式
    uint8_t dynamic_onff;			//动态低音开关
    uint8_t dynamic_level;			//动态低音等级
    uint8_t surrond_switch;			//空间音频开关	
#ifdef SDK_WITH_USER_PROGRAM
    uint8_t dolby_mode;
    uint8_t dynamic_audio_mode;			    //drc模型 0关闭 1低音 2均衡
#endif
    uint8_t hires_codec_mode; 		//hires 编码格式。0 AAC 1 LHDC 2 LDAC
    APP_IIR_CFG_CUSTOM_T custom_eq;	//自定义EQ
#ifndef DELETE_NOUSE_FUNCDATA
    uint8_t anc_mode_single;		//单耳记忆模式
    uint8_t anc_mode_double;		//双耳记忆模式
    uint8_t anc_on_mode_level;		//ANC ON模式等级
    uint8_t anc_mode_list;			//anc 切换列表
    uint8_t fir_cfg_exit;			//fir参数是否存在
    int32_t fir_coef[500];
    NV_APS_CONFIG_T aps_config;		//audiodo数据
#endif
#ifdef A2DP_LDAC_ON
    uint8_t ldac_switch;            //LDAC开关
#endif
    uint8_t factory_log;
    uint8_t ux_enter_shipmode;  //倍思需求，船运标志位
    uint8_t ux_low_power_mode;
    uint8_t dynamic_eq_switch; // 动态eq开关

    uint8_t restore_factory;

#if defined(PRODUCT_PM136)
    uint8_t cywee_algo_flag;    //声道切换开关
#else
    uint8_t log_dump_status;	// nothing app用来开关日志功能 0:关闭 1:开启
#endif
    uint8_t log_dump_level;		// nothing app用来用来设置设备端log的等级 0:critical 1: error 2: warn 3:notif 4:information (default set) 5:debug 6:verbose
    uint8_t log_dump_module;	// nothing app用来表示要对设备端哪个模块进行 log 等级的操作0:all (default set) 1:driver 2: hal 3:framework 4:app 5:sdk

    uint8_t box_level;			//box电量
    bool factory_xtal_fcap_flag; //设置是否进行频偏校准
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    uint8_t dobly_mode;     // 记忆杜比模式 包含关闭/音乐/电影等
    uint8_t dolby_sub_mode; // 记忆杜比子模式 包含除了关闭外的其他模式 用于打开杜比时自动恢复至上一次的音乐或者电影模式
#endif
    uint8_t factory_rest_need_notify; // 恢厂后是否需要通知app
#if defined(PRODUCT_PM136)
    uint8_t ux_cywee_local_side;
    uint8_t ux_cywee_peer_side;
    uint8_t call_increase_flag;    //人声增强开关
#endif
}userdata_record_type_t;

//同步结构体,仅保留需要的参数
typedef struct
{
    uint8_t left_click; // 保存app设置的左耳单击
    uint8_t right_click;

    uint8_t left_double;	//保存app设置的左耳双击
    uint8_t right_double;

    uint8_t left_triple;	//保存app设置的左耳三击
    uint8_t right_triple;

    uint8_t left_longpress;	//保存app设置的左耳长按
    uint8_t right_longpress;

    uint8_t left_click_and_press;	//保存app设置的左耳单击后长按
    uint8_t right_click_and_press;

#if defined(PRODUCT_BO1165)
    uint8_t left_click_rsp;	//保存app设置的左耳单击是否有效响应
    uint8_t right_click_rsp;

    uint8_t left_double_rsp;	//保存app设置的左耳双击是否有效响应
    uint8_t right_double_rsp;

    uint8_t left_triple_rsp;	//保存app设置的左耳三击是否有效响应
    uint8_t right_triple_rsp;

    uint8_t left_longpress_rsp;	//保存app设置的左耳长按是否有效响应
    uint8_t right_longpress_rsp;
    uint8_t dynamic_eq_switch; // 同步数据中的动态eq开关
#endif

    uint8_t	connect_type;		//连接模式,0单连接,1双连接
#if defined(PRODUCT_BO1165)
    uint8_t toneLanguage;
    uint8_t toneVol;
#endif
    uint8_t check_in_out_flag; 		//自动检测入耳功能标志位 0关闭 1打开
    uint8_t eq_mode;				//多EQ模式
    uint8_t dynamic_onff;			//动态低音开关
    uint8_t dynamic_level;			//动态低音等级
    uint8_t surrond_switch;			//空间音频开关	
#ifdef SDK_WITH_USER_PROGRAM
    uint8_t dolby_mode;
    uint8_t dynamic_audio_mode;			    //drc模型 0关闭 1低音 2均衡
#endif
    uint8_t hires_codec_mode; 		//hires 编码格式。0 AAC 1 LHDC 2 LDAC
    APP_IIR_CFG_CUSTOM_T custom_eq;	//自定义EQ
#if defined(PRODUCT_PM136)
    uint8_t cywee_algo_flag;    //声道切换开关
#else
    uint8_t anc_mode_single;		//单耳记忆模式
#endif
    uint8_t anc_mode_double;		//双耳记忆模式
    uint8_t anc_on_mode_level;		//ANC ON模式等级
    uint8_t anc_mode_list;			//anc 切换列表
    uint8_t latency_mode; 			//低延迟模式
    uint8_t ble_conneted;			//ble连接状态
#ifdef A2DP_LDAC_ON
    uint8_t ldac_switch;            //LDAC开关
#endif
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    uint8_t dobly_mode;     // 记忆杜比模式 包含关闭/音乐/电影等
    uint8_t dolby_sub_mode; // 记忆杜比子模式 包含除了关闭外的其他模式 用于打开杜比时自动恢复至上一次的音乐或者电影模式
#endif
    uint8_t factory_rest_need_notify; // 恢厂后是否需要通知app

    uint8_t find_left_status;   // 查找左耳铃声状态
    uint8_t find_right_status;  // 查找右耳铃声状态
#if defined(PRODUCT_PM136)
    uint8_t call_increase_flag;    //通话人声曾强开关
#endif
}userdata_sync_type_t;

typedef enum {
    BLACK_COLOUR = 0x01,	//黑色
    WHITE_COLOUR,			//白色
    BLUE_COLOUR,			//蓝色
    BLACH_WHITE_COLOUR,		//黑白色
    RED_COLOUR,				//红色
    GREEN_DOT_COLOUR,		//绿点
    ORANGE_COLOUR,			//橙色
    YELLOW_COLOUR,			//黄色
    RRESERVED_COLOUR,		//保留
}COMMU_COLOUR_T;

typedef enum {
    INVAILD_VALUE = 0x00,
    UX_ENTER_SHIP_MODE = 0x01,
}UX_SHIPMODE_CMD;

extern userdata_record_type_t user_data;
void app_user_set_dolby_switch(bool is_switch);
#if defined(PRODUCT_PM136)
uint8_t app_user_get_last_dolby_mode(void);
#endif
#ifdef PRODUCT_BO1165
bool app_user_get_dolby_switch(void);
uint8_t app_user_get_last_dolby_mode(void);
#endif

void app_user_init(void);
void app_user_deinit(void);
void app_user_flash_refresh(void);
void app_user_clear_all_data(void);
void app_user_capsensor_offset_save(int offset0, int offset1);
void app_user_capsensor_offset0_save(int offset0);
void app_user_capsensor_offset1_save(int offset1);
void app_user_get_init_data(int *offset0, int *offset1, uint32_t *baseline_p, uint32_t *baseline_n);
void app_capsensor_offset_init(void);

void app_user_10s_handle(void);
uint8_t nv_userdata_get_key_val(uint8_t role, uint8_t key);
void nv_userdata_set_key_val(uint8_t role, uint8_t key, uint8_t app_key_val);
#if defined(PRODUCT_BO1165)
uint8_t nv_userdata_get_key_rsp(uint8_t role, uint8_t key);
void nv_userdata_set_key_rsp(uint8_t role, uint8_t key, uint8_t app_key_rsp);
#endif
uint8_t app_user_get_find_left_status(void);
void app_user_set_find_left_status(uint8_t status);
uint8_t app_user_get_find_right_status(void);
void app_user_set_find_right_status(uint8_t status);
bool nv_userdata_get_connect_type(void);
void nv_userdata_set_connect_type(uint8_t en);
uint8_t nv_userdata_get_restory_factory(void);
void nv_userdata_set_restory_factory(uint8_t status);

void app_user_nv_set_audio_cfg(APP_AUDIO_CFG_E cfg, uint8_t *data, uint16_t length);
uint8_t app_user_nv_get_audio_cfg(APP_AUDIO_CFG_E cfg, uint8_t *data, uint16_t length);
void app_user_flash_offset_calib(void);

void app_odm_factory_set_offset(int offset0, int offset1);
int app_odm_factory_baseline_value_write_to_flash(uint32_t* baseline_value_p, uint32_t* baseline_value_n);
void app_user_odm_factory_get_baseline_calue(uint32_t* baseline_value_p, uint32_t* baseline_value_n);
void app_odm_factory_baseline_value_reset(void);
void app_user_data_offset_save(int offset0, int offset1);

void app_user_odm_factory_get_offset(int* offset0, int* offset1);
void copy_sync_to_peer(void);
void copy_sync_to_local(void);
userdata_sync_type_t * nv_userdata_get_sync_data(void);
char* app_odm_facotry_get_sn(void);
bool app_odm_facotry_get_market_region_is_india(void);

#ifdef APS_ENABLE
NV_APS_CONFIG_T *app_user_nv_get_aps_config(void);
#endif
void app_user_audio_default_cfg(void);

#ifdef DUMP_NORMAL_LOG
void app_userdata_set_log_dump_status(uint8_t status);
uint8_t app_userdata_get_log_dump_status(void);
void app_userdata_set_log_dump_level(uint8_t level);
uint8_t app_userdata_get_log_dump_level(void);
void app_userdata_set_log_dump_module(uint8_t module);
uint8_t app_userdata_get_log_dump_module(void);
#endif

void app_user_nv_set_box_level(uint8_t box_level);
uint8_t app_user_nv_get_box_level(void);
COMMU_COLOUR_T commu_get_colour_handle(void);

#ifdef PRODUCT_LAVA
void user_apps_process_timer_start(void);
void user_apps_process_timer_close(void);
#endif

void app_user_flash_faclog_set(bool mode);
bool app_user_flash_faclog_get(void);
uint8_t user_audio_get_default_cfg_eq(void);

bool app_user_get_factory_rest_need_notify(void);
void app_user_set_factory_rest_need_notify(bool notify);

void app_user_set_ux_enter_shipmode(bool need_shipmode);
uint8_t app_user_get_ux_enter_shipmode(void);
#if defined(PRODUCT_PM136)
#if defined(CYWEE_ALGO)
void app_user_ux_cywee_side_default_cfg(void);
void app_user_set_cywee_local_side(uint8_t algo_side);
uint8_t app_user_get_cywee_local_side(void);
void app_user_set_cywee_peer_side(uint8_t algo_side);
uint8_t app_user_get_cywee_peer_side(void);
#endif
void app_user_ota_pre_operation(void);
#endif
#ifdef __cplusplus
}
#endif
#endif
