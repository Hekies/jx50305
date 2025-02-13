#!/bin/bash

build_cmd="make T=best1306p -j \
            BT_SERVICE_ENABLE=1 BES_OTA=1 TOTA_v2=1 OTA_BIN_COMPRESSED=1 \
            IIR_EQ_PROCESS_LR_2CH=1 A2DP_LDAC_ON=1\
            CAPSENSOR_WEAR=1 CAPSENSOR_FAC_CALCULATE=1 CAPSENSOR_TRACE_DEBUG=0 \
            ANC_ENABLE=0 SPEECH_TX_2MIC_NS8=1 SPEECH_TX_3MIC_NS=0 \
            USER_DOLBY_CFG=0 DOLBY_AUDIO_ENABLE=0 \
            AUDIO_BASS_ENHANCER=1 \
            BOX_V3_BASEUS=1 \
            CAPSENSOR_ENABLE=1 CHIP_CAPSENSOR_VER=4 CAPSENSOR_FP_MODE=1 CAPSENSOR_MEDIAN_FILTERING=1 \
            CAPSENSOR_SPP_SERVER=1 CAPSENSOR_WEAR_USE_ONE_PAD=1 \
            FAST_TIMER_COMPENSATE=1 \
            A2DP_CP_ACCEL=1 SCO_CP_ACCEL=1 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 AUDIO_DYNAMIC_BOOST=0 TRACE_BUF_SIZE=35*1024 \
            BES_LIB_DIR=lib/bes AGING_TEST=1 2>build_log.txt"

build_ota_cmd="make T=prod_test/ota_copy -j CHIP=best1306p OTA_BIN_COMPRESSED=1 BES_LIB_DIR=lib/bes "

if [[ $1 == "clean" ]];
then
    make T=best1306p clean
elif [[ $1 == 'display_err' ]];
then
    $build_cmd
elif [[ $1 == 'gen_lib' ]];
then
    $build_cmd GEN_LIB=1 DEBUG=1
    $build_ota_cmd GEN_LIB=1

elif [[ $1 == 'lst' ]];
then
    $build_cmd lst
elif [[ $1 == 'ota' ]];
then
    $build_ota_cmd
else
    $build_cmd 2>build_log2.txt
    $build_ota_cmd 2>build_log3.txt
fi
