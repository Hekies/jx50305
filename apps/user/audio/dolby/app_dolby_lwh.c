#include "cmsis_os.h"
#include "cmsis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "hal_trace.h"
#include "audio_memory.h"
#include "app_utils.h"
#ifdef DOLBY_AUDIO_ENABLE
#include "lwh.h"
#include "app_dolby_lwh.h"
#endif

#ifdef DOLBY_AUDIO_ENABLE

uint8_t         dolby_lwh_state;

lwh_state       *p_lwh;
//static heap_handle_t app_lwh_persistent_heap_handle = NULL;
//static heap_handle_t app_lwh_scratch_heap_handle = NULL;
void   *lwh_persistent_memory;
void *scratch_memory;

bool dolby_init_flag = false;

void app_set_dolby_lwh_state(DOLBY_STATE_t state)
{
    dolby_lwh_state = state;
    TRACE(0,"%s %d",__func__,dolby_lwh_state);
}

DOLBY_STATE_t app_get_dolby_lwh_state(void)
{
    TRACE(0,"%s %d",__func__,dolby_lwh_state);
    return dolby_lwh_state;
}

#if 0
static void app_lwh_persistent_heap_init(uint32_t size)
{
    uint8_t *lwh_mem_pool = NULL;
    
    syspool_get_buff(&lwh_mem_pool, size);
    app_lwh_persistent_heap_handle = heap_register(lwh_mem_pool,size);
}

static void *app_lwh_persistent_malloc(size_t size)
{
    app_lwh_persistent_heap_init(size);

    uint32_t lock = int_lock();
    void *ptr = heap_malloc(app_lwh_persistent_heap_handle, size);
    ASSERT(ptr, "%s size:%d", __func__, size);
    int_unlock(lock);

    return ptr;
}

void app_lwh_heap_free(heap_handle_t heap_handle,void *rmem)
{
    ASSERT(rmem, "%s rmem:%p", __func__, rmem);

    uint32_t lock = int_lock();
    heap_free(heap_handle,rmem);
    int_unlock(lock);
}


static void app_lwh_scratch_heap_init(uint32_t size)
{
    uint8_t *lwh_mem_pool = NULL;
    
    syspool_get_buff(&lwh_mem_pool, size);
    app_lwh_scratch_heap_handle = heap_register(lwh_mem_pool,size);
}

static void *app_lwh_scratch_malloc(size_t size)
{
    app_lwh_scratch_heap_init(size);

    uint32_t lock = int_lock();
    void *ptr = heap_malloc(app_lwh_scratch_heap_handle, size);
    ASSERT(ptr, "%s size:%d", __func__, size);
    int_unlock(lock);
    
    return ptr;
}
#endif

void app_dolby_lwh_init(unsigned long sample_rate)
{
    lwh_init_info   lwh_info;

/*
    if(codec_type_stream_get() == USER_CODEC_AAC)
           app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_104M);
       else
           app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);
*/

    if(dolby_init_flag)
    {
        return;
    }
    TRACE(0,"%s",__func__);
    
    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);
    
    /* The sample rate is fixed at initialisation time. If you want to change
    * sample rate, you will need to instantiate a new library. */
    lwh_info.sample_rate = sample_rate;
    lwh_info.dvlim_process_disable = 0;
    lwh_info.room_simulation_enable = 1;

    size_t lwh_persistent_size = lwh_query_memory(&lwh_info);
    TRACE(0,"lwh_persistent_size = %d",lwh_persistent_size);
    lwh_persistent_memory = (void*)audio_calloc(sizeof(uint8_t), lwh_persistent_size);

    size_t scratch_size = lwh_query_scratch();
    TRACE(0,"scratch_size = %d",scratch_size);
    scratch_memory = (void*)audio_calloc(sizeof(uint8_t), scratch_size);

    uint32_t ram_size_total = (lwh_persistent_size + scratch_size);
    TRACE(0,"%s ram_size_total = %d",__func__,ram_size_total);

    /* The lwh_init_info struct passed here must be the same as the one
    * passed to lwh_query_memory(). */
    p_lwh = lwh_init(&lwh_info, lwh_persistent_memory);
    TRACE(0,"%s p_lwh= 0x%x",__func__,(int)p_lwh);

    /* reset states for safe. */
    lwh_reset(p_lwh);

    dolby_init_flag = true;

}

#if 0
// Check whether there is an in-device Dolby decoder.
static bool check_if_dolby_device()
{
    for(int i=0; i<MediaCodecList.getCodecCount(); i++)
    {
        MediaCodecInfo info = MediaCodecList.getCodecInfoAt(i);
        if (info.isEncoder()) 
        {
            continue;
        }
        for ( String type : info.getSupportedTypes() )
        {
            if((type.equals("audio/ac4")) || (type.equals("audio/eac3")))
            {
                // There is an in-device Dolby AC-4 or DDP decoder.
                // You must set the stere virtualizer mode to 2 to disable the HRTF modeling
                dlbDolbyDevice = true;
            }
        }
    }
    return true;
}

static void update_controls(void)
{
    /* For Binaural input such as DAX devices output. Virtualizer mode should be set to 2
       to disable HRTF model but enable reverberation. */
    if (!check_if_dolby_device())
    {
        /* Disable virtualizer but enable reverberation */
        lwh_virtualizer_mode_set(p_lwh, 2);

        /* Set reverb amount */
        lwh_reverb_amount_set(p_lwh, 5);

        /* Set center reverb amount. The value set to lwh_center_reverb_amount is applied to the center channel
        in addition to the the lwh_reverb_amount */
        lwh_center_reverb_amount_set(p_lwh, 9);
    }

    /* For Stereo input such as non-DAX devices output, virtualizer mode should be set to 1
       to enable HRTF model as well as reverberation. */
    else
    {
        /* Enable virtualizer */
        lwh_virtualizer_mode_set(p_lwh, 1);

        /* Set reverb amount */
        lwh_reverb_amount_set(p_lwh, 5);

        /* Set center reverb amount. The value set to lwh_center_reverb_amount is applied to the center channel
        in addition to the the lwh_reverb_amount */
        lwh_center_reverb_amount_set(p_lwh, 9);
    }

}
#endif

void app_dolby_lwh_process(uint8_t *pcm_in, uint8_t *pcm_out, uint32_t pcm_in_length, uint32_t pcm_out_length)
{

    dlb_buffer input;
    dlb_buffer output;
    void *channel_pointers[MAX_EXAMPLE_IO_CHANNELS];

    /* Audio input and output is done using dlb_buffer structures. These have
    * an array of channel pointers, and a stride. We create two dlb_buffer
    * structures which are completely identical except for perhaps the channel
    * counts and strides. This means that processing will be done inplace.
    * We also set up our processing to be done on interleaved data, this is
    * mainly to simplify our IO code. Non-interleaved processing is possible
    * by changing the channel pointers and stride. */
    input.ppdata = channel_pointers;
    input.data_type = DLB_BUFFER_LONG_32;
    input.nchannel = INPUT_CHANNELS;
    input.nstride = INPUT_CHANNELS;

    /* We don't know the output channel count here yet, but we can set up
    * our channel pointers to handle the worst case now. */
    output.ppdata = channel_pointers;
    output.data_type = DLB_BUFFER_LONG_32;
    output.nchannel = OUTPUT_CHANNELS;
    output.nstride = OUTPUT_CHANNELS;

    //if(dolby_lwh_state == DOLBY_DISABLE)
    //{
    //    lwh_enable_set(p_lwh, 0);
    //}
    //else
    //{
    //    lwh_enable_set(p_lwh, 1);
    //}
    
    channel_pointers[0] = pcm_in;
    channel_pointers[1] = pcm_in+4;

    lwh_enable_set(p_lwh, 1);
    lwh_virtual_speaker_angle_set(p_lwh, SPEAKER_ANGLE);
    lwh_reverb_amount_set(p_lwh, REVERB_AMOUNT);
    lwh_center_reverb_amount_set(p_lwh, CENTER_REVERB_AMOUNT);

    //lwh_equalizer_enable_set(lwh, 0);


    lwh_process
        (p_lwh
        ,BLOCK_NUM
        ,&input
        ,&output
        ,OUTPUT_MODE
        ,scratch_memory
        );

    //update_controls(lwh);


    
}


static void inline spatial_audio_convert_24bit_to_32bit(int32_t * dst, const int32_t * src, uint32_t count)
{
    for(size_t i = 0; i < count; i++)
    {
        *(dst + i) = *(src + i) << 8;
    }
}

static void inline spatial_audio_convert_32bit_to_24bit(int32_t * dst, const int32_t * src, uint32_t count)
{
    for(size_t i = 0; i < count; i++)
    {
        *(dst + i) = *(src + i) >> 8;
    }
}


void app_dolby_algo_process(uint8_t *buf, uint32_t len)
{

    if(!dolby_lwh_state)
    {
        return;
    }

    if(ux_line_in_get_status())
    {
        return;
    }


    spatial_audio_convert_24bit_to_32bit((int32_t *) buf, (int32_t *) buf, len);
    app_dolby_lwh_process((uint8_t *)buf, (uint8_t *)buf,0,0);
    spatial_audio_convert_32bit_to_24bit((int32_t *) buf, (int32_t *) buf, len);

}

void dolby_audio_free(void)
{
    if(lwh_persistent_memory)
    {
        audio_free(lwh_persistent_memory);
    }
    
    if(scratch_memory)
    {
        audio_free(scratch_memory);
    }

    lwh_persistent_memory = NULL;
    scratch_memory = NULL;
}


void app_dolby_lwh_deinit(void)
{
    if(!dolby_init_flag)
    {
        return;
    }
    TRACE(0,"%s",__func__);
    
    dolby_init_flag = false;
    lwh_close(p_lwh);
    
    /* Note that the hop pointer is likely to be different to the
    * persistent_memory pointer, so we need to be careful to free
    * the correct pointer. */
    dolby_audio_free();
    
}

void is_dolby_successed(void)
{
    lwh_static_init();
    if(dlb_setup_succeeded())
    {
        TRACE(0,"dlb_setup succeed");
    }
    else
    {
        TRACE(0,"dlb_setup fail");
    }
}

#endif


