
#ifdef MASS_DATA_DOT_ENABLED
#include "system.h"
#include "mass_data_dot.h"
#include "cqueue.h"
#include "cmsis_os.h"
#include "string.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "flash_config.h"
#include "adapter_audio.h"
#ifdef PRODUCT_NT24232
#define MASS_DATA_FLASH_SIZE        4096
#define MASS_DATA_ITEM_SIZE   ((MASS_DATA_FLASH_SIZE - 8)/sizeof(MASS_DATA_ITEM))
#elif defined(PRODUCT_NT24241)
#define MASS_DATA_FLASH_SIZE        2048
#define MASS_DATA_ITEM_SIZE   (MASS_DATA_FLASH_SIZE/sizeof(MASS_DATA_ITEM))
#else
#define MASS_DATA_FLASH_SIZE        4096
#define MASS_DATA_ITEM_SIZE   ((MASS_DATA_FLASH_SIZE - 8)/sizeof(MASS_DATA_ITEM))
#endif

typedef struct{
    uint32_t index;
    MASS_DATA_ITEM mass_datas[MASS_DATA_ITEM_SIZE];
}MASS_DATA_STORAGE_T;

static MASS_DATA_STORAGE_T mass_data_storage = {0};

void mass_data_dot_add_event_info(const uint8_t evtId,const uint8_t info1,const uint8_t info2,const uint8_t info3)
{
    MASS_EVENT_ITEM e_item = {0};
    e_item.EventID = evtId;
    e_item.Info1 = info1;
    e_item.Info2 = info2;
    e_item.Info3 = info3;
    mass_data_dot_add_item(e_item);
}

void mass_data_dot_add_event_info_no_time(const uint8_t evtId,const uint8_t info1,const uint8_t info2,const uint8_t info3, int info4)
{
    MASS_EVENT_ITEM e_item = {0};
    e_item.EventID = evtId;
    e_item.Info1 = info1;
    e_item.Info2 = info2;
    e_item.Info3 = info3;
    mass_data_dot_add_item_no_time(e_item, info4);
}

void mass_data_dot_add_item(MASS_EVENT_ITEM e_item)
{
    MASS_DATA_ITEM d_item = {0};
    TRACE(1,"%s: EventID %d,Info1 %d, Info2 %d, Info3 %d.",__func__,e_item.EventID,e_item.Info1, e_item.Info2, e_item.Info3);
    d_item.FrameHead = 0xa5;
    d_item.Timestamp = GET_CURRENT_MS();
    d_item.e_item = e_item;
    mass_data_storage.mass_datas[mass_data_storage.index] = d_item;

    if(++mass_data_storage.index >= MASS_DATA_ITEM_SIZE)
    {
        mass_data_storage.index = 0;
        // user_timer_ctrl_start(500, (uint32_t)mass_data_dot_flush_data, 0, 0, 0);
    }
}

void mass_data_dot_add_item_no_time(MASS_EVENT_ITEM e_item, int info)
{
    MASS_DATA_ITEM d_item = {0};
    TRACE(1,"%s: EventID %d,Info1 %d, Info2 %d, Info3 %d Info4 %d.",__func__,e_item.EventID,e_item.Info1, e_item.Info2, e_item.Info3,  (info & 0xffffff));
    d_item.Timestamp = (info & 0xffffff);
	d_item.FrameHead = 0xa5;
    d_item.e_item = e_item;
    mass_data_storage.mass_datas[mass_data_storage.index] = d_item;

    if(++mass_data_storage.index >= MASS_DATA_ITEM_SIZE)
    {
        mass_data_storage.index = 0;
        // user_timer_ctrl_start(500, (uint32_t)mass_data_dot_flush_data, 0, 0, 0);
    }
}

void mass_data_dot_init(void)
{
    uint8_t res = 0;

    flash_config_mass_data_init();
    res = flash_config_mass_data_read((uint8_t*)&mass_data_storage, sizeof(MASS_DATA_STORAGE_T));
    TRACE(0, "mass_data_dot_init, %d", res);
    TRACE(1, "mass_data_dot_init index %d\n", mass_data_storage.index);
    if(mass_data_storage.index >= MASS_DATA_ITEM_SIZE)
    {
        mass_data_storage.index = 0;
    }
    // for(uint16_t i = 0; i <= MASS_DATA_ITEM_SIZE; i++)
    // {
    //     uint8_t *data_ptr = NULL;
    //     data_ptr = (uint8_t*)&mass_data_storage.mass_datas[i];
    //     DUMP8("%02x ", data_ptr, 8);
    // }
    // user_timer_ctrl_start(3000, (uint32_t)mass_data_dot_test, 0, 0, 0);
}

void mass_data_dot_flush_data(void)
{
    uint8_t res = 0;
    res = flash_config_mass_data_write((uint8_t*)&mass_data_storage, sizeof(MASS_DATA_STORAGE_T));
    TRACE(0, "mass_data_dot_flush_data, %d", res);
}


int mass_data_dot_get_vaild_dataLen(void)
{
    int vaild_cnt = 0;
    for(uint32_t i = 0; i < MASS_DATA_ITEM_SIZE; i++)
    {
        if(mass_data_storage.mass_datas[i].FrameHead == 0xa5)
        {
            vaild_cnt++;
        }
    }
    return (vaild_cnt*sizeof(MASS_DATA_ITEM));
}

MASS_DATA_ITEM* mass_data_dot_get_vaild_data(void)
{
    for(uint32_t i = 0; i < MASS_DATA_ITEM_SIZE; i++)
    {
        if(mass_data_storage.mass_datas[i].FrameHead == 0xa5)
        {
             return &mass_data_storage.mass_datas[i];
        }
    }
    return NULL;
}

void mass_data_dot_test(void)
{
    static uint8_t cnt;
    MASS_EVENT_ITEM e_item;
    e_item.EventID = cnt;
    e_item.Info1 = cnt;
    e_item.Info2 = cnt;
    e_item.Info3 = cnt;
    cnt += 3;
    mass_data_dot_add_item(e_item);
    user_timer_ctrl_start(2000, (uint32_t)mass_data_dot_test, 0, 0, 0);
}

//seq err dot
void mass_data_seq_err_dot(void)
{
    uint8_t seq_err_info = 0;
    uint32_t codec_type = adapter_audio_get_codec_type();
    
    switch(codec_type)
    {
        case USER_MUSIC_FORMAT_AAC:
            seq_err_info = EVENT_INFO3_BT_BLOCK_SEQ_ERROR_AAC;
            break;
        case USER_MUSIC_FORMAT_SBC:
            seq_err_info = EVENT_INFO3_BT_BLOCK_SEQ_ERROR_SBC;
            break;
        case USER_MUSIC_FORMAT_LDAC:
            seq_err_info = EVENT_INFO3_BT_BLOCK_SEQ_LDAC;
            break;
        default:
            TRACE(0, "[%s]Unknown codec type: %d", __func__, codec_type);
            return;
    }
    
    mass_data_dot_add_event_info(EVENT_ID_DSP, EVENT_INFO1_AUDIO_QUALITY_STATISTICS, EVENT_INFO2_BT_BLOCK_SEQ_ERROR, seq_err_info);
}


//audio quality dot
void mass_data_audio_quality_dot(void)
{
    uint8_t audio_quality_info = 0;
    uint32_t codec_type = adapter_audio_get_codec_type();

    switch (codec_type)
    {
        case USER_MUSIC_FORMAT_AAC:
            audio_quality_info = EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_AAC;
            break;
        case USER_MUSIC_FORMAT_SBC:
            audio_quality_info = EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_SBC;
            break;
        case USER_MUSIC_FORMAT_LDAC:
            audio_quality_info = EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_LDAC;
            break;
        default:
            TRACE(0, "[%s]Unknown codec type: %d", __func__, codec_type);
            return;
    }

    mass_data_dot_add_event_info(EVENT_ID_DSP, EVENT_INFO1_AUDIO_QUALITY_STATISTICS, EVENT_INFO2_BT_KQI_AUDIO_QUALITY_UNDERFLOW, audio_quality_info);
}

//codec type dot
void mass_data_codec_type_dot(void)
{
    mass_data_dot_add_event_info(EVENT_ID_DSP, EVENT_INFO1_CODEC, EVENT_INFO2_CODEC_LDAC, 0);
}

//fir delect dot
void mass_data_fir_delect_dot(bool status)
{
    uint8_t fir_delect_info = 0;
    if (status)
    {
        fir_delect_info = EVENT_INFO2_ANC_ADAPT_REAL_TIME_SUCCEE;
    }
    else
    {
        fir_delect_info = EVENT_INFO2_ANC_ADAPT_REAL_TIME_FAIL;
    }
    mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_ANC_ADAPT_REAL_TIME, fir_delect_info, 0);
}

#endif










