/***************************************************************************
 *
 * Copyright soundplus.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of soundplus.
 *
 * Use of this work is governed by a license granted by soundplus.
 * This work contains confidential and proprietary information of
 * soundplus. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "bt_sco_chain.h"
#include "speech_memory.h"
#include "speech_utils.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "audio_dump.h"
#include "app_bt_stream.h"
#include "speech_cfg.h"
#include "bt_sco_chain_cfg.h"
#include "factory_section.h"
#if defined(SCO_CP_ACCEL)
#include "hal_location.h"
#include "bt_sco_chain_cp.h"
#endif
#include "app_anc.h"
#if defined(SNDP_TX_AI_ENABLE)
#include "hal_timer.h"
#include "Soundplus_adapter.h"
#endif
#if !defined(SNDP_RX_AI_ENABLE)
#include "speech_ns.h"
#define SPEECH_TX_AEC2FLOAT_CORE 0
#define SPEECH_TX_NS2FLOAT_CORE 0
#define SPEECH_RX_NS2FLOAT_CORE 0
#endif
#if defined(SPEECH_TX_24BIT)
typedef int     SPEECH_PCM_T;
#else
typedef short   SPEECH_PCM_T;
#endif
#ifdef PRODUCT_PM136
#include "user_audio.h"
#endif

SPEECH_PCM_T *aec_echo_buf = NULL;

// Use to free buffer
static SPEECH_PCM_T *aec_echo_buf_ptr;

#define FRAME_LEN_16K  240
#define FRAME_LEN_8K  120

#if defined(SCO_OPTIMIZE_FOR_RAM)
extern uint8_t *sco_overlay_ram_buf;
extern int sco_overlay_ram_buf_len;
#endif

FrameResizeState *speech_frame_resize_st = NULL;
extern const SpeechConfig speech_cfg_default;

static SpeechConfig *speech_cfg = NULL;

#if defined(SCO_OPTIMIZE_FOR_RAM)
#undef CP_BSS_LOC
#define RAM_SCO_LOC_A(n, l)               __attribute__((section(#n "." #l)))
#define RAM_SCO_LOC(n, l)                 RAM_SCO_LOC_A(n, l)
#define CP_BSS_LOC                        RAM_SCO_LOC(.overlay_sco_cache, __LINE__)
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)
static CP_BSS_LOC float pcm_f32[240*(SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1)] = {0};
static CP_BSS_LOC float echo_f32[240] = {0};
#else
static CP_BSS_LOC float pcm_f32[240*SPEECH_CODEC_CAPTURE_CHANNEL_NUM] = {0};
static CP_BSS_LOC float echo_f32[240*SPEECH_CODEC_CAPTURE_CHANNEL_NUM] = {0};
#endif

#else
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)	
static float pcm_f32[240*(SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1)] = {0};
static float echo_f32[240] = {0};
#else
static float pcm_f32[240*SPEECH_CODEC_CAPTURE_CHANNEL_NUM] = {0};
static float echo_f32[240*SPEECH_CODEC_CAPTURE_CHANNEL_NUM] = {0};
#endif
#endif
#if 1
#include "factory_section.h"
extern uint32_t __sndkey_start[];
extern uint32_t __factory_start[];
// static uint8_t key[16] = {0};
#endif
#if !defined(SNDP_RX_AI_ENABLE)
/*--------------------RX state--------------------*/
// NS
#if defined(SPEECH_RX_NS)
SpeechNsState *speech_rx_ns_st = NULL;
#endif

#if defined(SPEECH_RX_NS2)
SpeechNs2State *speech_rx_ns2_st = NULL;
#endif

#if defined(SPEECH_RX_NS2FLOAT)
SpeechNs2FloatState *speech_rx_ns2float_st = NULL;
#endif

#if defined(SPEECH_RX_NS3)
static Ns3State *speech_rx_ns3_st = NULL;
#endif

// GAIN
#if defined(SPEECH_RX_AGC)
static AgcState *speech_rx_agc_st = NULL;
#endif

#if defined(SPEECH_RX_COMPEXP)
static MultiCompexpState *speech_rx_compexp_st = NULL;
#endif

// EQ
#if defined(SPEECH_RX_EQ)
EqState *speech_rx_eq_st = NULL;
#endif

#if defined(SPEECH_RX_HW_EQ)
SpeechHwEqState *speech_rx_hw_eq_st = NULL;
#endif

#if defined(SPEECH_RX_DAC_EQ)
SpeechDacEqState *speech_rx_dac_eq_st = NULL;
#endif

// GAIN
#if defined(SPEECH_RX_POST_GAIN)
SpeechGainState *speech_rx_post_gain_st = NULL;
#endif
#endif

typedef enum {

	SNDP_NOBYPASS = 0,
	SNDP_BYPASS_TALK_MIC,
	SNDP_BYPASS_FF_MIC,
	SNDP_BYPASS_FB_MIC,
	
} sndp_bypass_flag;


#ifdef SNDP_TX_BYPASS_ENABLE
static uint32_t sndp_tx_mic_bypass_flag = SNDP_NOBYPASS;
static uint32_t sndp_get_bypass_flag(void)
{
	return sndp_tx_mic_bypass_flag;
}
POSSIBLY_UNUSED static void sndp_set_bypass_flag(uint32_t flag)
{
	sndp_tx_mic_bypass_flag = flag;
}
#endif
#ifdef PRODUCT_PM136
//倍思要求添加通话人声增强参数
EqConfig rx_eq_sco_boost = {
        .bypass = 0,
        .gain   = 0.0f,
        .num    = 4,
        .params = {
            {IIR_BIQUARD_HPF, {{200, 0, 0.7f}}},
            {IIR_BIQUARD_LPF, {{9000, 0, 0.7f}}},
            {IIR_BIQUARD_PEAKINGEQ, {{1100, 3, 0.7f}}}, 
            {IIR_BIQUARD_PEAKINGEQ, {{3000, 2, 0.7f}}},
        },
    };
#endif
int speech_store_config(const SpeechConfig *cfg)
{
    if (speech_cfg) {
        memcpy(speech_cfg, cfg, sizeof(SpeechConfig));
    } else {
        TRACE(1,"[%s] WARNING: Please phone call...", __func__);
    }

    return 0;
}
#if !defined(SNDP_RX_AI_ENABLE)
int speech_rx_init(int sample_rate, int frame_len)
{
    TRACE(3,"[%s] Start, sample_rate: %d, frame_len: %d", __func__, sample_rate, frame_len);

#if defined (SPEECH_RX_NS)
    speech_rx_ns_st = speech_ns_create(sample_rate, frame_len, &speech_cfg->rx_ns);
#endif

#if defined(SPEECH_RX_NS2)
    speech_rx_ns2_st = speech_ns2_create(sample_rate, frame_len, &speech_cfg->rx_ns2);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    speech_rx_ns2float_st = speech_ns2float_create(sample_rate, frame_len, SPEECH_RX_NS2FLOAT_CORE, &speech_cfg->rx_ns2float);
#endif

#if defined(SPEECH_RX_NS3)
    speech_rx_ns3_st = ns3_create(sample_rate, frame_len, &speech_cfg->rx_ns3);
#endif

#if defined(SPEECH_RX_AGC)
    speech_rx_agc_st = agc_state_create(sample_rate, frame_len, &speech_cfg->rx_agc);
#endif

#if defined(SPEECH_RX_COMPEXP)
    speech_rx_compexp_st = multi_compexp_create(sample_rate, frame_len, &speech_cfg->rx_compexp);
#endif

#if defined(SPEECH_RX_EQ)
#ifdef PRODUCT_PM136
//倍思要求添加通话人声增强参数
    if (audio_get_app_call_increase_check()) {
        TRACE(3,"[%s] call increase eq soundplus", __func__);
        speech_rx_eq_st = eq_init(sample_rate, frame_len, &rx_eq_sco_boost); // 当人声增强开启时，设置人声增强参数
    } else {
        TRACE(3,"[%s] call defualtl eq soundplus", __func__);
        speech_rx_eq_st = eq_init(sample_rate, frame_len, &speech_cfg->rx_eq); // 当人声增强关闭时，设置默认参数
    }
#else
    speech_rx_eq_st = eq_init(sample_rate, frame_len, &speech_cfg->rx_eq);
#endif
#endif

#if defined(SPEECH_RX_HW_EQ)
    int32_t sample_bits =
#if defined(SPEECH_RX_24BIT)
        24;
#else
        16;
#endif
    speech_rx_hw_eq_st = speech_hw_eq_init(sample_rate, sample_bits, frame_len, &speech_cfg->rx_hw_eq);
#endif

#if defined(SPEECH_RX_DAC_EQ)
    int32_t dac_sample_rate = sample_rate;
#if defined(__AUDIO_RESAMPLE__)
    if (dac_sample_rate == AUD_SAMPRATE_8000)
    {
        dac_sample_rate = AUD_SAMPRATE_8463;
    }
    else if (dac_sample_rate == AUD_SAMPRATE_16000)
    {
        dac_sample_rate = AUD_SAMPRATE_16927;
    }
    speech_rx_dac_eq_st = speech_dac_eq_init(dac_sample_rate, frame_len, &speech_cfg->rx_dac_eq);
#else
    speech_rx_dac_eq_st = speech_dac_eq_init(dac_sample_rate, frame_len, &speech_cfg->rx_dac_eq);
#endif
#endif

#if defined(SPEECH_RX_POST_GAIN)
    speech_rx_post_gain_st = speech_gain_create(sample_rate, frame_len, &speech_cfg->rx_post_gain);
#endif

    TRACE(1,"[%s] End", __func__);

    return 0;
}

static int speech_rx_sample_rate = 16000;
static int speech_rx_frame_len = 256;
static bool speech_rx_frame_resizer_enable = false;
//初始化函数

static int32_t _speech_rx_process_(void *pcm_buf, int32_t *pcm_len);
#endif
int speech_init(int tx_sample_rate, int rx_sample_rate,
                     int tx_frame_ms, int rx_frame_ms,
                     int sco_frame_ms,
                     uint8_t *buf, int len)
{
    TRACE(1,"[%s] Start...,%d", __func__,SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
    int ret = 0;
	//View Chinese comments using UTF-8
#if 0//声加算法，MAC地址授权部分代码示例
    int ret;

	if (strlen((char const*)key) == 0) {
		//先获取本机蓝牙地址
	//	sndp_auth_get_bt_address(((factory_section_t *)__factory_start)->head.version);
	//	key[0] = 1;
		memcpy (key, __sndkey_start, 16);
	}
	DUMP8("0x%02x ",key,16);
	//根据KEY码对声加算法授权
    ret = soundplus_auth(key, 16);
    TRACE(1, "<soundplus_auth> ret=%d", ret);
	//获取声加算法授权状态
    ret = soundplus_auth_status();
    TRACE(1, "<soundplus_auth_status> ret=%d", ret);
#endif

    speech_heap_init(buf, len);

#if !defined(SNDP_RX_AI_ENABLE)
// When phone call again, speech cfg will be default.
    // If do not want to reset speech cfg, need define bt_sco_chain_init()
    // and call in apps.cpp: app_init()
    speech_cfg = (SpeechConfig *)speech_calloc(1, sizeof(SpeechConfig));
    speech_store_config(&speech_cfg_default);
    speech_rx_sample_rate = rx_sample_rate;
    speech_rx_frame_len = SPEECH_FRAME_MS_TO_LEN(rx_sample_rate, rx_frame_ms);
#endif

    int frame_len = SPEECH_FRAME_MS_TO_LEN(tx_sample_rate, tx_frame_ms);
	
	//根据数据格式申请内存空间用于拷贝ref_buf
    aec_echo_buf = (SPEECH_PCM_T *)speech_calloc(frame_len, sizeof(SPEECH_PCM_T));
    aec_echo_buf_ptr = aec_echo_buf;  
    
#if defined(SNDP_TX_AI_ENABLE)
	//根据宽带（16K）和窄带（8K）初始化声加算法
	//soundplus_init_ap算法AEC模块和RX模块初始化函数，soundplus_init_cp算法TX模块初始化函数
	//里面申请了内存空间，等初始化操作
    if (frame_len == FRAME_LEN_16K) {
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)	
		soundplus_init(0);
#else
        ret = soundplus_init_ap(0,0);
        TRACE(1,"soundplus_init_ap ret = ,%d",ret);
        ret = soundplus_init_cp(0);
        TRACE(1,"soundplus_init_cp ret = ,%d",ret);
#endif
    } else {
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)
		soundplus_init(1);

#else
		soundplus_init_ap(1,1);
        soundplus_init_cp(1);
#endif
    }
#endif
#if !defined(SNDP_RX_AI_ENABLE)
      int capture_sample_size = sizeof(int16_t), playback_sample_size = sizeof(int16_t);
#if defined(SPEECH_TX_24BIT)
    capture_sample_size = sizeof(int32_t);
#endif
#if defined(SPEECH_RX_24BIT)
    playback_sample_size = sizeof(int32_t);
#endif

    PLAYBACK_HANDLER_T rx_handler = (rx_frame_ms == sco_frame_ms) ? NULL : _speech_rx_process_;
    speech_rx_frame_resizer_enable = (rx_handler != NULL);

    if (speech_rx_frame_resizer_enable) {
        speech_frame_resize_st = frame_resize_create(SPEECH_FRAME_MS_TO_LEN(tx_sample_rate, sco_frame_ms),
                                                     SPEECH_CODEC_CAPTURE_CHANNEL_NUM,
                                                     speech_rx_frame_len,
                                                     capture_sample_size,
                                                     playback_sample_size,
                                                     0,
                                                     NULL,
                                                     rx_handler
                                                    );
    }
#endif
#if defined(SCO_CP_ACCEL)
	//根据宽带（16K）和窄带（8K）初始化副核
    if (frame_len == FRAME_LEN_16K) {
		sco_cp_init(240, SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
    } else {
		sco_cp_init(120, SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
    }
#endif

#if defined(SNDP_TX_DUMP_ENABLE)
	//dump数据初始化,根据配置的CHANEL_NUM + REF_BUF Number + OUT_BUF Number
	//REF_BUF Number 和 OUT_BUF Number都是1
	audio_dump_init(frame_len, sizeof(int16_t), SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 2);
#endif
#if !defined(SNDP_RX_AI_ENABLE)
	speech_rx_init(speech_rx_sample_rate, speech_rx_frame_len);
#endif
    return 0;
}
#if !defined(SNDP_RX_AI_ENABLE)
int speech_rx_deinit(void)
{
    TRACE(1,"[%s] Start...", __func__);

#if defined(SPEECH_RX_POST_GAIN)
    speech_gain_destroy(speech_rx_post_gain_st);
#endif

#if defined(SPEECH_RX_EQ)
    eq_destroy(speech_rx_eq_st);
#endif

#if defined(SPEECH_RX_HW_EQ)
    speech_hw_eq_destroy(speech_rx_hw_eq_st);
#endif

#if defined(SPEECH_RX_DAC_EQ)
    speech_dac_eq_destroy(speech_rx_dac_eq_st);
#endif

#if defined(SPEECH_RX_AGC)
    agc_state_destroy(speech_rx_agc_st);
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_destroy(speech_rx_compexp_st);
#endif

#if defined(SPEECH_RX_NS)
    speech_ns_destroy(speech_rx_ns_st);
#endif

#if defined(SPEECH_RX_NS2)
    speech_ns2_destroy(speech_rx_ns2_st);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    speech_ns2float_destroy(speech_rx_ns2float_st);
#endif

#ifdef SPEECH_RX_NS3
    ns3_destroy(speech_rx_ns3_st);
#endif

    TRACE(1,"[%s] End", __func__);

    return 0;
}
#endif
//反初始化函数
int speech_deinit(void)
{
    TRACE(1,"[%s] Start...", __func__);
#if !defined(SNDP_RX_AI_ENABLE)
	speech_rx_deinit();
#endif
#if defined(SCO_CP_ACCEL)
	//反初始化副核
	sco_cp_deinit();
#endif

#if defined(SNDP_TX_AI_ENABLE)
	//soundplus_deinit_ap算法AEC模块和RX模块（此库不包含）反初始化函数，释放动态申请的内存。
	//soundplus_init_cp算法TX模块反初始化函数，释放动态申请的内存。
	//里面申请了内存空间，等反初始化操作
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)
	soundplus_deinit();
#else
    soundplus_deinit_ap();
    soundplus_deinit_cp();
#endif
#endif
	//释放用于拷贝ref_buf的空间
    speech_free(aec_echo_buf_ptr);
#if !defined(SNDP_RX_AI_ENABLE)
	speech_free(speech_cfg);
    speech_cfg = NULL;
#endif
    size_t total = 0, used = 0, max_used = 0;
    speech_memory_info(&total, &used, &max_used);
    TRACE(4,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
    ASSERT(used == 0, "[%s] used != 0", __func__);

    return 0;
}

//上行数据处理函数
int speech_tx_process(void *pcm_buf, void *ref_buf, int *pcm_len)
{
    // TRACE(1, "[%s] sysfreq calc \n", __func__);
	int pcm16_len = *pcm_len;
	int16_t *pcm16_buf = (int16_t *)pcm_buf;
	int16_t *ref16_buf = (int16_t *)ref_buf;

#if defined(SPEECH_TX_24BIT)
	//将pcm_buf和ref_buf转为16bit
	int32_t *pcm24_buf = (int32_t *)pcm_buf;
	int32_t *ref24_buf = (int32_t *)ref_buf;
	for(int i=0;i<pcm16_len;i++)
	{
		pcm16_buf[i] = (int16_t)(pcm24_buf[i] >> 8);
	}

	for(int i=0;i<pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM;i++)
	{
		ref16_buf[i] = (ref24_buf[i] >> 8);
	}
#endif

#if defined(SNDP_TX_DUMP_ENABLE)
	//清空dump buffer
    audio_dump_clear_up();
	//按顺序dump pcm buffer + dump ref buffer
	for(int i=0; i<SPEECH_CODEC_CAPTURE_CHANNEL_NUM; i++)
	{
		audio_dump_add_channel_data_from_multi_channels(i, pcm16_buf, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM, SPEECH_CODEC_CAPTURE_CHANNEL_NUM, i);
	}
	audio_dump_add_channel_data(SPEECH_CODEC_CAPTURE_CHANNEL_NUM, ref16_buf, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
#endif

#if defined(SNDP_TX_MIC_BYPASS_ENABLE)  //bypass
	//不经过声加算法处理，直接输出麦克风的语音数据，这里的代码可以做mic产测需求，改变bypass_flag的值即可输出不同的mic数据。
	if(SNDP_BYPASS_TALK_MIC == sndp_get_bypass_flag())
	{
	    for(int i=0; i<pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM; i++)
		{
			pcm16_buf[i] = pcm16_buf[i*SPEECH_CODEC_CAPTURE_CHANNEL_NUM];   //talk
		}		
	}
	else if(SNDP_BYPASS_FF_MIC == sndp_get_bypass_flag())
	{
	    for(int i=0; i<pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM; i++)
		{
			pcm16_buf[i] = pcm16_buf[i*SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1];   //ff
		}		
	}
	else if(SNDP_BYPASS_FB_MIC == sndp_get_bypass_flag())
	{
	    for(int i=0; i<pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM; i++)
		{
			pcm16_buf[i] = pcm16_buf[i*SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 2];   //fb
		}		
	}
	else if(SNDP_NOBYPASS == sndp_get_bypass_flag())
	{
		//添加算法调用
	}
#else 
#if defined(SNDP_TX_AI_ENABLE)
#if defined(SNDP_TX_TIME_ENABLE)
	//计算声加TX算法处理消耗的时间
    uint32_t start_ticks, end_ticks;
    TRACE(1,"[speech_tx_process] start pcm16_len---%d \n", pcm16_len);
    start_ticks = hal_fast_sys_timer_get();
#endif
	//声加算法AEC算法处理函数在主核调用
    soundplus_deal_Aec(pcm_f32, echo_f32, pcm16_buf, ref16_buf, pcm16_len, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)		
	for(int i=0; i<pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM; i++){
		
		echo_f32[i] = pcm_f32[pcm16_len + i];
		
	}
#endif
#if defined(SNDP_TX_TIME_ENABLE)
	//计算声加算法AEC部分在主核处理，消耗的时间，并打印
    end_ticks = hal_fast_sys_timer_get();
    TRACE(1,"[soundplus_deal_Aec] takes %d us\n", FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif
#if defined(SCO_CP_ACCEL)
	//在副核中调用声加算法TX部分，具体调用在bt_sco_chain_cp_soundplus.c中参看
    sco_cp_process(pcm16_buf, pcm_f32, echo_f32, pcm_len); 
#else
#if defined(SNDP_TX_TIME_ENABLE)
    start_ticks = hal_fast_sys_timer_get();
#endif
	//声加算法TX部分在主核调用
#if defined(SNDP_TX_ALGO_SWITCH_NOAI)	
	soundplus_deal_Tx(pcm16_buf, pcm_f32, echo_f32, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM, 0);
#else
	soundplus_deal_Tx(pcm16_buf, pcm_f32, echo_f32, 0, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM);
#endif
#if defined(SNDP_TX_TIME_ENABLE)
	//计算声加算法TX部分在主核处理，消耗的时间，并打印
    end_ticks = hal_fast_sys_timer_get();
    TRACE(1,"[soundplus_deal_Tx] takes %d us \n", FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif
#endif
#endif
#endif

#if defined(SNDP_TX_DUMP_ENABLE)
	//dump最后一路数据，这一路是输出数据
	audio_dump_add_channel_data(SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1, pcm16_buf, pcm16_len / SPEECH_CODEC_CAPTURE_CHANNEL_NUM); 
	audio_dump_run();
#endif

#if defined(SPEECH_TX_24BIT)
	//将pcm_buf和ref_buf转为24bit
	int16_t *pcm_tx_16_buf = (int16_t *)pcm_buf;
	int32_t *pcm_tx_24_buf = (int32_t *)pcm_buf;
	int16_t *ref_tx_16_buf = (int16_t *)ref_buf;
	int32_t *ref_tx_24_buf = (int32_t *)ref_buf;
	for(int i=pcm16_len-1;i>=0;i--)
	{
		pcm_tx_24_buf[i] = (pcm_tx_16_buf[i] << 8);
	}

	for(int i=(pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM)-1;i>=0;i--)
	{
		ref_tx_24_buf[i] = (ref_tx_16_buf[i] << 8);
	}
#endif
	//进来的通道有多路，用于播放到喇叭的数据只有一路，所以需要修改pcm_len为一路数据的len
    *pcm_len = pcm16_len/SPEECH_CODEC_CAPTURE_CHANNEL_NUM;
	//ACE(1,"[speech_tx_process] end pcm_len---%d \n", *pcm_len);

    return 0;
}

#if !defined(SNDP_RX_AI_ENABLE)
#define BT_SCO_CHAIN_PROFILE
int32_t _speech_rx_process_(void *pcm_buf, int32_t *_pcm_len)
{
    int32_t pcm_len = *_pcm_len;

#if defined(BT_SCO_CHAIN_PROFILE)
    // uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

#if defined(BT_SCO_CHAIN_AUDIO_DUMP)
    // audio_dump_add_channel_data(0, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_24BIT)
#if defined(SPEECH_RX_NS2FLOAT)
    speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_process_int24(speech_rx_compexp_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_EQ)
#ifdef PRODUCT_PM136
#else
    eq_process_int24(speech_rx_eq_st, pcm_buf, pcm_len);
#endif
#endif

#if defined(SPEECH_RX_HW_EQ)
    speech_hw_eq_process_int24(speech_rx_hw_eq_st, pcm_buf, pcm_len);
#endif
#else
#if defined(SPEECH_RX_NS)
    speech_ns_process(speech_rx_ns_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_NS2) 
    // fix 0dB signal
    int16_t *pcm_buf16 = (int16_t *)pcm_buf;
    for(int i=0; i<pcm_len; i++)
    {
        pcm_buf16[i] = (int16_t)(pcm_buf16[i] * 0.94);
    }
    speech_ns2_process(speech_rx_ns2_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    // FIXME
    int16_t *pcm_buf16 = (int16_t *)pcm_buf;
    for(int i=0; i<pcm_len; i++)
    {
        pcm_buf16[i] = (int16_t)(pcm_buf16[i] * 0.94);
    }
    speech_ns2float_process(speech_rx_ns2float_st, pcm_buf, pcm_len);
#endif

#ifdef SPEECH_RX_NS3
    ns3_process(speech_rx_ns3_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_AGC)
    agc_process(speech_rx_agc_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_process(speech_rx_compexp_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_EQ)
#ifdef PRODUCT_PM136
    eq_process_int24(speech_rx_eq_st, pcm_buf, pcm_len);
    //TRACE(3,"[%s] eq_process_int24 soundplus PRODUCT_PM136 ", __func__);
#else
    eq_process(speech_rx_eq_st, pcm_buf, pcm_len);
    //TRACE(3,"[%s] eq_process soundplus !PRODUCT_PM136", __func__);
#endif  
#endif

#if defined(SPEECH_RX_HW_EQ)
    speech_hw_eq_process(speech_rx_hw_eq_st, pcm_buf, pcm_len);
#endif

#if defined(SPEECH_RX_POST_GAIN)
    speech_gain_process(speech_rx_post_gain_st, pcm_buf, pcm_len);
#endif
#endif

#if defined(BT_SCO_CHAIN_AUDIO_DUMP)
    // audio_dump_add_channel_data(1, pcm_buf, pcm_len);
    // audio_dump_run();
#endif

    *_pcm_len = pcm_len;

#if defined(BT_SCO_CHAIN_PROFILE)
    // uint32_t end_ticks = hal_fast_sys_timer_get();
    // TRACE(2,"[%s] takes %d us", __FUNCTION__,
    //     FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return 0;
}
#endif
//下行数据处理函数
int speech_rx_process(void *pcm_buf, int *pcm_len)
{

   // Add your algorithm here
#if defined(SNDP_RX_AI_ENABLE)
    int rx_pcm_len = *pcm_len;
    int16_t ref_buff[rx_pcm_len];	
	
	TRACE(2,"%s len:%d \n",__func__,rx_pcm_len);

#if defined(SPEECH_RX_24BIT)
	//将pcm_buf转为24bit
	int32_t *rx_pcm_buf = (int32_t *)pcm_buf;
	
	for(int i = 0;i < rx_pcm_len;i++ )
   	{
       	rx_pcm_buf[i] = rx_pcm_buf[i] >> 8;
		ref_buff[i] = (int16_t)rx_pcm_buf[i];
    }
#else
    int16_t *rx_pcm_buf = (int16_t *)pcm_buf;

	for(int i = 0;i < rx_pcm_len;i++ )
    {
       	ref_buff[i] = rx_pcm_buf[i];       
    }
#endif

#if defined(SNDP_RX_DUMP_ENABLE)
//SNDP_RX_DUMP_ENABLE 和 SNDP_TX_DUMP_ENABLE只能同时打开一个，dump只能实时dump一条链路
	audio_dump_clear_up();
	audio_dump_add_channel_data(0, ref_buff, rx_pcm_len);
#endif
#if defined(SNDP_RX_TIME_ENABLE)
	uint32_t start_ticks, end_ticks;
	//计算声加RX算法处理消耗的时间
	start_ticks = hal_fast_sys_timer_get();
#endif	

    soundplus_deal_Rx(ref_buff, rx_pcm_len, 0);

#if defined(SNDP_RX_TIME_ENABLE)
	end_ticks = hal_fast_sys_timer_get();
    TRACE(1,"[soundplus_deal_Rx] takes %d us\n", FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif
#if defined(SNDP_RX_DUMP_ENABLE)
	audio_dump_add_channel_data(1, ref_buff, rx_pcm_len);
	audio_dump_run();
#endif

#if defined(SPEECH_RX_24BIT)
	//将pcm_buf转为24bit
	for(int i = 0;i < rx_pcm_len;i++ )
    {
       	rx_pcm_buf[i] = (int32_t)ref_buff[i];
		rx_pcm_buf[i] = rx_pcm_buf[i] << 8;
    }
#else
	for(int i = 0;i < rx_pcm_len;i++ )
    { 
		rx_pcm_buf[i] = ref_buff[i];
    }
#endif
#else
if (speech_rx_frame_resizer_enable == false) {
        _speech_rx_process_(pcm_buf, (int32_t *)pcm_len);
    } else {
        frame_resize_process_playback(speech_frame_resize_st, pcm_buf, (int32_t *)pcm_len);
    }
#endif

    return 0;
}