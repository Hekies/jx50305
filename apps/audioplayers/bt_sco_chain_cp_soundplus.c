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
/**
 * Usage:
 *  1.  Enable SCO_CP_ACCEL ?= 1 to enable dual core in sco
 *  2.  Enable SCO_TRACE_CP_ACCEL ?= 1 to see debug log.
 *  3.  Change channel number if the algo(run in cp) input is more than one channel: sco_cp_init(speech_tx_frame_len, 1);
 *  4.  The code between SCO_CP_ACCEL_ALGO_START(); and SCO_CP_ACCEL_ALGO_END(); will run in CP core.
 *  5.  These algorithms will work in AP. Need to move this algorithms from overlay to fast ram.
 *
 * NOTE:
 *  1.  spx fft and hw fft will share buffer, so just one core can use these fft.
 *  2.  audio_dump_add_channel_data function can not work correctly in CP core, because
 *      audio_dump_add_channel_data is possible called after audio_dump_run();
 *  3.  AP and CP just can use 85%
 *
 *
 *
 * TODO:
 *  1.  FFT, RAM, CODE overlay
 **/
#if defined(SCO_CP_ACCEL)
#include "cp_accel.h"
#include "hal_location.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "speech_cfg.h"
#include "math.h"
#include "norflash_api.h"
#if defined(SNDP_TX_AI_ENABLE)
#include "Soundplus_adapter.h"
#endif
// malloc data from pool in init function
#define FRAME_LEN_MAX           (240)
//Change the number of channels for the secondary core to process data
#define CHANNEL_NUM_MAX         (SPEECH_CODEC_CAPTURE_CHANNEL_NUM)

#if defined(SPEECH_TX_24BIT)
typedef int     SPEECH_PCM_T;
#define speech_copy_pcm     speech_copy_int32
#define speech_set_pcm      speech_set_int32
#else
typedef short   SPEECH_PCM_T;
#define speech_copy_pcm     speech_copy_int16
#define speech_set_pcm      speech_set_int16
#endif


enum CP_SCO_STATE_T {
    CP_SCO_STATE_NONE = 0,
    CP_SCO_STATE_IDLE,
    CP_SCO_STATE_WORKING,
};

enum SCO_CP_CMD_T {
    SCO_CP_CMD_PRO = 0,
    SCO_CP_CMD_OTHER,

    SCO_CP_CMD_QTY,
};

#undef CP_DATA_LOC
#undef CP_BSS_LOC

#define RAM_SCO_LOC_A(n, l)               __attribute__((section(#n "." #l)))
#define RAM_SCO_LOC(n, l)                 RAM_SCO_LOC_A(n, l)

#define CP_DATA_LOC                       RAM_SCO_LOC(.overlay_sco_cache, __LINE__)
#define CP_BSS_LOC                        RAM_SCO_LOC(.overlay_sco_cache, __LINE__)

//Change the type of data processed by the secondary core, 
//d establish the wide and narrow band flags of the secondary core
#if defined(SCO_OPTIMIZE_FOR_RAM)
static CP_DATA_LOC enum CP_SCO_STATE_T g_cp_state = CP_SCO_STATE_NONE;
//View Chinese comments using UTF-8
// TODO: Use malloc to replace array
//副核接收主核PCM数据的BUFFER
static CP_BSS_LOC float g_in_pcm_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
//副核输出PCM数据到主核的BUFFER
static CP_BSS_LOC short g_out_pcm_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
//副核接收主核REF数据的BUFFER
static CP_BSS_LOC float g_in_ref_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
//副核接收主核PCM数据LEN的变量
static CP_BSS_LOC int g_pcm_len;
//一帧的长度，在采样率16k16bit，一帧默认为15ms的情况下，是240个字节
static CP_BSS_LOC int g_frame_len;
//副核接收MIC通道配置的数量
static CP_BSS_LOC int g_channel_num;
#else //#if !defined(SCO_OPTIMIZE_FOR_RAM)
static enum CP_SCO_STATE_T g_cp_state = CP_SCO_STATE_NONE;
static float g_in_pcm_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
static short g_out_pcm_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
static float g_in_ref_buf[FRAME_LEN_MAX * CHANNEL_NUM_MAX];
static int g_pcm_len;

static int g_frame_len;
static int g_channel_num;
#endif
static int g_require_cnt = 0;
static int g_run_cnt = 0;

int sco_cp_process(short *pcm_buf, float *in_buf, float *ref_buf, int *_pcm_len)
{
    int32_t pcm_len = *_pcm_len;
    uint32_t wait_cnt = 0;

     ASSERT(g_frame_len * g_channel_num == pcm_len, "[%s] g_frame_len(%d) * g_channel_num(%d) != pcm_len(%d)", __func__, g_frame_len, g_channel_num, pcm_len);

    // Check CP has new data to get and can get data from buffer
#if defined(SCO_TRACE_CP_ACCEL)
    TRACE(4,"[%s] g_require_cnt: %d, status: %d, pcm_len: %d", __func__, g_require_cnt, g_cp_state, pcm_len);
#endif

    while (g_cp_state == CP_SCO_STATE_WORKING)
    {
        hal_sys_timer_delay_us(10);

        if (wait_cnt++ > 300000) {      // 3s
            ASSERT(0, "cp is hung %d", g_cp_state);
        }
    }

    if (g_cp_state == CP_SCO_STATE_IDLE)
    {
		//The main core copies data to the secondary core, 
		//and the data type is changed from the previous short type to the float type.
#if defined(SNDP_TX_AI_ENABLE)
		//将主核的PCM数据拷贝到副核
        speech_copy_f32(g_in_pcm_buf, in_buf, pcm_len);
        if (ref_buf)
        {
			//将主核的REF数据拷贝到副核
            speech_copy_f32(g_in_ref_buf, ref_buf, pcm_len);
        }
#endif
		//将副核经过声加算法输出的PCM数据拷贝到主核
        speech_copy_int16(pcm_buf, g_out_pcm_buf, g_pcm_len);
        *_pcm_len = g_pcm_len;
        g_pcm_len = pcm_len;

        g_require_cnt++;
        g_cp_state = CP_SCO_STATE_WORKING;
        cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_SCO, CP_EVENT_SCO_PROCESSING));
    }
    else
    {
        // Multi channels to one channel
#if 0
        for (int i = 0; i < pcm_len / g_channel_num; i++)
        {
            pcm_buf[i] = pcm_buf[2*i];
        }

        *_pcm_len = pcm_len / g_channel_num;
#endif

        // Check abs(g_require_cnt - g_run_cnt) > threshold, reset or assert

        TRACE(2,"[%s] ERROR: status = %d", __func__, g_cp_state);
    }

    return 0;
}

CP_TEXT_SRAM_LOC
static unsigned int sco_cp_main(uint8_t event)
{
#if defined(SCO_TRACE_CP_ACCEL)
    TRACE(2,"[%s] g_run_cnt: %d", __func__, g_run_cnt);
#endif
    // LOCK BUFFER
    // process pcm
#if defined(SNDP_TX_AI_ENABLE)
#if defined(SNDP_TX_TIME_ENABLE)
	////计算声加算法在副核处理消耗的时间
	uint32_t start_ticks = hal_fast_sys_timer_get();
#endif
	//声加算法TX部分在副核调用
    soundplus_deal_Tx(g_out_pcm_buf, g_in_pcm_buf, g_in_ref_buf, 0, g_pcm_len / g_channel_num);
#if defined(SNDP_TX_TIME_ENABLE)
	//计算声加算法TX部分在副核处理，消耗的时间，并打印
	uint32_t end_ticks = hal_fast_sys_timer_get();
	TRACE(2, "======================> soundplus_deal_Tx takes = [%d] us----------\r\n", FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif
#endif
    // set status
    g_run_cnt++;
    g_cp_state = CP_SCO_STATE_IDLE;
#if defined(SCO_TRACE_CP_ACCEL)
    TRACE(1,"[%s] CP_SCO_STATE_IDLE", __func__);
#endif
    // UNLOCK BUFFER
    return 0;
}

static struct cp_task_desc TASK_DESC_SCO = {CP_ACCEL_STATE_CLOSED, sco_cp_main, NULL, NULL, NULL};
int sco_cp_init(int frame_len, int channel_num)
{
    TRACE(3,"[%s] frame_len: %d, channel_num: %d", __func__, frame_len, channel_num);
    ASSERT(frame_len <= FRAME_LEN_MAX, "[%s] frame_len(%d) > FRAME_LEN_MAX", __func__, frame_len);
    ASSERT(channel_num <= CHANNEL_NUM_MAX, "[%s] channel_num(%d) > CHANNEL_NUM_MAX", __func__, channel_num);

    g_require_cnt = 0;
    g_run_cnt = 0;

    cp_accel_init();
    norflash_api_flush_disable(NORFLASH_API_USER_CP,(uint32_t)cp_accel_init_done, false);
    cp_accel_open(CP_TASK_SCO, &TASK_DESC_SCO);

    uint32_t cnt=0;
    while(cp_accel_init_done() == false) {
        hal_sys_timer_delay_us(100);
        cnt++;
        if (cnt % 10 == 0) {
            if (cnt == 10 * 200) {     // 200ms
                ASSERT(0, "[%s] ERROR: Can not init cp!!!", __func__);
            } else {
                // TRACE(1, "[%s] Wait CP init done...%d(ms)", __func__, cnt/10);
            }
        }
    }
    norflash_api_flush_enable(NORFLASH_API_USER_CP);
#if 0
    speech_heap_cp_start();
    speech_heap_add_block(g_cp_heap_buf, sizeof(g_cp_heap_buf));
    speech_heap_cp_end();
#endif

    g_frame_len = frame_len;
    g_channel_num = channel_num;
    g_pcm_len = frame_len;          // Initialize output pcm_len
#if defined(SNDP_TX_AI_ENABLE)
	//初始化数据接收buffer
    speech_set_f32(g_in_pcm_buf, 0, g_frame_len * g_channel_num);
    speech_set_int16(g_out_pcm_buf, 0, g_frame_len * g_channel_num);
    speech_set_f32(g_in_ref_buf, 0, g_frame_len * g_channel_num);
    g_cp_state = CP_SCO_STATE_IDLE;
#endif
    TRACE(2,"[%s] status = %d", __func__, g_cp_state);
    return 0;
}

int sco_cp_deinit(void)
{
    TRACE(1,"[%s] ...", __func__);
    cp_accel_close(CP_TASK_SCO);
    g_cp_state = CP_SCO_STATE_NONE;
    return 0;
}
#endif


