#if 1//defined(DOLBY_AUDIO_DAW_ENABLE) && !defined(DOLBY_AUDIO_DAW_ENABLE)

#include "example.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "app_utils.h"
#include "audio_memory.h"
#include "audio_policy.h"
#include "lwh.h"
#include "app_bt_stream.h"
#include "dlb_buffer.h"
#include "a2dp_decoder.h"
#include "adapter_audio.h"
#include "user_audio.h"

#ifdef BOATUI_TWS_EN
#include "twsui_comm.h"
#endif

#if defined(USE_ALGO_EN)
#include "apps.h"
#include "apps_boat.h"
#endif
#define INPUT_CHANNELS (2u)
#define BLOCK_NUM       (4u)
#define LWH_MAX_MUN_OUTPUT_CHANNELS (2u)

#define SAMPLE_RATE             (44100ul)
#define MAX_EXAMPLE_IO_CHANNELS    (LWH_MAX_MUN_OUTPUT_CHANNELS)

#define OUTPUT_MODE               (LWH_OUTPUT_FORMAT_LEFT)
#define OUTPUT_CHANNELS            (1u)
#define SPEAKER_ANGLE             (60)
#define REVERB_AMOUNT              (10)
#define CENTER_REVERB_AMOUNT       (4)


#define OUTPUT_1CHANNELS   (1u)
#define OUTPUT_2CHANNELS    (2u)

#define DOLBY_CUSTOMER_DEBUG 1

static lwh_init_info init_info;
static lwh_state *lwh;
static uint8_t *scratch_memory = NULL;

static uint8_t *persistent_memory = NULL;

uint8_t dolby_lwh_state = DOLBY_DISABLE;

extern uint8_t dolby_role;
uint8_t dolby_init_flag = 0;

void app_set_dolby_lwh_state(DOLBY_STATE_t state)
{
    dolby_lwh_state = state;
    TRACE(0, "%s %d", __func__, dolby_lwh_state);
}

DOLBY_STATE_t app_get_dolby_lwh_state(void)
{
    TRACE(0, "%s %d", __func__, dolby_lwh_state);
    return dolby_lwh_state;
}

void dolby_lwh_onoff(uint8_t sta)
{
	if(!dolby_init_flag)
		return;
	TRACE(1,"[DOLBY] = %d", sta);
	// TRACE(0,"please check all sections sizes and heads is correct ........");
	lwh_enable_set(lwh,sta); //dolby open only call

}

void dolby_audio_process(uint8_t *pcm_in, uint8_t *pcm_out, uint32_t pcm_in_length, uint32_t pcm_out_length)
{
#ifdef A2DP_LDAC_ON
	if (adapter_audio_get_codec_type() == A2DP_AUDIO_CODEC_TYPE_LDAC) {
#if DOLBY_CUSTOMER_DEBUG
		TRACE(0, "LDAC codec type, no dolby audio process");
#endif
		return;
	}
#endif
	POSSIBLY_UNUSED dlb_buffer input;
	POSSIBLY_UNUSED dlb_buffer output;
	void *channel_pointers[MAX_EXAMPLE_IO_CHANNELS];
#ifdef FREEMAN_ENABLED_STERO
	input.ppdata = channel_pointers;
	input.data_type = DLB_BUFFER_LONG_32;
	input.nchannel = INPUT_CHANNELS;
	input.nstride = INPUT_CHANNELS;
	
	output.ppdata = channel_pointers;
	output.data_type = DLB_BUFFER_LONG_32;
	output.nchannel = OUTPUT_2CHANNELS;
	output.nstride = OUTPUT_2CHANNELS;
#else
	input.ppdata = channel_pointers;
	input.data_type = DLB_BUFFER_LONG_32;
	input.nchannel = INPUT_CHANNELS;
	input.nstride = INPUT_CHANNELS;
	
	
	output.ppdata = channel_pointers;
	output.data_type = DLB_BUFFER_LONG_32;
	output.nchannel = OUTPUT_1CHANNELS;
	output.nstride = OUTPUT_2CHANNELS;
#endif

	channel_pointers[0] = pcm_in;
	channel_pointers[1] = pcm_in+4;
	
#ifdef FREEMAN_ENABLED_STERO
	lwh_process(lwh,BLOCK_NUM, &input &output, LWH_OUTPUT_FORMAT_BINAUAL, scratch_memory);
#else
	if(1)//(dolby_role == 0)
	{
		lwh_process(lwh,BLOCK_NUM, &input, &output, LWH_OUTPUT_FORMAT_LEFT,scratch_memory);
#if DOLBY_CUSTOMER_DEBUG
		TRACE(0,"[LWH_process] slave ");
#endif
	} else {
		lwh_process(lwh,BLOCK_NUM,&input,&output,LWH_OUTPUT_FORMAT_LEFT, scratch_memory);
#if DOLBY_CUSTOMER_DEBUG
		TRACE(0,"[LWH_process] master ");
#endif
	}
#endif
}

static void inline spatial_audio_convert_24bit_to_32bit(int32_t* dst, const int32_t* src, size_t count)
{
	//input value is24bot. processing requires fullscale(32bit range) signal
	for(size_t i=0;i<count;i++)
	{
		*(dst + i) = *(src + i) << 8;
	}
}

static void inline spatial_audio_convert_32bit_to_24bit(int32_t* dst, const int32_t* src, size_t count)
{
	//input value is 32bit . processing requires fullscale (24bit range) signal
	for(size_t i = 0; i<count;i++)
	{
		*(dst + i) = *(src + i) >> 8;
	}
}
#if 0
static void app_dolby_sysfreq_set(enum APP_SYSFREQ_FREQ_T freq)
{
    app_sysfreq_req(APP_SYSFREQ_USER_DOLBY, freq);
}
#endif
void dolby_audio_alog_process(uint8_t* buf, uint32_t len)
{
#if 0
    if (!audio_get_delay_open_dolby_flag()) {
        app_dolby_sysfreq_set(HAL_CMU_FREQ_32K);
		// TRACE(0, "[dolby_audio_alog_process] drc_open, no dolby audio process");
        return;
    }
#endif
    if(audio_drc_run_flag_get() != AUDIO_CODE_MODE_DOLBY){
        return;
    }    
#ifdef A2DP_LDAC_ON
	if (adapter_audio_get_codec_type() == A2DP_AUDIO_CODEC_TYPE_LDAC) {
#if DOLBY_CUSTOMER_DEBUG
		TRACE(0, "[dolby_audio_alog_process] LDAC codec type, no dolby audio process");
#endif
		return;
	}
#endif

	spatial_audio_convert_24bit_to_32bit((int32_t*)buf,(int32_t*)buf,len);
	dolby_audio_process((uint8_t*)buf,(uint8_t*)buf,0,0);
	spatial_audio_convert_32bit_to_24bit((int32_t*)buf,(int32_t*)buf,len);

}

void dolby_audio_init(uint32_t sample_rate)
{
#if 0//def A2DP_LDAC_ON
	if (adapter_audio_get_codec_type() == A2DP_AUDIO_CODEC_TYPE_LDAC) {
#if DOLBY_CUSTOMER_DEBUG
		TRACE(0, "LDAC codec type, no dolby audio process");
#endif
		return;
	}
#endif
    if(audio_drc_run_flag_get() != AUDIO_CODE_MODE_DOLBY){
        return;
    }
	TRACE(1,"[DOLBY] dolby_init_flag= %d", dolby_init_flag);
	if (dolby_init_flag)
		return;
	TRACE(1,"[DOLBY]dolby_audio_init, sample_rate = %d",sample_rate);
	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);

	app_audio_set_eq(7);

	if (persistent_memory == NULL) {
		init_info.sample_rate = sample_rate;
		init_info.dvlim_process_disable = 0;
		init_info.room_simulation_enable = 0;
		// init_info.low_memory_mode = 1;

		uint32_t persistent_size = lwh_query_memory(&init_info);
		TRACE(2,"[DOLBY]%s, persistent_size = %d", __func__, persistent_size); //56845 48689 41441 33801 18208(room_simulation_enable=0)
		TRACE(1,"[DOLBY]dolby_audio_init, persistent_size = %d",persistent_size); //56845 48689 41441 33801 18208(room_simulation_enable=0)

		 persistent_memory = (void *)audio_calloc(sizeof(uint8_t) , persistent_size);

		TRACE(1,"[DOLBY]dolby_audio_init, persistent_memory = 0x%X", (unsigned int)persistent_memory);

		lwh = lwh_init(&init_info, persistent_memory);    
	}

	if (scratch_memory == NULL) {
		size_t scratch_size = lwh_query_scratch();
		TRACE(1,"[DOLBY]dolby_audio_init, scratch_size = %d", scratch_size); //15013 15141 10686
		scratch_memory = (void *)audio_calloc(sizeof(uint8_t) , scratch_size);
		TRACE(1,"[DOLBY]dolby_audio_init, scratch_memory = 0x%X", (unsigned int)scratch_memory);
	}

	dolby_init_flag = 1;
	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
}

#ifdef SDK_WITH_USER_PROGRAM
void example_set_dolby_mode_cfg(uint8_t mode)
{
	TRACE(1,"[DOLBY]dolby_mode_set22, mode = %d",  mode);
	if (!dolby_init_flag)
		return;
	TRACE(1,"[DOLBY]dolby_mode_set, mode = %d",  mode);
    if (mode == AUDIO_DOLBY_MODE_MUSIC) {
        lwh_virtualizer_mode_set(lwh, 1);
        lwh_reverb_amount_set(lwh, 8);
        lwh_center_reverb_amount_set(lwh, 8);
        lwh_virtual_speaker_angle_set(lwh, 45);
    } else if(mode == AUDIO_DOLBY_MODE_MOVIE) {
        lwh_virtualizer_mode_set(lwh, 1);
        lwh_reverb_amount_set(lwh, 9);
        lwh_center_reverb_amount_set(lwh, 4);
        lwh_virtual_speaker_angle_set(lwh, 60);
    }
}

void example_set_dolby_mode(uint8_t mode)
{
	if (mode == AUDIO_DOLBY_MODE_CLOSE) {
		audio_dolby_set_process(0x00);
	} else {
		audio_dolby_set_process(0x01);
	}
	example_set_dolby_mode_cfg(mode);
}
#else
void dolby_mode_set(uint8_t mode)
{
	TRACE(1,"[DOLBY]dolby_mode_set22, mode = %d",  mode);
	if (!dolby_init_flag)
		return;

	TRACE(1,"[DOLBY]dolby_mode_set, mode = %d",  mode);
    if (mode == DOLBY_MODE_NATUAL) {
        lwh_virtualizer_mode_set(lwh, 1);

        lwh_reverb_amount_set(lwh, 8);

        lwh_center_reverb_amount_set(lwh, 8);
        lwh_virtual_speaker_angle_set(lwh, 45);
    } else if(mode == DOLBY_MODE_MOVIE) {
        lwh_virtualizer_mode_set(lwh, 1);

        lwh_reverb_amount_set(lwh, 9);
        lwh_center_reverb_amount_set(lwh, 4);
        lwh_virtual_speaker_angle_set(lwh, 60);
    }
}
#endif

void dolby_audio_free(void)
{
	TRACE(0,"[DOLBY]dolby_audio_free");
	if (persistent_memory)
		audio_free(persistent_memory);
	if (scratch_memory)
		audio_free(scratch_memory);
	persistent_memory = NULL;
	scratch_memory = NULL;
}

void dolby_lwh_init(void) //poweron
{
	TRACE(1,"[DOLBY]dolby_lwh_init, dolby_init_flag = %d",  dolby_init_flag);
	if (dolby_init_flag)
		return;

	TRACE(1,"[DOLBY]dolby_lwh_init");
	lwh_static_init();

	int dolby_dec = 0;
	dolby_dec = dlb_setup_succeeded();
	TRACE(1,"[DOLBY]dolby_lwh_init, dlb_setup_succeeded = %d", dolby_dec);
	
	if (dolby_dec)
        TRACE(0,"[DOLBY]dolby decrypt OK !!!");
    else
        TRACE(0,"[DOLBY]dolby decrypt error !!!");

	TRACE(1,"[DOLBY]dolby_lwh_init, lwh_get_version = %s", lwh_get_version()); 
}

void dolby_audio_deinit(void)
{    
	TRACE(1,"[DOLBY]dolby_audio_deinit, dolby_init_flag = %d",  dolby_init_flag);
	if (!dolby_init_flag)
		return;
	TRACE(1,"[DOLBY]dolby_audio_deinit");
	app_audio_set_eq(0);

	lwh_close(lwh);
	dolby_audio_free();

	dolby_init_flag = 0;

	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
}

#endif

