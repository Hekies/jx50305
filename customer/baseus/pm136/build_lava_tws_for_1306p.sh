#!/bin/bash

build_cmd="make T=best1306p -j \
	 BT_SERVICE_ENABLE=1 BES_OTA=1 TOTA_v2=1 \
     IIR_EQ_PROCESS_LR_2CH=0 \
     CAPSENSOR_WEAR=1 CAPSENSOR_FAC_CALCULATE=1 \
     ANC_ENABLE=1 \
     BOX_V3_BASEUS=1 \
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
