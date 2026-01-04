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
#include "audio_process.h"

#ifdef BOATUI_TWS_EN
#include "twsui_comm.h"
#endif

#if defined(USE_ALGO_EN)
#include "apps.h"
#include "apps_boat.h"
#endif

#if defined(SDK_WITH_USER_PROGRAM) && defined(PRODUCT_PM136)
#include "app_user.h"
#include "ux_main.h"
#include "gsensor.h"
#include "system.h"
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
bool dolby_init_flag = DOLBY_AUDIO_NOT_INIT;
#ifdef PRODUCT_PM136
uint8_t block_num = BLOCK_NUM;
#endif
void audio_set_dolby_init_state(bool dolby_is_init)
{
	dolby_init_flag = dolby_is_init;
}

bool audio_get_dolby_init_state(void)
{
	return dolby_init_flag;
}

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

static void dolby_lwh_onoff(uint8_t sta)
{
	if(!audio_get_dolby_init_state())
		return;
	// TRACE(0, "[dolby_lwh_onoff] = %d", sta);
	// TRACE(0,"please check all sections sizes and heads is correct ........");
	lwh_enable_set(lwh,sta); //dolby open only call
}

// 手机端支持杜比，lwh_virtualizer_mode设置成2，没有手机支持杜比，lwh_virtualizer_mode设置成1
static bool user_support_dolby_device = false;
static bool user_check_if_dolby_device()
{
    return user_support_dolby_device;
}

void user_set_dolby_device(bool support)
{
    user_support_dolby_device = support;
}

static void update_controls(void)
{
    if (user_check_if_dolby_device())
    {
        lwh_virtualizer_mode_set(lwh, 2);
    } 
    else
    {
        lwh_virtualizer_mode_set(lwh, 1);
    }
}

AUDIO_DOLBY_MODE_T g_mode = 0;
static void dolby_set_cfg(uint8_t mode)
{
    if (!audio_get_dolby_init_state())
		return;

    if (mode != AUDIO_DOLBY_MODE_CLOSE)
    {
        update_controls();
    }
	switch (mode) {
		case AUDIO_DOLBY_MODE_MUSIC:
			dolby_lwh_onoff(1);
			//lwh_virtualizer_mode_set(lwh, 1);
			lwh_reverb_amount_set(lwh, 5);
			lwh_center_reverb_amount_set(lwh, 5);
			lwh_room_simulation_mode_set(lwh, 0);
			lwh_virtual_speaker_angle_set(lwh, 75);
			lwh_ear_angle_set(lwh, 90);
		break;

		case AUDIO_DOLBY_MODE_MOVIE:
			dolby_lwh_onoff(1);
			//lwh_virtualizer_mode_set(lwh, 1);
			lwh_reverb_amount_set(lwh, 5);
			lwh_center_reverb_amount_set(lwh, 3);
			lwh_room_simulation_mode_set(lwh, 1);
			lwh_virtual_speaker_angle_set(lwh, 75);
			lwh_ear_angle_set(lwh, 90);
		break;

		default:
			dolby_lwh_onoff(0);
		break;
	}
}

static void dolby_audio_process(uint8_t *pcm_in, uint8_t *pcm_out, uint32_t pcm_in_length, uint32_t pcm_out_length)
{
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

    dolby_set_cfg(g_mode);

#if defined(CYWEE_ALGO)
	if ((gsensor_side_local_get() == CYWEE_SIDE_RIGHT) != ux_get_ear_side()) {
#ifdef PRODUCT_PM136
        lwh_process(lwh, block_num, &input, &output, LWH_OUTPUT_FORMAT_LEFT, scratch_memory);
#else
        lwh_process(lwh, BLOCK_NUM, &input, &output, LWH_OUTPUT_FORMAT_LEFT, scratch_memory);
#endif
    } else 
#endif
	{
#ifdef PRODUCT_PM136
        lwh_process(lwh, block_num, &input, &output, LWH_OUTPUT_FORMAT_RIGHT, scratch_memory);
#else
        lwh_process(lwh, BLOCK_NUM, &input, &output, LWH_OUTPUT_FORMAT_RIGHT, scratch_memory);
#endif
    }
	
    
	// TRACE(0, "[LWH_process] slave");//测试用，正式版本关闭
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

void app_dolby_sysfreq_set(enum APP_SYSFREQ_FREQ_T freq)
{
    app_sysfreq_req(APP_SYSFREQ_USER_DOLBY, freq);
}

void dolby_audio_alog_process(uint8_t* buf, uint32_t len)
{
#ifdef PRODUCT_PM136
	block_num = len / LWH_BLOCK_SIZE / 2;
#endif
	if (!audio_get_delay_open_flag()) {
		app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
		lwh_enable_set(lwh, 0);
	} else {
		lwh_enable_set(lwh, 1);
	}

	app_dolby_sysfreq_set(APP_SYSFREQ_208M);

	spatial_audio_convert_24bit_to_32bit((int32_t*)buf, (int32_t*)buf, len);
	dolby_audio_process((uint8_t*)buf, (uint8_t*)buf, 0, 0);
	spatial_audio_convert_32bit_to_24bit((int32_t*)buf, (int32_t*)buf, len);
}

#if defined(SDK_WITH_USER_PROGRAM) && (defined(PRODUCT_PM136) || defined(PRODUCT_BO1165))

void example_set_dolby_mode_cfg(uint8_t mode)
{
    g_mode = mode;
}
#endif

static void dolby_audio_free(void)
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
	if (audio_get_dolby_init_state())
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

void dolby_audio_init(uint32_t sample_rate)
{
	if (audio_get_dolby_init_state())
		return;
	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);

	TRACE(1,"[DOLBY]dolby_audio_init");

	if (persistent_memory == NULL) {
		init_info.sample_rate = sample_rate;
		init_info.dvlim_process_disable = 0;
		init_info.room_simulation_enable = 0;

		uint32_t persistent_size = lwh_query_memory(&init_info);
		persistent_memory = (void *)audio_calloc(sizeof(uint8_t) , persistent_size);

		lwh = lwh_init(&init_info, persistent_memory);    
	}

	if (scratch_memory == NULL) {
		size_t scratch_size = lwh_query_scratch();
		scratch_memory = (void *)audio_calloc(sizeof(uint8_t) , scratch_size);
	}

	audio_set_dolby_init_state(DOLBY_AUDIO_INIT);

	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
}

void dolby_audio_deinit(void)
{    
	if (!audio_get_dolby_init_state())
		return;
	TRACE(1,"[DOLBY]dolby_audio_deinit");

	lwh_close(lwh);
	dolby_audio_free();

	audio_set_dolby_init_state(DOLBY_AUDIO_NOT_INIT);

	app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
}
