/***************************************************************************
 *
 * Copyright 2023-2024 liwei
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <stdint.h>
#include "string.h"
#include "app_at.h"
#include "at_audio_cmd.h"
#include "user_audio.h"
#include "audio_anc.h"
#include "app_at_flash.h"
#include "ux_key.h"
#include "adapter_audio.h"
#include "codec_calib.h"
#include "system.h"
#include "app_factory.h"
#ifdef SPEECH_TX_THIRDPARTY_SNDP
#include "Soundplus_adapter.h"
#endif
#include "app_factory_audio.h"
#include "tws_msg_sync.h"
#include "app_bt_stream.h"
#ifdef PRODUCT_BO1165
#include "ux_main.h"
#endif

#ifdef SPEECH_TX_THIRDPARTY_SNDP
static void app_at_cmd_soundplus(uint8_t *buf, uint8_t len);
#endif
#ifdef CYWEE_ALGO
static void app_at_cmd_cywee(uint8_t *buf, uint8_t len);
#endif
static void app_at_cmd_set_volume(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_PM136
static void app_at_cmd_set_enc(uint8_t *buf, uint8_t len);
#endif

static void app_at_cmd_set_tmic(uint8_t *buf, uint8_t len);

static void app_at_cmd_anc(uint8_t *buf, uint8_t len);
static void app_at_cmd_audiomode(uint8_t *buf, uint8_t len);
static void app_at_cmd_fir(uint8_t *buf, uint8_t len);
static void app_at_cmd_eq(uint8_t *buf, uint8_t len);
static void app_at_cmd_snd_algo_lic(uint8_t *buf, uint8_t len);
#ifdef ANC_ENABLE
static void app_at_cmd_ancstatus(uint8_t *buf, uint8_t len);
#endif /*ANC_ENABLE*/
static void app_at_cmd_audioloop(uint8_t *buf, uint8_t len);
static void app_at_cmd_btsiri(uint8_t *buf, uint8_t len);
static void app_at_cmd_dac_calibration(uint8_t *buf, uint8_t len);
#ifdef PRODUCT_BO1165
static void app_at_cmd_openEnc(uint8_t *buf, uint8_t len);
static void app_at_cmd_closeEnc(uint8_t *buf, uint8_t len);
static void app_at_cmd_switch_dynamic_eq(uint8_t *buf, uint8_t len);
#ifdef DOLBY_AUDIO_ENABLE
static void app_at_cmd_ctrl_dolby(uint8_t *buf, uint8_t len);
#endif
#endif

const factory_at_handle_t_p factory_at_audio_cmd_handle_p[]=
{
#ifdef PRODUCT_PM136
    {"SET_VOLUME",                  app_at_cmd_set_volume},
    {"SET_ENC",                     app_at_cmd_set_enc},
    {"SET_TMIC",                    app_at_cmd_set_tmic},
#ifdef SPEECH_TX_THIRDPARTY_SNDP
    {"SOUNDPLUS",                   app_at_cmd_soundplus},
#endif
#ifdef CYWEE_ALGO
    {"CYWEE",                       app_at_cmd_cywee},
#endif
    {"ANC",                         app_at_cmd_anc},
    {"AUDIOMODE",                   app_at_cmd_audiomode},    
    {"FIR",                         app_at_cmd_fir},    
    {"EQ",                          app_at_cmd_eq},        
    {"SND_ALGO_LIC",                app_at_cmd_snd_algo_lic},
#ifdef ANC_ENABLE
    {"ANCSTATUS",                   app_at_cmd_ancstatus},
#endif /*ANC_ENABLE*/
    {"AUDIOLOOP",                   app_at_cmd_audioloop},  
    {"BTSIRI",                      app_at_cmd_btsiri}, 
    {"DAC_CALIBRATION",             app_at_cmd_dac_calibration},   //DAC校准

#else /*SANUO*/
    {"^SET_VOLUME",                  app_at_cmd_set_volume},
    {"^SET_TMIC",                    app_at_cmd_set_tmic},
#ifdef SPEECH_TX_THIRDPARTY_SNDP
    {"^SOUNDPLUS",                   app_at_cmd_soundplus},
#endif
#ifdef CYWEE_ALGO
    {"^CYWEE",                        app_at_cmd_cywee},
#endif
    {"^ANC",                         app_at_cmd_anc},
    {"^AUDIOMODE",                   app_at_cmd_audiomode},    
    {"^FIR",                         app_at_cmd_fir},    
    {"^EQ",                          app_at_cmd_eq},        
    {"^SND_ALGO_LIC",                app_at_cmd_snd_algo_lic},
#ifdef ANC_ENABLE
    {"^ANCSTATUS",                   app_at_cmd_ancstatus},
#endif /*ANC_ENABLE*/
    {"^AUDIOLOOP",                   app_at_cmd_audioloop},  
    {"^BTSIRI",                      app_at_cmd_btsiri}, 
    {"^DAC_CALIBRATION",             app_at_cmd_dac_calibration},   //DAC校准
    {"+B_CLOSEENC",                      app_at_cmd_closeEnc},
    {"+B_OPENENC",                      app_at_cmd_openEnc},
#ifdef DOLBY_AUDIO_ENABLE
    {"+B_TDOLBY",                      app_at_cmd_ctrl_dolby},
#endif
#ifdef PRODUCT_BO1165
    {"+B_DYEQSW",                      app_at_cmd_switch_dynamic_eq},
#endif
#endif

};

factory_at_function_handle_with_param at_audio_cmd_handle_check(const uint8_t *buf)
{
    for(uint8_t i = 0; i < ARRAY_SIZE(factory_at_audio_cmd_handle_p); i++)
    {
        if(strncmp((char*)buf, factory_at_audio_cmd_handle_p[i].string, strlen(factory_at_audio_cmd_handle_p[i].string))==0 &&
           strstr(factory_at_audio_cmd_handle_p[i].string, (char*)buf))
        {
            return factory_at_audio_cmd_handle_p[i].function;
        }
    }
    return NULL;
}

#ifdef SPEECH_TX_THIRDPARTY_SNDP
/*
AT指令：NT^SOUNDPLUS
*/
static void app_at_cmd_soundplus(uint8_t *buf, uint8_t len)
{
    int ret = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        ret = soundplus_auth_status();
        app_at_read_cmd_int_reply("SOUNDPLUS_LICENSE",ret, AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#endif

#ifdef CYWEE_ALGO
/*
AT指令：NT^CYWEE
*/
static void app_at_cmd_cywee(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("CYWEE_LICENSE",user_best_ibrt_struct.cywee_security_state, AT_CMD_REPLY_OK);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#endif

/*
AT指令：NT^SET_VOLUME
*/
static void app_at_cmd_set_volume(uint8_t *buf, uint8_t len)
{
    uint8_t mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);   
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        if(mode <= 16 && mode >= 0) 
        {
            app_bt_stream_volumeset(mode);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
            return;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#ifdef PRODUCT_PM136
/*
AT指令：NT^SET_ENC
*/
static void app_at_cmd_set_enc(uint8_t *buf, uint8_t len)
{
    uint8_t mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_ENC_OFF:
                SetMicResponse(mode);
#ifndef USER_STEREO_CFG    
#ifdef BOX_V3_BASEUS
                ux_factory_mic_test_tws_send_handle(&mode);
#endif
#endif
                break;
            case AT_ENC_OPEN:
                SetMicResponse(mode);
#ifndef USER_STEREO_CFG
#ifdef BOX_V3_BASEUS
                ux_factory_mic_test_tws_send_handle(&mode);
#endif
#endif
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#endif
/*
AT指令：NT^SET_TMIC
*/
static void app_at_cmd_set_tmic(uint8_t *buf, uint8_t len)
{
    uint8_t mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        mode = audio_sco_get_factory_select_mic();
        app_at_read_cmd_int_reply("^TMIC", mode, AT_CMD_REPLY_OK);      
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case MIC_TEST_NORMAl:
                SetMicResponse(mode);
#ifndef USER_STEREO_CFG
#ifdef BOX_V3_BASEUS
                ux_factory_mic_test_tws_send_handle(&mode);
#endif
#endif
                break;
            case MIC_TEST_TALK:
                SetMicResponse(mode);
#ifndef USER_STEREO_CFG
#ifdef BOX_V3_BASEUS
                ux_factory_mic_test_tws_send_handle(&mode);
#endif
#endif
                break;
            case MIC_TEST_FF:
                SetMicResponse(mode);
#ifndef USER_STEREO_CFG
#ifdef BOX_V3_BASEUS
                ux_factory_mic_test_tws_send_handle(&mode);
#endif
#endif
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^ANC
*/
static void app_at_cmd_anc(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
#ifdef ANC_ENABLE
        app_at_read_cmd_int_reply("ANC", (int)audio_anc_get_factory_test(), AT_CMD_REPLY_OK);
#endif
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
#ifdef ANC_ENABLE
            case AT_ANC_OFF:
                audio_anc_factory_test(USER_ANC_MODE_OFF);
                break;
            case AT_ANC_OPEN:
                audio_anc_factory_test(USER_ANC_MODE_STRONG);
                break;
            case AT_ANC_THROUGH:
                audio_anc_factory_test(USER_ANC_MODE_THROUGH);
                break;
#endif
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^AUDIOMODE
*/
static void app_at_cmd_audiomode(uint8_t *buf, uint8_t len)
{
    int audio_mode = -1;
    uint8_t temp[3] = {0};
    uint32_t index = 0;
    uint8_t audio_value = 0xff;

    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(audio_factory_dynamic_switch_get() == USER_DYNAMIC_OPEN)
        {
            app_at_read_cmd_int_reply("^AUDIOMOD", 3, AT_CMD_REPLY_OK); 
        }
        else if(audio_factory_dirac_switch_get() == USER_DIRAC_OPEN)
        {
            app_at_read_cmd_int_reply("^AUDIOMOD", 8, AT_CMD_REPLY_OK); 
        }
        else
        {
            app_at_read_cmd_int_reply("^AUDIOMOD", 0, AT_CMD_REPLY_OK); 
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        audio_mode = app_at_atoi((char *)buf);

        memset(&temp, 0x00, sizeof(temp));
        strcpy((char *)&temp[0],app_at_atoi_special_char((char *)buf, ',', &index));
        strcpy((char *)&temp[1],app_at_atoi_special_char((char *)buf, ',', &index));
        audio_value = app_at_atoi((char *)&temp[1]);

        switch(audio_mode) {
            case AT_AUDIO_MODE_VIRTUAL_BASS:
                AT_TRACE(0, "AT_AUDIO_MODE_VIRTUAL_BASS: %d", audio_value);
                if(audio_value == AT_AUDIO_MODE_STATUS_CLOSE || audio_value == AT_AUDIO_MODE_STATUS_OPEN)
                {
                    switch(audio_value) {
                        case AT_AUDIO_MODE_STATUS_CLOSE:
                            audio_factory_dynamic_boost_switch_set(USER_DYNAMIC_CLOSE);
                            break;
                        case AT_AUDIO_MODE_STATUS_OPEN:
                            audio_factory_dynamic_boost_switch_set(USER_DYNAMIC_OPEN);
                            break;
                        default:
                            break;
                    }
                    sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, audio_value, AT_REPLY_OK);
                }
                else if(audio_value == AT_AUDIO_MODE_STATUS_QUERY)
                {
                    if(audio_factory_dynamic_switch_get() == USER_DYNAMIC_OPEN)
                    {
                        sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, 1, AT_REPLY_OK);
                    }
                    else
                    {
                        sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, 0, AT_REPLY_OK);
                    }
                }
                else
                {
                    sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, audio_value, AT_REPLY_ERROR);
                }
                break;
            case AT_AUDIO_MODE_DIRAC:
                AT_TRACE(0, "AT_AUDIO_MODE_DIRAC: %d", audio_value);
                if(audio_value == AT_AUDIO_MODE_STATUS_CLOSE || audio_value == AT_AUDIO_MODE_STATUS_OPEN)
                {
                    switch(audio_value) {
                        case AT_AUDIO_MODE_STATUS_CLOSE:
                            audio_dirac_set_enable(false);
                            break;
                        case AT_AUDIO_MODE_STATUS_OPEN:
                            audio_dirac_set_enable(true);
                            break;
                        default:
                            break;
                    }
                    sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, audio_value, AT_REPLY_OK);
                }
                else if(audio_value == AT_AUDIO_MODE_STATUS_QUERY)
                {
                    if(audio_factory_dirac_switch_get() == USER_DIRAC_OPEN)
                    {
                        sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, 1, AT_REPLY_OK);
                    }
                    else
                    {
                        sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, 0, AT_REPLY_OK);
                    }
                }
                else
                {
                    sprintf(app_at_get_tx_reply_data(), "\r\n^AUDIOMODE %d,:%d%s",  audio_mode, audio_value, AT_REPLY_ERROR);
                }
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^FIR
*/
static void app_at_cmd_fir(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^FIR", audio_factory_fir_anc_get(), AT_CMD_REPLY_OK); 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_FIR_CLOSE:
                audio_factory_fir_anc_set(USER_FIR_CLOSE);
                break;
            case AT_FIR_OPEN:
                audio_factory_fir_anc_set(USER_FIR_OPEN);
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

factory_speaker_iir_eq_config at_speaker_iir_cfg ={0};
#define IIR_NUM 6
#define REPLY_HEAD_LEN 7
static void at_eq_buf_analysis(uint8_t *buf, uint8_t len)
{
    uint8_t mode = app_at_atoi((char *)buf);
    uint8_t eq_offset = 0;
    uint8_t eq_len = 0;
    uint16_t eq_crc = 0;
    uint8_t eq_conut = REPLY_HEAD_LEN;

    switch(mode) {
        case AT_EQ_BYPASS:
            audio_factory_eq_bypass_set(FACTORY_EQ_BYPASS_OPEN);
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
            break;
        case AT_EQ_BALANCE:
            audio_factory_eq_bypass_set(FACTORY_EQ_BYPASS_CLOSE);
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
            break;
        case AT_EQ_CFG_CLEAR:
            memset((void*)&at_speaker_iir_cfg, 0, sizeof(at_speaker_iir_cfg));
            at_spk_calib_write_to_flash((FACTORY_IIR_CFG_T *)&at_speaker_iir_cfg.eq_cfg, 0, 0);
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
            adapter_audio_update_eq_cfg();
            audio_set_eq_mode_change(true);
            break;
        case AT_EQ_WRITE_CFG:
            memset((void*)&at_speaker_iir_cfg, 0, sizeof(at_speaker_iir_cfg));
            eq_offset = 3;
            AT_TRACE(0,"buf[eq_offset]:%02x, buf[eq_offset + 1]:%02x", buf[eq_offset], buf[eq_offset + 1]);
            at_speaker_iir_cfg.eq_len = uint16_t(buf[eq_offset + 1] << 8 | buf[eq_offset]);

            if(at_speaker_iir_cfg.eq_len < 12 || at_speaker_iir_cfg.eq_len > ((IIR_NUM+1)*sizeof(FACTORY_IIR_T)+12)){
                sprintf(app_at_get_tx_reply_data(), "\r\n^EQ:%02d data len error %s", mode, AT_REPLY_ERROR);
                return;
            }
            eq_offset = eq_offset +2;
            AT_TRACE(0,"buf[1]:%02x, buf[2]:%02x, buf[3]:%02x, buf[4]:%02x", buf[eq_offset], buf[eq_offset + 1], buf[eq_offset + 2], buf[eq_offset + 3]);
            memcpy((void *)&at_speaker_iir_cfg.eq_cfg.gain0,(void *)&buf[eq_offset],4);
            eq_offset =eq_offset+4;
            AT_TRACE(0,"buf[1]:%02x, buf[2]:%02x, buf[3]:%02x, buf[4]:%02x", buf[eq_offset], buf[eq_offset + 1], buf[eq_offset + 2], buf[eq_offset + 3]);
            memcpy((void *)&at_speaker_iir_cfg.eq_cfg.gain1,(void *)&buf[eq_offset],4);
            eq_offset =eq_offset+4;
            AT_TRACE(0,"buf[1]:%02x, buf[2]:%02x, buf[3]:%02x, buf[4]:%02x", buf[eq_offset], buf[eq_offset + 1], buf[eq_offset + 2], buf[eq_offset + 3]);
            at_speaker_iir_cfg.eq_cfg.num = (int)(buf[eq_offset+3]<<24|buf[eq_offset+2]<<16|buf[eq_offset+1]<<8|buf[eq_offset]);
            eq_offset =eq_offset+4; 
            AT_TRACE(0,"num:%d, sizeof %d", at_speaker_iir_cfg.eq_cfg.num, sizeof(FACTORY_IIR_T));

            if(at_speaker_iir_cfg.eq_cfg.num >= 0 && at_speaker_iir_cfg.eq_cfg.num <= IIR_NUM){
                eq_len = at_speaker_iir_cfg.eq_cfg.num*sizeof(FACTORY_IIR_T);
                AT_TRACE(0,"eq_len:%d", eq_len);
                memcpy(at_speaker_iir_cfg.eq_cfg.param,(FACTORY_IIR_T*)&buf[eq_offset],eq_len);
                eq_crc = at_crc16((const uint8_t *)&buf[eq_offset], eq_len);
                eq_offset =eq_offset+eq_len;
                AT_TRACE(0,"buf[1]:%02x, buf[2]:%02x", buf[eq_offset], buf[eq_offset + 1]);
                at_speaker_iir_cfg.crc16= (uint16_t) (buf[eq_offset] << 8 | buf[eq_offset+1]);
                
                AT_TRACE(0,"eq_crc:%04x, at_speaker_iir_cfg.crc16:%04x", eq_crc, at_speaker_iir_cfg.crc16);
                if(eq_crc != at_speaker_iir_cfg.crc16){
                    sprintf(app_at_get_tx_reply_data(), "\r\n^EQ:%02d crc16 error %s", mode, AT_REPLY_ERROR);
                }else{
                        AT_TRACE(0, " gain0:%d/10 gain1:%d/10 num:%d", (int)(at_speaker_iir_cfg.eq_cfg.gain0*10),(int)(at_speaker_iir_cfg.eq_cfg.gain1*10),(int)at_speaker_iir_cfg.eq_cfg.num);
                        for(uint8_t i = 0;i < at_speaker_iir_cfg.eq_cfg.num;i ++)
                        {
                            AT_TRACE(0, "type:%d,gain:%d/10,fc:%d,Q:%d/1000", at_speaker_iir_cfg.eq_cfg.param[i].type ,(int)(at_speaker_iir_cfg.eq_cfg.param[i].gain*10), \
                            (int)at_speaker_iir_cfg.eq_cfg.param[i].fc,(int)(at_speaker_iir_cfg.eq_cfg.param[i].Q*1000));
                        }
                        at_spk_calib_write_to_flash((FACTORY_IIR_CFG_T *)&at_speaker_iir_cfg.eq_cfg,eq_crc,eq_len+12);//lens = FACTORY_IIR_T*num +gain0+gain1+num
                        sprintf((char *)app_at_get_tx_reply_data(), "%s", AT_REPLY_OK);
                        adapter_audio_update_eq_cfg();
                        audio_set_eq_mode_change(true);
                    }
            }else{
                    sprintf((char *)app_at_get_tx_reply_data(), "\r\n^EQ:%02d eq num error%s", mode, AT_REPLY_ERROR);
                    // error data;
            }           
            break;
        case AT_EQ_READ_CFG:
            memset(&at_speaker_iir_cfg, 0, sizeof(factory_speaker_iir_eq_config));
            at_spk_calib_read_to_flash(&at_speaker_iir_cfg);
            if(at_speaker_iir_cfg.eq_cfg.num ==0){
                sprintf((char *)app_at_get_tx_reply_data(), "^EQ:%02d, data is NULL%s", mode, AT_REPLY_OK);
                eq_conut = strlen((const char *)app_at_get_tx_reply_data);
            }else{
                AT_TRACE(0, "[EQ_CALIB] at_speaker_iir_cfg.eq_cfg.num :%d",at_speaker_iir_cfg.eq_cfg.num);
                AT_TRACE(0, "[EQ_CALIB] at_speaker_iir_cfg.eq_cfg.eq_len :%x",at_speaker_iir_cfg.eq_len);
                sprintf((char *)app_at_get_tx_reply_data(), "^EQ:%02d,", mode);
                app_at_get_tx_reply_data_temp(eq_conut++, (uint8_t)(at_speaker_iir_cfg.eq_len & 0x00ff));
                app_at_get_tx_reply_data_temp(eq_conut++, (uint8_t)(at_speaker_iir_cfg.eq_len & 0xff00)>>8);                
                
                AT_TRACE(0, "[EQ_CALIB] 1 eq_conut:%d",eq_conut );
                app_at_tx_reply_dump_hex(eq_conut);
                unsigned char *temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.gain0;
                for(int i = 0; i < 4; i++) {
                    app_at_get_tx_reply_data_temp(eq_conut++, temp[i]);
                    AT_TRACE(0, "[EQ_CALIB] 111 :%x",temp[i]);
                }
                temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.gain1;
                for(int i = 0; i < 4; i++) {
                    app_at_get_tx_reply_data_temp(eq_conut++, temp[i]);
                    AT_TRACE(0, "[EQ_CALIB] 222 :%x",temp[i]);
                }
                temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.num;
                for(int i = 0; i < 4; i++) {
                    app_at_get_tx_reply_data_temp(eq_conut++, temp[i]);
                    AT_TRACE(0, "[EQ_CALIB] 333 :%x",temp[i]);
                }
                AT_TRACE(0, "[EQ_CALIB] 2 eq_conut:%d",eq_conut );
                app_at_tx_reply_dump_hex(eq_conut);

                for(unsigned char i=0;i<at_speaker_iir_cfg.eq_cfg.num;i++)
                {
                    temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.param[i].type;
                    for(int j = 0; j < 4; j++) {
                        app_at_get_tx_reply_data_temp(eq_conut++, temp[j]);
                        AT_TRACE(0, "[EQ_CALIB] 4444 :%x",temp[j]);
                    }
                    temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.param[i].gain;
                    for(int j = 0; j < 4; j++) {
                        app_at_get_tx_reply_data_temp(eq_conut++, temp[j]);
                        AT_TRACE(0, "[EQ_CALIB] 5555 :%x",temp[j]);
                    }
                    temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.param[i].fc;
                    for(int j = 0; j < 4; j++) {
                        app_at_get_tx_reply_data_temp(eq_conut++, temp[j]);
                        AT_TRACE(0, "[EQ_CALIB] 6666 :%x",temp[j]);
                    }
                    temp = (unsigned char *)&at_speaker_iir_cfg.eq_cfg.param[i].Q;
                    for(int j = 0; j < 4; j++) {
                        app_at_get_tx_reply_data_temp(eq_conut++, temp[j]);
                        AT_TRACE(0, "[EQ_CALIB] 7777 :%x",temp[j]);
                    }
                }
                AT_TRACE(0, "[EQ_CALIB] 3 eq_conut:%d",eq_conut );
                app_at_tx_reply_dump_hex(eq_conut);
                
                AT_TRACE(0, "[EQ_CALIB] 3 eq_conut:%04x", at_speaker_iir_cfg.crc16 );
                app_at_get_tx_reply_data_temp(eq_conut++, (at_speaker_iir_cfg.crc16 & 0xff00)>>8);
                app_at_get_tx_reply_data_temp(eq_conut++, (at_speaker_iir_cfg.crc16 & 0x00ff));  
                app_at_get_tx_reply_data_temp(eq_conut++, 0x0D);
                app_at_get_tx_reply_data_temp(eq_conut++, 0x0A);               
                AT_TRACE(0, "[EQ_CALIB] 4 eq_conut:%d",eq_conut );
                app_at_tx_reply_dump_hex(eq_conut);
                app_at_cmd_set_reply_status(true);
                app_at_answer_cmd_hex(eq_conut);
            }
            break;
        default:
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
            return;
            break;
    }    
}

/*
AT指令：NT^EQ
*/
static void app_at_cmd_eq(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        AT_TRACE(1, "rx buff len:%d", len);
        DUMP8("%02x ",buf, len);
        at_eq_buf_analysis(buf, len);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^SND_ALGO_LIC
*/
static void app_at_cmd_snd_algo_lic(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(audio_factory_get_sndp_license() == SNDP_LICENSE_PASS)
        {
            app_at_read_cmd_int_reply("^SND_ALGO_LIC", 1, AT_CMD_REPLY_OK); 
        }
        else
        {
            app_at_read_cmd_int_reply("^SND_ALGO_LIC", 0, AT_CMD_REPLY_OK); 
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#ifdef ANC_ENABLE
/*
AT指令：NT^ANCSTATUS
*/
static void app_at_cmd_ancstatus(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        switch(adapter_audio_get_anc_use_mode()) {
            case AT_ANC_STATUS_OFF:
                app_at_read_cmd_int_reply("^ANCSTATUS", 0, AT_CMD_REPLY_OK); 
                break;
            case AT_ANC_STATUS_THROUGH:
                app_at_read_cmd_int_reply("^ANCSTATUS", 1, AT_CMD_REPLY_OK); 
                break;
            case AT_ANC_STATUS_LOW:
                app_at_read_cmd_int_reply("^ANCSTATUS", 2, AT_CMD_REPLY_OK); 
                break;
            case AT_ANC_STATUS_HIGH:
                app_at_read_cmd_int_reply("^ANCSTATUS", 3, AT_CMD_REPLY_OK); 
                break;
            case AT_ANC_STATUS_MIDDLE:
                app_at_read_cmd_int_reply("^ANCSTATUS", 4, AT_CMD_REPLY_OK); 
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                break;
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}
#endif

/*
AT指令：NT^AUDIOLOOP
*/
static void app_at_cmd_audioloop(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        app_at_read_cmd_int_reply("^ANCSTATUS", 1, AT_CMD_REPLY_OK); 
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);
        mode = app_at_atoi((char *)buf);
        switch(mode) {
            case AT_LOOP_OFF:
                set_audioloop(false,APP_SYSFREQ_52M,0);
                break;
            case AT_LOOP_TALK:
                set_audioloop(false,APP_SYSFREQ_52M,0); 
                set_audioloop(true,APP_SYSFREQ_52M,1);                
                break;
            case AT_LOOP_FF:
                set_audioloop(false,APP_SYSFREQ_52M,0); 
                set_audioloop(true,APP_SYSFREQ_52M,2);                 
                break;
            default:
                app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
                return;
                break;
        }
        app_at_write_cmd_reply(AT_CMD_REPLY_OK);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^BTSIRI
*/
static void app_at_cmd_btsiri(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(audio_get_open_siri_flag())
        {
            app_at_read_cmd_int_reply("^SIRI", 1, AT_CMD_REPLY_OK);
        }
        else
        {
            app_at_read_cmd_int_reply("^SIRI", 0, AT_CMD_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

/*
AT指令：NT^DAC_CALIBRATION
*/
static void app_at_cmd_dac_calibration(uint8_t *buf, uint8_t len)
{
    int mode = -1;
    AT_TRACE(1, "%s enter", __func__);

    if(app_at_cmd_get_write_read() == AT_CMD_READ)
    {
        if(codec_dac_dc_is_valid())
        {
            sprintf(app_at_get_tx_reply_data(), "\r\n^DAC_CALIBRATION SUCCESS%s", AT_REPLY_OK);
        }
        else
        {
            sprintf(app_at_get_tx_reply_data(), "\r\n^DAC_CALIBRATION FAIL%s", AT_REPLY_OK);
        }
    }
    else if(app_at_cmd_get_write_read() == AT_CMD_WRITE)
    {
        AT_TRACE(1, "rx buff:%s", buf);

        mode = app_at_atoi((char *)buf);
        if(mode)
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_OK);
            user_timer_ctrl_stop((uint32_t)codec_dac_dc_reset);
            user_timer_ctrl_start(500, (uint32_t)codec_dac_dc_reset, 0, 0, 0);
        }
        else
        {
            app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        }
    }
    else
    {
        app_at_write_cmd_reply(AT_CMD_REPLY_ERROR);
        AT_TRACE(0, "%s error", __func__);
    }
}

#ifdef PRODUCT_BO1165
static void app_at_cmd_openEnc(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:{
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_EXE:{
            u8 mode = MIC_TEST_NORMAl;
            SetMicResponse(mode);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

static void app_at_cmd_closeEnc(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:{
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_EXE:{
            u8 mode = MIC_TEST_TALK;
            SetMicResponse(mode);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}

#ifdef DOLBY_AUDIO_ENABLE
extern "C" int dlb_setup_succeeded(void);
static void app_at_cmd_ctrl_dolby(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:{
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{
            APP_AT_CMD_RSP("\r\n%cbud:%d\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R',dlb_setup_succeeded());
        }
        break;
        case AT_CMD_WRITE:{            
            int mode = app_at_atoi((char *)buf);
            if(mode < AUDIO_DOLBY_MODE_CLOSE || mode > AUDIO_DOLBY_MODE_MOVIE){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            audio_set_dolby_mode((AUDIO_DOLBY_MODE_T)mode);
            APP_AT_CMD_RSP("\r\n%cbud ok\r\n",(ux_get_ear_side() == UX_EAR_SIDE_LEFT)?'L':'R');
        }
        break;
    }
}
#endif

static void app_at_cmd_switch_dynamic_eq(uint8_t *buf, uint8_t len)
{
    AT_TRACE(1, "%s enter", __func__);
    AT_TRACE(1, "rx buff:%s", buf);
    switch(app_at_cmd_get_write_read()){
        default:{
            APP_AT_CMD_RSP(AT_REPLY_ERROR);
            AT_TRACE(0, "%s error", __func__);
        }
            break;
        case AT_CMD_READ:{
            APP_AT_CMD_RSP("\r\neq switch:%d\r\n",(uint8_t)audio_get_dynamic_eq_switch());
        }
        break;
        case AT_CMD_WRITE:{
            int is_switch = app_at_atoi((char *)buf);
            if(is_switch < AUDIO_DYNAMIC_EQ_SWITCH_OFF || is_switch > AUDIO_DYNAMIC_EQ_SWITCH_ON){
                APP_AT_CMD_RSP(AT_REPLY_ERROR);
                break;
            }
            audio_set_dynamic_eq_switch((bool)is_switch);
            APP_AT_CMD_RSP("\r\neq switch ok\r\n");
        }
        break;
    }
}
#endif
