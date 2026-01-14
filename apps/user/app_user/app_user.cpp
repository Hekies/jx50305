#include "app_user.h"
#include "device_adapter.h"
#include "user_debug.h"
#include "flash_config.h"
#include "ux_main.h"
#include "ux_key.h"
#include "audio_anc.h"
#include "ux_bt.h"
#include "app_at_flash.h"
#include "bt.h"
#include "tws_msg_sync.h"
#include "system.h"
#include "ux_app_protocol_manager.h"
#ifdef PRODUCT_BO1165
#include "ux_tone.h"
#endif
#if defined(PRODUCT_PM136)
#include "hal_codec.h"
#include "app_bt.h"
#include "adapter_audio.h"
#include "app_user.h"
#endif

// #define CUSTOM_EQ_DEBUG_LOG
#ifdef PRODUCT_NT24232
#define EQ_MODE_DEFAULT     (0)
#elif PRODUCT_NT24241
#define EQ_MODE_DEFAULT     (3)
#elif PRODUCT_LAVA
#define EQ_MODE_DEFAULT     (3)
#elif PRODUCT_PM136
#define EQ_MODE_DEFAULT     (13)
#elif PRODUCT_BO1165
#define EQ_MODE_DEFAULT     (7)
#define AUDIO_DYNAMIC_EQ_DEFAULT_SWITCH (AUDIO_DYNAMIC_EQ_SWITCH_OFF) //初始默认动态eq开关
#else
#define EQ_MODE_DEFAULT     (3)
#endif

#define DYNAMIC_LEVEL_DEFAULT   (0x02)
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
#define AUDIO_DOLBY_MODE_DEFAULT (AUDIO_DOLBY_MODE_CLOSE)     // 初始默认的杜比模式
#define AUDIO_DOLBY_SUB_MODE_DEFAULT (AUDIO_DOLBY_MODE_MUSIC) // 初始默认的杜比子模式
#endif
#define NOTIFY_APP_DEFAULT SWITCH_OFF

void app_user_data_default_cfg(void);

const APP_IIR_CFG_CUSTOM_T audio_eq_hw_dac_iir_cfg_custom = {
    .num = 8,
    .gain = 0,
    .param = {
        {1,  0.0,   100, 1.0},
        {1,  0.0,  200,  1.0},
        {1,  0.0,   400,  1.0},
        {1,  0.0,   800, 1.0},
        {1,  0.0,  1000,  1.0},
        {1,  0.0,   3000,  1.0},
        {1,  0.0,   6000, 1.0},
        {1,  0.0,  10000,  1.0},
    }
};

userdata_record_type_t user_data;
userdata_sync_type_t userdata_sync_p;
odm_factory_record_type_t odm_factory_data;
pcba_factory_record_type_t pcba_factory_data;
static bool find_left_ear_status = false;
static bool find_right_ear_status = false;

static uint8_t clear_data_flag = 0;
static uint8_t read_sn_data[17] = {0};
void app_user_flash_init(void)
{
    USER_FALSH_RET_T res;
    res = user_flash_init((uint8_t *)(&user_data), sizeof(userdata_record_type_t));
    if (app_user_flash_faclog_get()) {
        user_log_init();
    }
    USER_DUMP8("0x%02X ", (uint8_t *)(&user_data), sizeof(userdata_record_type_t));
    USER_TRACE(0, "app_user_flash_init, %d", (uint8_t)res);
#ifdef USER_CAPSENSOR_CFG
    app_user_flash_offset_calib();
#endif
}

void app_factory_flash_init(void)
{
    USER_FALSH_RET_T res = USERFLASH_RET_OK;

    res = pcba_factory_flash_init((uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));
    DUMP8("0x%02X ", (uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));
    USER_DUMP8("0x%02X ", (uint8_t *)(&pcba_factory_data), sizeof(pcba_factory_record_type_t));
    USER_TRACE(0, "pcba_factory_flash_init, %d", (uint8_t)res);
    if(pcba_factory_data.ear_tx_power == 0 || pcba_factory_data.ear_tx_power == 0xFF)
    {
        pcba_factory_data.ear_tx_power = ux_bt_tx_power_init_value();
    }

    res = odm_factory_flash_init((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    DUMP8("0x%02X ", (uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    USER_DUMP8("0x%02X ", (uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    USER_TRACE(0, "app_odm_factory_flash_init, %d", (uint8_t)res);
}

char* app_odm_facotry_get_sn(void)
{
    char sn_default[17] = "1234567890123456";

    if ((0xFF == odm_factory_data.ear_sn[0]) && (0xFF == odm_factory_data.ear_sn[1]) && (0xFF == odm_factory_data.ear_sn[SN_LENTH-1])) {
        memcpy((uint8_t*)&read_sn_data, sn_default, sizeof(sn_default));
    } else {
        memcpy((uint8_t*)&read_sn_data, odm_factory_data.ear_sn, SN_LENTH);
    }
    read_sn_data[16] = '\0';

    return (char*)read_sn_data;
}

bool app_odm_facotry_get_market_region_is_india(void)
{
    return (0x05 == odm_factory_data.market_region);
}

COMMU_COLOUR_T commu_get_colour_handle(void)
{
#ifdef PRODUCT_NT24241
    COMMU_COLOUR_T colour = BLUE_COLOUR;    //241默认蓝色
#else
	COMMU_COLOUR_T colour = BLACK_COLOUR;  
#endif
    if (odm_factory_data.ear_color >= BLACK_COLOUR && odm_factory_data.ear_color < RRESERVED_COLOUR) {
        colour = (COMMU_COLOUR_T)odm_factory_data.ear_color;  //获取取耳机颜色
        return colour;
    } else {
        return colour;
    }
}

#ifdef USER_CAPSENSOR_CFG
void app_odm_factory_set_offset(int offset0, int offset1)
{
    odm_factory_record_type_t user_odm_factory_data= {0};
    odm_factory_flash_read((uint8_t *)(&user_odm_factory_data), sizeof(odm_factory_record_type_t));

    user_odm_factory_data.factory_wear_offset0 = offset0;
    user_odm_factory_data.factory_wear_offset1 = offset1;

    USER_TRACE(0, "app_odm_factory_set_offset offset0: %d offset1 %d", user_odm_factory_data.factory_wear_offset0, user_odm_factory_data.factory_wear_offset1);
    odm_factory_flash_write((uint8_t *)(&user_odm_factory_data), sizeof(odm_factory_record_type_t));
}

int app_odm_factory_baseline_value_write_to_flash(uint32_t* baseline_value_p, uint32_t* baseline_value_n)
{
    if (baseline_value_p == NULL || baseline_value_n == NULL)
    {
        USER_TRACE(0, "baseline_value error");
        return -1;
    }
    odm_factory_flash_read((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
    memcpy(odm_factory_data.baseline_value_p, baseline_value_p,sizeof(odm_factory_data.baseline_value_p));
    memcpy(odm_factory_data.baseline_value_n, baseline_value_n,sizeof(odm_factory_data.baseline_value_n));
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));

    return 0;
}

void app_odm_factory_baseline_value_reset(void)
{
    uint8_t i = 0;
    for (i = 0; i < 8; i++)
    {
        odm_factory_data.baseline_value_p[i] |= 0xFFFFFFFF;
    }
    for (i = 0; i < 4; i++)
    {
        odm_factory_data.baseline_value_n[i] |= 0xFFFFFFFF;
    }
    odm_factory_flash_write((uint8_t *)(&odm_factory_data), sizeof(odm_factory_record_type_t));
}

void app_user_data_offset_save(int offset0, int offset1)
{
    user_data.capsensor_offset.capsensor_offset0 = offset0;
    user_data.capsensor_offset.capsensor_offset1 = offset1;
    app_user_flash_refresh();
}
//UI层调用此接口，不从flash中读取
void app_user_odm_factory_get_offset(int* offset0, int* offset1)
{
    *offset0 = odm_factory_data.factory_wear_offset0;
    *offset1 = odm_factory_data.factory_wear_offset1;

    USER_TRACE(0, "app_user_odm_factory_get_offset offset0: %d offset1 %d", odm_factory_data.factory_wear_offset0, odm_factory_data.factory_wear_offset1);
}

void app_user_flash_offset_calib(void)
{
    int factory_offset0 = 0, factory_offset1 = 0;
    app_user_odm_factory_get_offset(&factory_offset0, &factory_offset1);
    //user区没有offset数据且factory区有产测数据
    if ((user_data.capsensor_offset.capsensor_offset0 == (int)0xFFFFFFFF || user_data.capsensor_offset.capsensor_offset1 == (int)0xFFFFFFFF) && \
        (factory_offset0 != (int)0xFFFFFFFF && factory_offset1 != (int)0xFFFFFFFF))
    {
        user_data.capsensor_offset.capsensor_offset0 = factory_offset0;
        user_data.capsensor_offset.capsensor_offset1 = factory_offset1;
    }
}

void app_user_get_init_data(int *offset0, int *offset1, uint32_t *baseline_p, uint32_t *baseline_n)
{
    if (offset0 == NULL || offset1 == NULL || baseline_p == NULL || baseline_n == NULL) {
        USER_TRACE(0, "app_user_get_init_data val err return");
    }
    *offset0 = user_data.capsensor_offset.capsensor_offset0;
    *offset1 = user_data.capsensor_offset.capsensor_offset1;
	memcpy(baseline_p, odm_factory_data.baseline_value_p,sizeof(odm_factory_data.baseline_value_p));
	memcpy(baseline_n, odm_factory_data.baseline_value_n,sizeof(odm_factory_data.baseline_value_n));
}
#endif

void app_user_flash_refresh(void)
{
    USER_FALSH_RET_T res;
    DUMP8("0x%02X ", (uint8_t *)(&user_data), sizeof(userdata_record_type_t));
    USER_DUMP8("0x%02X ", (uint8_t *)(&user_data), sizeof(userdata_record_type_t));
    res = write_flash_user_data_with_bakup((uint8_t *)(&user_data), sizeof(userdata_record_type_t));
    USER_TRACE(0, "app_user_flash_refresh, %d", (uint8_t)res);
}

#define FACTORY_LOG_ON_VALUE 0xA5
void app_user_flash_faclog_set(bool mode)
{
    if (mode) {
        if (user_data.factory_log != FACTORY_LOG_ON_VALUE) {
            user_log_init();
        }
        user_data.factory_log = FACTORY_LOG_ON_VALUE;
    } else {
        user_data.factory_log = 0xFF;
    }
    app_user_flash_refresh();
}

bool app_user_flash_faclog_get(void)
{
    if (user_data.factory_log == FACTORY_LOG_ON_VALUE) {
        return true;
    } else {
        return false;
    }
}

void app_user_init(void)
{
    USER_TRACE(0, "app_user_init");
    app_user_flash_init();
    app_factory_flash_init();
    app_user_data_default_cfg();
    device_msg_init();
    ux_main_init();
    device_init();
}

void app_user_deinit(void)
{
    USER_TRACE(0, "app_user_deinit");
    if (clear_data_flag) {
        return;
    }
    app_user_flash_refresh();
}

void app_user_clear_all_data(void)
{
    uint8_t shipmode_value = 0;
    CAPSENSOR_OFFSET_DATA_T capsensor_offset;
    uint8_t factory_log;
    uint8_t factory_rest_need_notify;
    uint8_t box_level;
    memcpy(&shipmode_value, &user_data.ux_enter_shipmode, sizeof(user_data.ux_enter_shipmode));
    memcpy(&capsensor_offset, &user_data.capsensor_offset, sizeof(user_data.capsensor_offset));
    memcpy(&factory_log, &user_data.factory_log, sizeof(user_data.factory_log));
    memcpy(&box_level, &user_data.box_level, sizeof(user_data.box_level));
    factory_rest_need_notify = user_data.factory_rest_need_notify;
    memset(&user_data, 0xFF, sizeof(user_data));
    memcpy(&user_data.ux_enter_shipmode, &shipmode_value, sizeof(user_data.ux_enter_shipmode));
    memcpy(&user_data.capsensor_offset, &capsensor_offset, sizeof(user_data.capsensor_offset));
    memcpy(&user_data.factory_log, &factory_log, sizeof(user_data.factory_log));
    memcpy(&user_data.box_level, &box_level, sizeof(user_data.box_level));
    user_data.factory_rest_need_notify = factory_rest_need_notify; // 保留这个标志位

    app_user_flash_refresh();
    clear_data_flag = 1;

#if defined(PRODUCT_BO1165)
    if(user_data.toneLanguage == 0xff)
        user_data.toneLanguage = ux_tone_language_default_get();
    if(user_data.toneVol == 0xff)
        user_data.toneVol = ux_tone_volume_default_get();
#endif
}

uint8_t nv_userdata_get_key_val(uint8_t role, uint8_t key)
{
    APP_LOG_DBG(0, "nv_userdata_get_key_val role %d key %d", role, key);

    if (role == LEFT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left_click:%d ", user_data.left_click);
                return user_data.left_click;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left_double:%d ", user_data.left_double);
                return user_data.left_double;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left_triple:%d ", user_data.left_triple);
                return user_data.left_triple;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left_longpress:%d ", user_data.left_longpress);
                return user_data.left_longpress;
            case KEY_EVENT_REPEAT_EVNET:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left_click_and_press:%d ", user_data.left_click_and_press);
                return user_data.left_click_and_press;
            default:
                APP_LOG_DBG(0, "nv_userdata_get_key_val left keyvalerr");
                return WEARSDK_NONE;
        }
    }
    else if (role == RIGHT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right_click:%d ", user_data.right_click);
                return user_data.right_click;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right_double:%d ", user_data.right_double);
                return user_data.right_double;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right_triple:%d ", user_data.right_triple);
                return user_data.right_triple;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right_longpress:%d ", user_data.right_longpress);
                return user_data.right_longpress;
            case KEY_EVENT_REPEAT_EVNET:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right_click_and_press:%d ", user_data.right_click_and_press);
                return user_data.right_click_and_press;
            default:
                APP_LOG_DBG(0, "nv_userdata_get_key_val right keyvalerr");
                return WEARSDK_NONE;
        }
    }

    APP_LOG_DBG(0, "nv_userdata_get_key_val invalid role: %d", role);
    return WEARSDK_NONE;
}

void nv_userdata_set_key_val(uint8_t role, uint8_t key, uint8_t app_key_val)
{
    if (role == LEFT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left_click:%d", app_key_val);
                user_data.left_click = app_key_val;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left_double:%d", app_key_val);
                user_data.left_double = app_key_val;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left_triple:%d", app_key_val);
                user_data.left_triple = app_key_val;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left_longpress:%d", app_key_val);
                user_data.left_longpress = app_key_val;
                break;
            case KEY_EVENT_REPEAT_EVNET:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left_click_and_press:%d", app_key_val);
                user_data.left_click_and_press = app_key_val;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_set_key_val left keyvalerr");
                break;
        }
    }
    else if (role == RIGHT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right_click:%d", app_key_val);
                user_data.right_click = app_key_val;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right_double:%d", app_key_val);
                user_data.right_double = app_key_val;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right_triple:%d", app_key_val);
                user_data.right_triple = app_key_val;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right_longpress:%d", app_key_val);
                user_data.right_longpress = app_key_val;
                break;
            case KEY_EVENT_REPEAT_EVNET:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right_click_and_press:%d", app_key_val);
                user_data.right_click_and_press = app_key_val;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_set_key_val right keyvalerr");
                break;
        }
    }
    return;
}

#if defined(PRODUCT_BO1165)
uint8_t nv_userdata_get_key_rsp(uint8_t role, uint8_t key)
{
    if (role == LEFT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp left_click_rsp:%d", user_data.left_click_rsp);
                return user_data.left_click_rsp;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp left_double_rsp:%d", user_data.left_double_rsp);
                return user_data.left_double_rsp;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp left_triple_rsp:%d", user_data.left_triple_rsp);
                return user_data.left_triple_rsp;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp left_longpress_rsp:%d", user_data.left_longpress_rsp);
                return user_data.left_longpress_rsp;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp left keyvalerr");
                break;
        }
    }
    else if (role == RIGHT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp right_click_rsp:%d", user_data.right_click_rsp);
                return user_data.right_click_rsp;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp right_double_rsp:%d", user_data.right_double_rsp);
                return user_data.right_double_rsp;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp right_triple_rsp:%d", user_data.right_triple_rsp);
                return user_data.right_triple_rsp;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp right_longpress_rsp:%d", user_data.right_longpress_rsp);
                return user_data.right_longpress_rsp;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_get_key_rsp right keyvalerr");
                break;
        }
    }
    return NOT_RESPONDED;
}

void nv_userdata_set_key_rsp(uint8_t role, uint8_t key, uint8_t app_key_rsp)
{
    if (role == LEFT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp left_click_rsp:%d", app_key_rsp);
                user_data.left_click_rsp = app_key_rsp;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp left_double_rsp:%d", app_key_rsp);
                user_data.left_double_rsp = app_key_rsp;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp left_triple_rsp:%d", app_key_rsp);
                user_data.left_triple_rsp = app_key_rsp;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp left_longpress_rsp:%d", app_key_rsp);
                user_data.left_longpress_rsp = app_key_rsp;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp left keyvaler invalid");
                break;
        }
    }
    else if (role == RIGHT_KEY)
    {
        switch (key)
        {
            case KEY_CLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp right_click_rsp:%d", app_key_rsp);
                user_data.right_click_rsp = app_key_rsp;
                break;
            case KEY_DOUBLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp right_double_rsp:%d", app_key_rsp);
                user_data.right_double_rsp = app_key_rsp;
                break;
            case KEY_TRIPLECLICK_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp right_triple_rsp:%d", app_key_rsp);
                user_data.right_triple_rsp = app_key_rsp;
                break;
            case KEY_LONGPRESS_EVENT:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp right_longpress_rsp:%d", app_key_rsp);
                user_data.right_longpress_rsp = app_key_rsp;
                break;
            default:
                APP_LOG_DBG(0, "nv_userdata_set_key_rsp right keyvaler invalid");
                break;
        }
    }
}
#endif

/*按键键值默认值设置*/
void app_user_key_default_cfg(void)
{
    if (user_data.left_click == 0xFF || user_data.left_double == 0xFF || user_data.left_triple == 0xFF || user_data.left_longpress == 0xFF \
        || user_data.right_click == 0xFF || user_data.right_double == 0xFF || user_data.right_triple == 0xFF || user_data.right_longpress == 0xFF)
    {
#ifdef PRODUCT_LAVA
        user_data.right_double = WEARSDK_PLAY_PAUSE;
        user_data.right_triple = WEARSDK_BACK_SONG;
        user_data.right_longpress = WEARSDK_PASSTHROUGH_NOISE_REDUCTION;
        user_data.right_click_and_press = WEARSDK_SIRI;
        user_data.left_double = WEARSDK_PLAY_PAUSE;
        user_data.left_triple = WEARSDK_FORWARD_SONG;
        user_data.left_longpress = WEARSDK_PASSTHROUGH_NOISE_REDUCTION;
        user_data.left_click_and_press = WEARSDK_SIRI;
#elif defined(PRODUCT_PM136)
        user_data.left_click = WEARSDK_PLAY_PAUSE;
        user_data.left_double = WEARSDK_FORWARD_SONG;
        user_data.left_triple = WEARSDK_BACK_SONG;
        user_data.left_longpress = WEARSDK_VOLUME_DOWN;

        user_data.right_click = WEARSDK_PLAY_PAUSE;
        user_data.right_double = WEARSDK_FORWARD_SONG;
        user_data.right_triple = WEARSDK_BACK_SONG;
        user_data.right_longpress = WEARSDK_VOLUME_UP;
#elif defined(PRODUCT_BO1165)
        user_data.left_click = WEARSDK_NONE;
        user_data.left_double = WEARSDK_PLAY_PAUSE;
        user_data.left_triple = WEARSDK_BACK_SONG;
        user_data.left_longpress = WEARSDK_NONE;

        user_data.right_click = WEARSDK_NONE;
        user_data.right_double = WEARSDK_PLAY_PAUSE;
        user_data.right_triple = WEARSDK_FORWARD_SONG;
        user_data.right_longpress = WEARSDK_NONE;

        user_data.left_click_rsp = RESPONDED;
        user_data.left_double_rsp = RESPONDED;
        user_data.left_triple_rsp = RESPONDED;
        user_data.left_longpress_rsp = RESPONDED;

        user_data.right_click_rsp = RESPONDED;
        user_data.right_double_rsp = RESPONDED;
        user_data.right_triple_rsp = RESPONDED;
        user_data.right_longpress_rsp = RESPONDED;
#endif
    }
}

bool nv_userdata_get_connect_type(void)
{
    return user_data.connect_type;
}

void nv_userdata_set_connect_type(uint8_t en)
{
	user_data.connect_type = en;
}

uint8_t nv_userdata_get_restory_factory(void)
{
	return user_data.restore_factory;
}

void nv_userdata_set_restory_factory(uint8_t status)
{
	user_data.restore_factory = status;
}

void app_user_capsensor_offset_save(int offset0, int offset1)
{
    user_data.capsensor_offset.capsensor_offset0 = offset0;
    user_data.capsensor_offset.capsensor_offset1 = offset1;
}

void app_user_capsensor_offset0_save(int offset0)
{
    user_data.capsensor_offset.capsensor_offset0 = offset0;
}

void app_user_capsensor_offset1_save(int offset1)
{
    user_data.capsensor_offset.capsensor_offset1 = offset1;
}

uint8_t app_user_get_find_left_status(void)
{
	return find_left_ear_status;
}

void app_user_set_find_left_status(uint8_t status)
{
	find_left_ear_status = status;
}

uint8_t app_user_get_find_right_status(void)
{
	return find_right_ear_status;
}

void app_user_set_find_right_status(uint8_t status)
{
	find_right_ear_status = status;
}

//设置nv eq
void app_user_nv_set_audio_cfg(APP_AUDIO_CFG_E cfg, uint8_t *data, uint16_t length)
{
    switch (cfg) {
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
        case APP_AUDIO_DOLBY:
        {
            user_data.dobly_mode = (uint8_t)*data;
            APP_LOG_DBG(0, "app_user_nv_set_audio_cfg update dobly_mode:%d", user_data.dobly_mode);

            if (user_data.dobly_mode != AUDIO_DOLBY_MODE_CLOSE)
            {
                user_data.dolby_sub_mode = user_data.dobly_mode;
                APP_LOG_DBG(0, "app_user_nv_set_audio_cfg update dolby_sub_mode:%d", user_data.dolby_sub_mode);
            }
            break;
        }
#endif
#ifdef PRODUCT_BO1165
        case APP_AUDIO_DYNAMIC_EQ:
            user_data.dynamic_eq_switch = (uint8_t)*data;
            break;
#endif
#ifdef PRODUCT_PM136
        case APP_AUDIO_LOW_POWER:
            user_data.ux_low_power_mode = (uint8_t)*data;
            break;
        case APP_AUDIO_CYWEE_ALGO:
            user_data.cywee_algo_flag = (uint8_t)*data;
            break;
        case APP_CALL_INCREASE:
            user_data.call_increase_flag = (uint8_t)*data;
            break;
#endif
        case APP_AUDIO_CHECK_EAR:
            user_data.check_in_out_flag = (uint8_t)*data;
            break;
        case APP_AUDIO_EQ:
            user_data.eq_mode = (uint8_t)*data;
            break;
        case APP_AUDIO_DYNAMIC_ONOFF:
            user_data.dynamic_onff = (uint8_t)*data;
            break;
        case APP_AUDIO_DYNAMIC_LEVEL:
            user_data.dynamic_level = (uint8_t)*data;
            break;
        case APP_AUDIO_VIRTUAL:
            user_data.surrond_switch = (uint8_t)*data;
            break;
        case APP_AUDIO_HIRSE:
            user_data.hires_codec_mode = (uint8_t)*data;
            break;
#ifdef SDK_WITH_USER_PROGRAM
        case APP_AUDIO_DYNAMIC:
            user_data.dynamic_audio_mode = (uint8_t)*data;
            break;
#endif
#ifndef DELETE_NOUSE_FUNCDATA
        case APP_AUDIO_ANC_MODE_SINGLE:
            user_data.anc_mode_single = (uint8_t)*data;
            break;
        case APP_AUDIO_ANC_MODE_DOUBLE:
            user_data.anc_mode_double = (uint8_t)*data;
            break;
        case APP_AUDIO_ANC_ON_LEVEL:
            user_data.anc_on_mode_level = (uint8_t)*data;
            break;
        case APP_AUDIO_ANC_LIST:
            user_data.anc_mode_list = (uint8_t)*data;
            break;
#endif
        /*
        1165项目客户特殊要求，所有eq类型都要传递数据，所以把所有eq都当做自定义eq来传递
        并且其不需要获取当前eq类型，所以直接将所有eq模式都设置为自定义模式
        */
        case APP_AUDIO_CUSTOM_EQ:
            user_data.eq_mode = EQ_MODE_CUSTOM;
            memcpy(&user_data.custom_eq.num, data, sizeof(APP_IIR_CFG_CUSTOM_T));
#ifdef CUSTOM_EQ_DEBUG_LOG
            USER_TRACE(2,"EQ--:num:%d, gain:%d", user_data.custom_eq.num, (int32_t)(user_data.custom_eq.gain * 10));
            for (uint8_t i = 0; i < user_data.custom_eq.num; i++) {
                USER_TRACE(2,"EQ--:type:%d, gain:%d fc:%d Q:%d", 
                (uint8_t)user_data.custom_eq.param[i].type, 
                (int32_t)(user_data.custom_eq.param[i].gain*10),
                (uint32_t)user_data.custom_eq.param[i].fc,
                (int32_t)(user_data.custom_eq.param[i].Q * 10));
            }
#endif
            break;
#ifndef DELETE_NOUSE_FUNCDATA
#ifdef VOICE_ASSIST_FF_FIR_LMS
	    case APP_AUDIO_FIR:
            user_data.fir_cfg_exit = (uint8_t)*data;
            break;
	    case APP_AUDIO_FIR_COEF:
            memcpy(&user_data.fir_coef, data, length);
            break;
#endif
#endif
#ifdef PRODUCT_BO1165
        case APP_TONE_LANGUAGE:
            user_data.toneLanguage = (uint8_t)*data;
            break;
        case APP_TONE_VOL:
            user_data.toneVol = (uint8_t)*data;
            break;
#endif
        default:
            break;
    }
}

uint8_t app_user_nv_get_audio_cfg(APP_AUDIO_CFG_E cfg, uint8_t *data, uint16_t length)
{
    switch (cfg) {
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
        case APP_AUDIO_DOLBY:               return user_data.dobly_mode;
#endif
#ifdef PRODUCT_BO1165
        case APP_AUDIO_DYNAMIC_EQ:          return user_data.dynamic_eq_switch;
#endif
#ifdef PRODUCT_PM136
        case APP_AUDIO_LOW_POWER:           return user_data.ux_low_power_mode;
        case APP_AUDIO_CYWEE_ALGO:          return user_data.cywee_algo_flag;
        case APP_CALL_INCREASE:             return user_data.call_increase_flag;
#endif
        case APP_AUDIO_CHECK_EAR:           return user_data.check_in_out_flag;
        case APP_AUDIO_EQ:                  return user_data.eq_mode;
        case APP_AUDIO_DYNAMIC_ONOFF:       return user_data.dynamic_onff;
        case APP_AUDIO_DYNAMIC_LEVEL:       return user_data.dynamic_level;
        case APP_AUDIO_VIRTUAL:             return user_data.surrond_switch;
#ifdef SDK_WITH_USER_PROGRAM
        case APP_AUDIO_DYNAMIC:                 return user_data.dynamic_audio_mode;
#endif
        case APP_AUDIO_HIRSE:               return user_data.hires_codec_mode;
#ifndef DELETE_NOUSE_FUNCDATA
        case APP_AUDIO_ANC_MODE_SINGLE:     return user_data.anc_mode_single;
        case APP_AUDIO_ANC_MODE_DOUBLE:     return user_data.anc_mode_double;
        case APP_AUDIO_ANC_ON_LEVEL:        return user_data.anc_on_mode_level;
        case APP_AUDIO_ANC_LIST:            return user_data.anc_mode_list;
#endif
        case APP_AUDIO_CUSTOM_EQ:
            memcpy(data, &user_data.custom_eq, length);
#ifdef CUSTOM_EQ_DEBUG_LOG
            USER_TRACE(2,"GET EQ--:num:%d, gain:%d", user_data.custom_eq.num, (int32_t)(user_data.custom_eq.gain * 10));
            for (uint8_t i = 0; i < user_data.custom_eq.num; i++) {
                USER_TRACE(2,"GET EQ--:type:%d, gain:%d fc:%d Q:%d", 
                (uint8_t)user_data.custom_eq.param[i].type, 
                (int32_t)(user_data.custom_eq.param[i].gain*10),
                (uint32_t)user_data.custom_eq.param[i].fc,
                (int32_t)(user_data.custom_eq.param[i].Q * 10));
            }
#endif
            break;
#ifndef DELETE_NOUSE_FUNCDATA
#ifdef VOICE_ASSIST_FF_FIR_LMS
	    case APP_AUDIO_FIR:                 return user_data.fir_cfg_exit;
	    case APP_AUDIO_FIR_COEF:
            memcpy(data, &user_data.fir_coef, length);
            break;
#endif
#endif
#ifdef PRODUCT_BO1165
        case APP_TONE_LANGUAGE:
            return user_data.toneLanguage;
            break;
        case APP_TONE_VOL:
            return user_data.toneVol;
            break;
#endif
        default:
            break;
    }

    return 0;
}

#ifdef APS_ENABLE
#ifndef DELETE_NOUSE_FUNCDATA
NV_APS_CONFIG_T *app_user_nv_get_aps_config(void)
{
    return &user_data.aps_config;
}
#endif
#endif

void app_user_audio_default_cfg(void)
{
#if defined(PRODUCT_PM136)
    user_data.check_in_out_flag = (0xFF == user_data.check_in_out_flag) ? SWITCH_OFF : user_data.check_in_out_flag;
    user_data.cywee_algo_flag = (0xFF == user_data.cywee_algo_flag) ? SWITCH_ON : user_data.cywee_algo_flag;
    user_data.call_increase_flag = (0xFF == user_data.call_increase_flag) ? SWITCH_OFF : user_data.call_increase_flag; //通话人声增强默认关闭
#else
    user_data.check_in_out_flag = (0xFF == user_data.check_in_out_flag) ? 1 : user_data.check_in_out_flag;
#endif
#ifdef PRODUCT_NT24241
    user_data.eq_mode = ((0xFF == user_data.eq_mode) || (0x00 == user_data.eq_mode)) ? EQ_MODE_DEFAULT : user_data.eq_mode;
#else
    user_data.eq_mode = (0xFF == user_data.eq_mode) ? EQ_MODE_DEFAULT : user_data.eq_mode;
#endif
    user_data.dynamic_onff = (0xFF == user_data.dynamic_onff) ? SWITCH_ON : user_data.dynamic_onff;
    user_data.dynamic_level = (0xFF == user_data.dynamic_level) ? DYNAMIC_LEVEL_DEFAULT : user_data.dynamic_level;
    user_data.surrond_switch = (0xFF == user_data.surrond_switch) ? SWITCH_OFF : user_data.surrond_switch;
#if defined(SDK_WITH_USER_PROGRAM) && defined(PRODUCT_BO1165)
    user_data.dynamic_audio_mode = (0xFF == user_data.dynamic_audio_mode) ? AUDIO_DYNAMIC_MODE_BASS : user_data.dynamic_audio_mode;
#endif
#if defined(PRODUCT_PM136)
    user_data.dynamic_audio_mode = (0xFF == user_data.dynamic_audio_mode) ? AUDIO_DYNAMIC_MODE_BALANCE : user_data.dynamic_audio_mode;
#endif
    user_data.hires_codec_mode = (0xFF == user_data.hires_codec_mode) ? HIRSE_CODE_AAC : user_data.hires_codec_mode;
    if (user_data.custom_eq.num == 0xFF && user_data.custom_eq.param[0].type == 0xFF && user_data.custom_eq.param[2].type == 0xff) {
        memcpy(&user_data.custom_eq, &audio_eq_hw_dac_iir_cfg_custom, sizeof(APP_IIR_CFG_CUSTOM_T));
    }
#ifndef DELETE_NOUSE_FUNCDATA
#ifndef PRODUCT_LAVA 
    user_data.anc_mode_single = (0xFF == user_data.anc_mode_single) ? USER_ANC_MODE_THROUGH : user_data.anc_mode_single;
    user_data.anc_mode_double = (0xFF == user_data.anc_mode_double) ? USER_ANC_MODE_STRONG : user_data.anc_mode_double;
    user_data.anc_on_mode_level = ((0xFF == user_data.anc_on_mode_level) || (0x00 == user_data.anc_on_mode_level)) ? USER_ANC_MODE_STRONG : user_data.anc_on_mode_level;
    user_data.anc_mode_list = ((0xFF == user_data.anc_mode_list) || (0x00 == user_data.anc_mode_list)) ? WEARSDK_PASSTHROUGH_NOISE_REDUCTION : user_data.anc_mode_list; //anc 切换列表
#else  //PRODUCT_LAVA
    user_data.anc_mode_single = (0xFF == user_data.anc_mode_single) ? USER_ANC_MODE_OFF : user_data.anc_mode_single;
    user_data.anc_mode_double = (0xFF == user_data.anc_mode_double) ? USER_ANC_MODE_STRONG : user_data.anc_mode_double;
    user_data.anc_on_mode_level = USER_ANC_MODE_STRONG;
    user_data.anc_mode_list = WEARSDK_OFF_NOISE_REDUCTION;
#endif
#ifdef VOICE_ASSIST_FF_FIR_LMS
    user_data.fir_cfg_exit = (0xFF == user_data.fir_cfg_exit) ? 0 : user_data.fir_cfg_exit;
    if (0 == user_data.fir_cfg_exit) {
        memset(&user_data.fir_coef, 0, sizeof(user_data.fir_coef));
    }
#endif
#ifdef APS_ENABLE
    if ((0xFF == user_data.aps_config.aps_data_blob[0]) && (0xFF == user_data.aps_config.aps_data_blob[100])
     && (0xFF == user_data.aps_config.aps_data_blob[200]) && (0xFF == user_data.aps_config.aps_data_blob[300])) {
        memset(&user_data.aps_config, 0, sizeof(NV_APS_CONFIG_T));
    }
#endif
#endif

#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    user_data.dobly_mode = (0xFF == user_data.dobly_mode) ? AUDIO_DOLBY_MODE_DEFAULT : user_data.dobly_mode;
    // user_data.dolby_sub_mode = (0xFF == user_data.dolby_sub_mode) ? AUDIO_DOLBY_SUB_MODE_DEFAULT : user_data.dolby_sub_mode;
    user_data.dolby_sub_mode = (AUDIO_DOLBY_MODE_MOVIE == user_data.dolby_sub_mode) ? AUDIO_DOLBY_MODE_MOVIE : AUDIO_DOLBY_SUB_MODE_DEFAULT;
    APP_LOG_DBG(0, "app_user_audio_default_cfg, dobly_mode:%d, dolby_sub_mode:%d", user_data.dobly_mode, user_data.dolby_sub_mode);
#endif
#ifdef PRODUCT_BO1165
    user_data.dynamic_eq_switch = (0xFF == user_data.dynamic_eq_switch) ? AUDIO_DYNAMIC_EQ_DEFAULT_SWITCH : user_data.dynamic_eq_switch;
#endif
    user_data.factory_rest_need_notify = (0xFF == user_data.factory_rest_need_notify) ? NOTIFY_APP_DEFAULT : user_data.factory_rest_need_notify;
#ifdef PRODUCT_PM136
    user_data.ux_low_power_mode = (0xFF == user_data.ux_low_power_mode) ? LOW_POWER_OFF : user_data.ux_low_power_mode;
#endif

#if defined(PRODUCT_BO1165)
    if(user_data.toneLanguage == 0xff)
        user_data.toneLanguage = ux_tone_language_default_get();
    if(user_data.toneVol == 0xff)
        user_data.toneVol = ux_tone_volume_default_get();
#endif
}

void app_user_connect_default_cfg(void)
{
	if(user_data.connect_type == 0xff)
	{
#ifdef PRODUCT_BO1165
        user_data.connect_type = 1; // 默认开启双连接
#elif defined(PRODUCT_PM136)
        user_data.connect_type = 1; // 默认开启双连接
#else
        user_data.connect_type = 0; // 默认单连接
#endif
	}
}

#ifdef DUMP_NORMAL_LOG

void app_userdata_set_log_dump_status(uint8_t status)
{
	user_data.log_dump_status = status;
}

uint8_t app_userdata_get_log_dump_status(void)
{
	return user_data.log_dump_status;
}

void app_userdata_set_log_dump_level(uint8_t level)
{
	user_data.log_dump_level = level;
}

uint8_t app_userdata_get_log_dump_level(void)
{
	return user_data.log_dump_level;
}

void app_userdata_set_log_dump_module(uint8_t module)
{
	user_data.log_dump_module = module;
}

uint8_t app_userdata_get_log_dump_module(void)
{
	return user_data.log_dump_module;
}

void app_user_log_dump_default_cfg(void)
{
    if ((0xFF == user_data.log_dump_status) ) {
        user_data.log_dump_status = 0; //off (default set)
        user_data.log_dump_level = 4; //4:information (default set) 
        user_data.log_dump_module = 0; //0:all (default set)
    }
}
#endif

#if defined(PRODUCT_PM136)
#if defined(CYWEE_ALGO)
void app_user_ux_cywee_side_default_cfg(void)
{
    if (user_data.ux_cywee_local_side == 0xff) {
        if (ux_get_ear_side() == UX_EAR_SIDE_RIGHT) {
            user_data.ux_cywee_local_side = CYWEE_SIDE_RIGHT;
            user_data.ux_cywee_peer_side = CYWEE_SIDE_LEFT;
        } else {
            user_data.ux_cywee_local_side = CYWEE_SIDE_LEFT;
            user_data.ux_cywee_peer_side = CYWEE_SIDE_RIGHT;
        }
    }
}
#endif
#endif

void app_user_data_default_cfg(void)
{
    app_user_key_default_cfg();
    app_user_audio_default_cfg();
#ifdef DUMP_NORMAL_LOG
    app_user_log_dump_default_cfg();
#endif
    audio_sound_algorithms_init();
	app_user_connect_default_cfg();
}

//10s
void app_user_10s_handle(void)
{
    // USER_TRACE(1, "%s, %d", __func__, __LINE__);
    device_process_10s();
#ifdef ANC_ENABLE
    audio_anc_mode_print_log();
#endif
    user_audio_mode_print_log();
}

#ifdef A2DP_LDAC_ON
void nv_userdata_check_ladc_mode(void)
{
	if(user_data.hires_codec_mode != userdata_sync_p.hires_codec_mode)
	{
		if(userdata_sync_p.hires_codec_mode == 2) //ldac
		{
			TRACE(1,"*sync nv_userdata_check_ladc_mode, ladc init\n");
			user_data.hires_codec_mode = userdata_sync_p.hires_codec_mode;
			for(int i =0; i< BT_DEVICE_NUM; i++)
			{
				a2dp_codec_ldac_init(i);
			}

		}else  //not ldac
		{
			TRACE(1,"*sync nv_userdata_check_ladc_mode, ladc de init\n");
			user_data.hires_codec_mode = userdata_sync_p.hires_codec_mode;
			for(int i =0; i< BT_DEVICE_NUM; i++)
			{
				a2dp_codec_ldac_deinit(i);
			}
		}
	}else
	{
		TRACE(1,"*sync nv_userdata_check_ladc_mode, same\n");
	}
}
#endif

void nv_userdata_sync_key_param(void)
{
    APP_LOG_DBG(0, "nv_userdata_sync_key_param \n");
    // 同步单击
    if (user_data.left_click != userdata_sync_p.left_click)
    {
        user_data.left_click = userdata_sync_p.left_click;
        user_key_set_click_mode(LEFT_KEY, KEY_CLICK_EVENT, user_data.left_click);
    }

    if (user_data.right_click != userdata_sync_p.right_click)
    {
        user_data.right_click = userdata_sync_p.right_click;
        user_key_set_click_mode(RIGHT_KEY, KEY_CLICK_EVENT, user_data.right_click);
    }

    //同步双击
	if(user_data.left_double != userdata_sync_p.left_double)
	{
		user_data.left_double = userdata_sync_p.left_double;
		user_key_set_click_mode(LEFT_KEY, KEY_DOUBLECLICK_EVENT, user_data.left_double);
	}
	if(user_data.right_double != userdata_sync_p.right_double)
	{
		user_data.right_double = userdata_sync_p.right_double;
		user_key_set_click_mode(RIGHT_KEY, KEY_DOUBLECLICK_EVENT, user_data.right_double);
	}
	//同步三击
	if(user_data.left_triple != userdata_sync_p.left_triple)
	{
		user_data.left_triple = userdata_sync_p.left_triple;
		user_key_set_click_mode(LEFT_KEY, KEY_TRIPLECLICK_EVENT, user_data.left_triple);
	}
	if(user_data.right_triple != userdata_sync_p.right_triple)
	{
		user_data.right_triple = userdata_sync_p.right_triple;
		user_key_set_click_mode(RIGHT_KEY, KEY_TRIPLECLICK_EVENT, user_data.right_triple);
	}
	//同步长按
	if(user_data.left_longpress != userdata_sync_p.left_longpress)
	{
		user_data.left_longpress = userdata_sync_p.left_longpress;
		user_key_set_long_mode(LEFT_KEY, KEY_LONGPRESS_EVENT, user_data.left_longpress);
#ifdef ANC_ENABLE
		audio_anc_set_anc_key_type(user_data.left_longpress);
#endif
	}
	if(user_data.right_longpress != userdata_sync_p.right_longpress)
	{
		user_data.right_longpress = userdata_sync_p.right_longpress;
		user_key_set_long_mode(RIGHT_KEY, KEY_LONGPRESS_EVENT, user_data.right_longpress);
#ifdef ANC_ENABLE
		audio_anc_set_anc_key_type(user_data.right_longpress);
#endif
	}
	//同步单击+长按
	if(user_data.left_click_and_press != userdata_sync_p.left_click_and_press)
	{
		user_data.left_click_and_press = userdata_sync_p.left_click_and_press;
		user_key_set_special_mode(LEFT_KEY, KEY_EVENT_REPEAT_EVNET, user_data.left_click_and_press);
	}
	if(user_data.right_click_and_press != userdata_sync_p.right_click_and_press)
	{
		user_data.right_click_and_press = userdata_sync_p.right_click_and_press;
		user_key_set_special_mode(RIGHT_KEY, KEY_EVENT_REPEAT_EVNET, user_data.right_click_and_press);
	}

#if defined(PRODUCT_BO1165)
    //同步单击是否响应生效
    if(user_data.left_click_rsp != userdata_sync_p.left_click_rsp)
    {
        user_data.left_click_rsp = userdata_sync_p.left_click_rsp;
        user_key_set_key_rsp(LEFT_KEY, KEY_CLICK_EVENT,(user_key_rsp_type)user_data.left_click_rsp);
    }
    if(user_data.right_click_rsp != userdata_sync_p.right_click_rsp)
    {
        user_data.right_click_rsp = userdata_sync_p.right_click_rsp;
        user_key_set_key_rsp(RIGHT_KEY, KEY_CLICK_EVENT,(user_key_rsp_type)user_data.right_click_rsp);
    }
    //同步双击是否响应生效
	if(user_data.left_double_rsp != userdata_sync_p.left_double_rsp)
	{
		user_data.left_double_rsp = userdata_sync_p.left_double_rsp;
		user_key_set_key_rsp(LEFT_KEY, KEY_DOUBLECLICK_EVENT,(user_key_rsp_type)user_data.left_double_rsp);
	}
	if(user_data.right_double_rsp != userdata_sync_p.right_double_rsp)
	{
		user_data.right_double_rsp = userdata_sync_p.right_double_rsp;
		user_key_set_key_rsp(RIGHT_KEY, KEY_DOUBLECLICK_EVENT,(user_key_rsp_type)user_data.right_double_rsp);
	}
    //同步三击是否响应生效
	if(user_data.left_triple_rsp != userdata_sync_p.left_triple_rsp)
	{
		user_data.left_triple_rsp = userdata_sync_p.left_triple_rsp;
		user_key_set_key_rsp(LEFT_KEY, KEY_TRIPLECLICK_EVENT,(user_key_rsp_type)user_data.left_triple_rsp);
	}
	if(user_data.right_triple_rsp != userdata_sync_p.right_triple_rsp)
	{
		user_data.right_triple_rsp = userdata_sync_p.right_triple_rsp;
		user_key_set_key_rsp(RIGHT_KEY, KEY_TRIPLECLICK_EVENT,(user_key_rsp_type)user_data.right_triple_rsp);
	}
    //同步长按是否响应生效
	if(user_data.left_longpress_rsp != userdata_sync_p.left_longpress_rsp)
	{
		user_data.left_longpress_rsp = userdata_sync_p.left_longpress_rsp;
		user_key_set_key_rsp(LEFT_KEY, KEY_LONGPRESS_EVENT,(user_key_rsp_type)user_data.left_longpress_rsp);
	}
	if(user_data.right_longpress_rsp != userdata_sync_p.right_longpress_rsp)
	{
		user_data.right_longpress_rsp = userdata_sync_p.right_longpress_rsp;
		user_key_set_key_rsp(RIGHT_KEY, KEY_LONGPRESS_EVENT,(user_key_rsp_type)user_data.right_longpress_rsp);
	}
#endif
}

static void nv_userdata_sync_multipoint_mode(void)
{
    USER_TRACE(0, "APP_DBG MULTIPOINT nv_userdata_sync_multipoint_mode \n");
    if (user_data.connect_type != userdata_sync_p.connect_type)
    {
        if (userdata_sync_p.connect_type)
        {
            USER_TRACE(0, "APP_DBG MULTIPOINT nv_userdata_sync_multipoint_mode open \n");
        }
        else
        {
            USER_TRACE(0, "APP_DBG MULTIPOINT nv_userdata_sync_multipoint_mode close \n");
        }
        nv_userdata_set_connect_type(userdata_sync_p.connect_type);
    }
    else
    {
        USER_TRACE(0, "APP_DBG MULTIPOINT nv_userdata_sync_multipoint_mode same \n");
    }
}

//同步数据到peer
void copy_sync_to_peer(void)
{
    userdata_sync_p.left_click = user_data.left_click;
    userdata_sync_p.right_click = user_data.right_click;
	userdata_sync_p.left_double = user_data.left_double;
	userdata_sync_p.right_double = user_data.right_double;
	userdata_sync_p.left_triple = user_data.left_triple;
	userdata_sync_p.right_triple = user_data.right_triple;
	userdata_sync_p.left_longpress = user_data.left_longpress;	
	userdata_sync_p.right_longpress = user_data.right_longpress;
	userdata_sync_p.left_click_and_press = user_data.left_click_and_press;
	userdata_sync_p.right_click_and_press = user_data.right_click_and_press;
#if defined(PRODUCT_BO1165)
    userdata_sync_p.left_click_rsp = user_data.left_click_rsp;
    userdata_sync_p.right_click_rsp = user_data.right_click_rsp;
    userdata_sync_p.left_double_rsp = user_data.left_double_rsp;
    userdata_sync_p.right_double_rsp = user_data.right_double_rsp;
    userdata_sync_p.left_triple_rsp = user_data.left_triple_rsp;
    userdata_sync_p.right_triple_rsp = user_data.right_triple_rsp;
    userdata_sync_p.left_longpress_rsp = user_data.left_longpress_rsp;
    userdata_sync_p.right_longpress_rsp = user_data.right_longpress_rsp;
#endif
	userdata_sync_p.connect_type = user_data.connect_type;
	userdata_sync_p.check_in_out_flag = user_data.check_in_out_flag;
	userdata_sync_p.eq_mode = user_data.eq_mode;
	userdata_sync_p.dynamic_onff = user_data.dynamic_onff;
	userdata_sync_p.dynamic_level = user_data.dynamic_level;	
	userdata_sync_p.surrond_switch = user_data.surrond_switch;
#ifdef SDK_WITH_USER_PROGRAM
	userdata_sync_p.dynamic_audio_mode = user_data.dynamic_audio_mode;
#endif
	userdata_sync_p.hires_codec_mode = user_data.hires_codec_mode;
	userdata_sync_p.custom_eq = user_data.custom_eq;
#ifndef DELETE_NOUSE_FUNCDATA
	userdata_sync_p.anc_mode_single = user_data.anc_mode_single;
	userdata_sync_p.anc_mode_double = user_data.anc_mode_double;
	userdata_sync_p.anc_on_mode_level = user_data.anc_on_mode_level;
	userdata_sync_p.anc_mode_list = user_data.anc_mode_list;
#endif
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
	userdata_sync_p.dobly_mode = user_data.dobly_mode;
    userdata_sync_p.dolby_sub_mode = user_data.dolby_sub_mode;
    APP_LOG_DBG(0, "copy_sync_to_peer dobly_mode:%d, dolby_sub_mode:%d", userdata_sync_p.dobly_mode, userdata_sync_p.dolby_sub_mode);
#endif
#ifdef PRODUCT_BO1165
    userdata_sync_p.dynamic_eq_switch = user_data.dynamic_eq_switch;
#endif
    userdata_sync_p.factory_rest_need_notify = user_data.factory_rest_need_notify;
    userdata_sync_p.find_left_status = find_left_ear_status;
    userdata_sync_p.find_right_status = find_right_ear_status;
#if defined(PRODUCT_PM136)
    userdata_sync_p.cywee_algo_flag = user_data.cywee_algo_flag;
    userdata_sync_p.call_increase_flag = user_data.call_increase_flag;
#endif
}

//同步数据到Local
void copy_sync_to_local(void)
{
#ifndef DELETE_NOUSE_FUNCDATA
	user_data.anc_mode_single = userdata_sync_p.anc_mode_single;
	user_data.anc_mode_double = userdata_sync_p.anc_mode_double;
	user_data.anc_on_mode_level = userdata_sync_p.anc_on_mode_level;
	user_data.anc_mode_list = userdata_sync_p.anc_mode_list;
#endif
	user_data.check_in_out_flag = userdata_sync_p.check_in_out_flag;
	user_data.surrond_switch = userdata_sync_p.surrond_switch;
#ifdef SDK_WITH_USER_PROGRAM
	user_data.dynamic_audio_mode = userdata_sync_p.dynamic_audio_mode;
#endif
	user_data.eq_mode = userdata_sync_p.eq_mode;
	user_data.dynamic_onff = userdata_sync_p.dynamic_onff;
	user_data.dynamic_level = userdata_sync_p.dynamic_level;	
	user_data.custom_eq = userdata_sync_p.custom_eq;
    nv_userdata_sync_key_param();
	nv_userdata_sync_multipoint_mode();

#ifdef A2DP_LDAC_ON
    user_data.hires_codec_mode = userdata_sync_p.hires_codec_mode;
	//nv_userdata_check_ladc_mode();
#endif

#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
	user_data.dobly_mode = userdata_sync_p.dobly_mode;
    user_data.dolby_sub_mode = userdata_sync_p.dolby_sub_mode;
    APP_LOG_DBG(0, "copy_sync_to_local dobly_mode:%d, dolby_sub_mode:%d", user_data.dobly_mode, user_data.dolby_sub_mode);
#endif
#ifdef PRODUCT_BO1165
    user_data.dynamic_eq_switch = userdata_sync_p.dynamic_eq_switch;
#endif
    user_data.factory_rest_need_notify = userdata_sync_p.factory_rest_need_notify;
    // ux_app_protocol_manager_printf_user_key_info();
    find_left_ear_status = userdata_sync_p.find_left_status;
    find_right_ear_status = userdata_sync_p.find_right_status;
#if defined(PRODUCT_PM136)
    user_data.cywee_algo_flag = userdata_sync_p.cywee_algo_flag;
    user_data.call_increase_flag = userdata_sync_p.call_increase_flag;
#endif
}

userdata_sync_type_t * nv_userdata_get_sync_data(void)
{
	return &userdata_sync_p;
}

void app_user_nv_set_box_level(uint8_t box_level)
{
    user_data.box_level = box_level;
}

uint8 app_user_nv_get_box_level(void)
{
    if(user_data.box_level > 100 || user_data.box_level < 1) //盒子电量非法值判断
    {
        user_data.box_level = 0xFF;
    }
    return user_data.box_level;
}

void app_user_set_dolby_switch(bool is_switch)
{
#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
    APP_LOG_DBG(0, "app_user_set_dolby_switch: is_switch=%d, current_mode=%d, last_mode=%d",
                is_switch, user_data.dobly_mode, user_data.dolby_sub_mode);

    if (is_switch)
    {
        APP_LOG_DBG(0, "app_user_set_dolby_switch: open dolby with last_mode=%d", user_data.dolby_sub_mode);
        audio_set_dolby_mode((AUDIO_DOLBY_MODE_T)user_data.dolby_sub_mode);
    }
    else
    {
        APP_LOG_DBG(0, "app_user_set_dolby_switch: close dolby");
        audio_set_dolby_mode(AUDIO_DOLBY_MODE_CLOSE);
    }
#else
    return;
#endif
}

#if defined(PRODUCT_BO1165) || defined(PRODUCT_PM136)
bool app_user_get_dolby_switch(void)
{
    return (user_data.dobly_mode != AUDIO_DOLBY_MODE_CLOSE);
}

uint8_t app_user_get_last_dolby_mode(void)
{
    return user_data.dolby_sub_mode;
}
#endif

uint8 user_audio_get_default_cfg_eq(void)
{
    return EQ_MODE_DEFAULT;
}

bool app_user_get_factory_rest_need_notify(void)
{
    return user_data.factory_rest_need_notify;
}

void app_user_set_factory_rest_need_notify(bool notify)
{
    if (notify != user_data.factory_rest_need_notify)
    {
        user_data.factory_rest_need_notify = notify;
        APP_LOG_DBG(0, "app_user_set_factory_rest_need_notify %d", user_data.factory_rest_need_notify);
    }
}

void app_user_set_ux_enter_shipmode(bool need_shipmode)
{
    if (need_shipmode != user_data.ux_enter_shipmode) {
        user_data.ux_enter_shipmode = need_shipmode;
        APP_LOG_DBG(0, "app_user_ux_enter_shipmode %d", user_data.ux_enter_shipmode);
    }
}

uint8_t app_user_get_ux_enter_shipmode(void)
{
    return user_data.ux_enter_shipmode;
}

#if defined(PRODUCT_PM136)
#if defined(CYWEE_ALGO)
void app_user_set_cywee_local_side(uint8_t algo_side)
{
    if (algo_side == CYWEE_SIDE_FAIL || algo_side == CYWEE_SIDE_UNKNOWN || algo_side == CYWEE_SIDE_NOT_DETECT) {
        algo_side = ux_get_ear_side();
    }
    user_data.ux_cywee_local_side = algo_side;
}

uint8_t app_user_get_cywee_local_side(void)
{
    return user_data.ux_cywee_local_side;
}

void app_user_set_cywee_peer_side(uint8_t algo_side)
{
    if (algo_side == CYWEE_SIDE_FAIL || algo_side == CYWEE_SIDE_UNKNOWN || algo_side == CYWEE_SIDE_NOT_DETECT) {
        algo_side = ux_get_ear_side();
    }
    user_data.ux_cywee_peer_side = algo_side;
}

uint8_t app_user_get_cywee_peer_side(void)
{
    return user_data.ux_cywee_peer_side;
}
#endif

#define OTA_TIMEOUT_MS 6000

void app_user_ota_timerout_reset()
{
    APP_LOG_DBG(0, "%s flag %d", __func__, !ux_app_protocol_manager_ota_is_in_progress());
    if(!ux_app_protocol_manager_ota_is_in_progress())
    {
        ux_sync_power_reset(NORMAL_RESET);
    }
}

void app_user_ota_pre_operation()
{
        hal_codec_dac_mute(true);
#ifndef USER_STEREO_CFG
        if(bt_get_ibrt_tws_link_connected())
        {
            ux_bt_state_tws_send_handle(NULL, SYNC_MUTE_DAC);
        }
#endif
        app_ibrt_hfp_disconnect();
        ota_a2dp_pause();
        iot_ctrl_app_set_ear_reboot_flag(true);
        user_timer_ctrl_stop((uint32_t)app_user_ota_timerout_reset);
        user_timer_ctrl_start(OTA_TIMEOUT_MS, (uint32_t)app_user_ota_timerout_reset, 0, 0, 0);
}
#endif