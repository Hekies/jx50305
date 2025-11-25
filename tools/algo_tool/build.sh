#!/bin/bash
#./tools/algo_tool/build.sh 1306p OTA
CMD1=$1
CMD2=$2
# RAM_SIZE=0x160000 

if [[ $CMD1 == "1306p" ]];
then
CHIP_CORE="best1306p"
elif [[ $CMD1 == "1502p" ]];
then
CHIP_CORE="best1502p"
fi

#-------------------------------------------------------------------------------------------------------------------------
build_otacopy_cmd="make T=prod_test/ota_copy CHIP=$CHIP_CORE DEBUG=1 -j40 \
	FLASH_SECURITY_REGISTER=1 FLASH_SIZE=0x400000 \
	SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1 \
	SECURE_BOOT=1 USER_SECURE_BOOT=1 OTA_REBOOT_FLASH_REMAP=1 \
	DOLBY_AUDIO_ENABLE=1 \
"
build_cmse_cmd="make T=arm_cmse DEBUG=1 -j40 CHIP=$CHIP_CORE \
	FLASH_SIZE=0x400000 FLASH_SECURITY_REGISTER=1 \
	TZ_ROM_UTILS_IF=0 ROM_UTILS_ON=0 CRC32_ROM=1 CMSE_RAM_RAMX_LEND_NSE=1 \
	SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1 SE_OTP_DEMO_TEST=1 CMSE_CRYPT_TEST_DEMO=1 MBEDTLS_CONFIG_FILE="config-rsa.h" \
	SECURE_BOOT=1 USER_SECURE_BOOT=1 \
	OTA_CODE_OFFSET=0x20000 LARGE_SE_RAM=0 FLASH_LOW_SPEED=1 ULTRA_LOW_POWER=1 \
	DOLBY_AUDIO_ENABLE=1 \
"
export PROTOCOL_SELECTION=BASEUS_V2
build_cmd="make T=$CHIP_CORE -j40 DEBUG=1 \
	A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 CHIP_HAS_CP=0 \
	LIBC_ROM=0 ARM_CMNS=1 TZ_ROM_UTILS_IF=0 ROM_UTILS_ON=0 LARGE_SE_RAM=0 \
	SECURE_BOOT=1 USER_SECURE_BOOT=0 \
	FLASH_SIZE=0x400000 TRACE_BUF_SIZE=24*1024 RAMCP_SIZE=0x4E000 RAMCPX_SIZE=0x11000 OS_DYNAMIC_MEM_SIZE=0x5900 FAST_XRAM_SECTION_SIZE=0x9800 \
	DOLBY_AUDIO_ENABLE=0 SPA_AUDIO_ENABLE=0 SPA_AUDIO_SEC=0 A2DP_LDAC_ON=0 \
	TOTA_v2=1 GFPS_ENABLE=0 \
	BES_OTA=1 ARM_CMNS_OTA=1 OTA_CODE_OFFSET=0x80000 \
	POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
"
build_otacopy_cmd_cust="make T=prod_test/ota_copy CHIP=best1306p DEBUG=1 -j40 \
	FLASH_SECURITY_REGISTER=1 FLASH_SIZE=0x400000 \
	SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1 \
	SECURE_BOOT=1 USER_SECURE_BOOT=1 OTA_REBOOT_FLASH_REMAP=0 SECURE_BOOT_WORKAROUND_SOLUTION=1 \
	DEBUG=1 DEBUG_PORT=1 OTA_TZ_ENABLE=1 OTA_BIN_COMPRESSED=1 \
"
build_cmse_cmd_cust="make T=arm_cmse DEBUG=0 -j40 CHIP=best1306p \
	FLASH_SIZE=0x400000 FLASH_SECURITY_REGISTER=1 \
	TZ_ROM_UTILS_IF=0 ROM_UTILS_ON=0 CRC32_ROM=1 \
	CMSE_RAM_RAMX_LEND_NSE=0 SE_OTP_DEMO_TEST=1 CMSE_CRYPT_TEST_DEMO=1 MBEDTLS_CONFIG_FILE="config-rsa.h" \
    SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1 \
	SECURE_BOOT=1 USER_SECURE_BOOT=1 OTA_CODE_OFFSET=0x20000 SECURE_BOOT_WORKAROUND_SOLUTION=1 \
	FLASH_LOW_SPEED=1 ULTRA_LOW_POWER=1 OSC_26M_X4_AUD2BB=1 OPT_LEVEL=s  OSC_26M_X8_AUD2BB=1\
	RC_CLK_ENABLE=0 GEN_LIB=1 \
	LARGE_SE_RAM=1 FLASH_PROTECTION=1 OTA_TZ_ENABLE=1 DEBUG_PORT=1 TRACE_BAUD_RATE=1152000 DOLBY_AUDIO_ENABLE=1 DOLBY_AUDIO_DAW_ENABLE=1 PRODUCT_PM136=1 \
"
build_cmd_cust="make T=best1306p -j40 DEBUG=1 \
	OSC_26M_X8_AUD2BB=1\
	LIBC_ROM=0 ARM_CMNS=1 TZ_ROM_UTILS_IF=0 ROM_UTILS_ON=0 \
	LARGE_SE_RAM=1 OSC_26M_X4_AUD2BB=1 \
	SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1 \
	SECURE_BOOT=1 USER_SECURE_BOOT=0 SECURE_BOOT_WORKAROUND_SOLUTION=1 \
	BES_OTA=1 ARM_CMNS_OTA=1 OTA_TZ_ENABLE=1 OTA_CODE_OFFSET=0x80000 OTA_BIN_COMPRESSED=1 \
	FLASH_SIZE=0x400000 TRACE_BUF_SIZE=1*1024  \
	OS_DYNAMIC_MEM_SIZE=0x6800  \
	TOTA_v2=0 GFPS_ENABLE=0 \
	FLASH_REMAP=0 COMBO_CUSBIN_IN_FLASH=1 \
	DOLBY_AUDIO_ENABLE=1 DOLBY_AUDIO_DAW_ENABLE=1 \
	IIR_EQ_PROCESS_LR_2CH=1 A2DP_LDAC_ON=1\
	AUDIO_BASS_ENHANCER=0\
	A2DP_AAC_ON=1 SPEECH_TX_2MIC_NS8=0  HW_DAC_IIR_EQ_PROCESS=1 AUDIO_DYNAMIC_BOOST=0 AUDIO_DRC=1 AUDIO_LIMITER=0 \
	BLE=1 GEN_LIB=0 BT_SERVICE_ENABLE=1 ANC_ENABLE=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 ANC_APP=0 ASSIST_LOW_RAM_MOD=0\
	BOX_V3_BASEUS=1 FAST_TIMER_COMPENSATE=1 AGING_TEST=1\
	CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_FAC_CALCULATE=1 CAPSENSOR_TRACE_DEBUG=0\
	CHIP_CAPSENSOR_VER=4 CAPSENSOR_FP_MODE=0 CAPSENSOR_MEDIAN_FILTERING=1 \
	CAPSENSOR_WEAR_USE_ONE_PAD=1 CAPSENSOR_SPP_SERVER=0 \
	CAPSENSOR_TOUCH=0\
	ANC_ASSIST_ENABLED=0 VOICE_ASSIST_ONESHOT_ADAPTIVE_ANC=0 AUDIO_ADJ_EQ_REV=0 OPT_LEVEL=s AUDIO_DYNAMIC_EQ=0 \
	SW_IIR_EQ_PROCESS=1\
	AUDIO_RESAMPLE=1 SPEECH_TX_THIRDPARTY=0 SPEECH_TX_DC_FILTER=0 SPEECH_TX_AEC2FLOAT=0\
	SPEECH_TX_NS3=0 SPEECH_TX_2MIC_NS2=0 SPEECH_TX_COMPEXP=0 SPEECH_TX_EQ=0\
	SPEECH_TX_POST_GAIN=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_EQ=0 SPEECH_RX_POST_GAIN=0 \
	SPEECH_TX_THIRDPARTY_SNDP=1 SNDP_TX_AI_ENABLE=1 TRACE_BAUD_RATE=1152000\
	MUTE_FRAME_DETECT=1 AFH_ASSESS=1 AF_STREAM_ID_0_PLAYBACK_FADEOUT=1\
	CYWEE_ALGO=1 CYWEE_ALGO_LICENSE_IN_FALSH=1 PRODUCT_PM136=1 TEST_VERSION=0
	"
dolby_cfg="DOLBY_AUDIO_ENABLE=1 DOLBY_AUDIO_DAW_ENABLE=1 SPA_AUDIO_ENABLE=1 SPA_AUDIO_SEC=1"
cp_cfg="A2DP_CP_ACCEL=1 SCO_CP_ACCEL=1 CHIP_HAS_CP=1 NO_OVERLAY=0"
no_cp_cfg="A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 CHIP_HAS_CP=0 NO_OVERLAY=0 FAST_XRAM_SECTION_SIZE=0x10000 RAMCPX_SIZE=0 RAMCP_SIZE=0"
gen_lib="GEN_LIB=1"
#-------------------------------------------------------------------------------------------------------------------------
#-------------------------------------------------------------------------------------------------------------------------
if [[ "$build_cmse_cmd" ]]; then
	chmod 777 ./tools/fill_sec_base.pl
fi

if [[ $CMD2 == "clean" ]];
then
	$build_otacopy_cmd	 -s clean
	$build_cmse_cmd 	 -s clean
	$build_cmd 		 -s clean
	echo "clean end"
exit

#-------------------------------------------------------------------------------------------------------------------------
elif [[ $CMD2 == "OTA" ]];
then
	$build_otacopy_cmd	 -s clean
	$build_cmse_cmd 	 -s clean
	$build_cmd 	         -s clean

	$build_otacopy_cmd 
	$build_cmse_cmd 
	$build_cmd 
elif [[ $CMD2 == "OTA_CUST" ]];
then
	$build_otacopy_cmd_cust	 -s clean
	$build_cmse_cmd_cust 	 -s clean
	$build_cmd_cust 	     -s clean

	$build_otacopy_cmd_cust
	$build_cmse_cmd_cust

	#双核
	$build_cmd_cust $dolby_cfg $cp_cfg

	#单核
	#$build_cmd_cust $dolby_cfg $no_cp_cfg
#-------------------------------------------------------------------------------------------------------------------------
elif [[ $CMD2 == "lst" ]];
then
	$build_cmse_cmd lst
	$build_cmd 		lst
	echo "lst build end"
#-------------------------------------------------------------------------------------------------------------------------
else
	$build_cmd_cust
	echo "normal build"
	echo " "
fi

#-------------------------------------------------------------------------------------------------------------------------
#copy ota bin
otabin_path=tools/algo_tool/ota_bin
rm -rf $otabin_path
mkdir $otabin_path

if [[ "$build_otacopy_cmd" ]];then
cp -f out/prod_test/ota_copy/ota_copy.bin $otabin_path
fi

if [[ "$build_cmse_cmd" ]];then
cp -f out/arm_cmse/arm_cmse.bin $otabin_path
fi

#-------------------------------------------------------------------------------------------------------------------------

#-------------------------------------------------------------------------------------------------------------------------
if [[ "$build_compressed_cmd" ]] || [[ "$build_crc_cmd" ]]
then
echo " "
echo "|-------------------------------|"
echo "|      bin compressed crc       |"
echo "|-------------------------------|"
    $build_compressed_cmd
    $build_crc_cmd
fi

#-------------------------------------------------------------------------------------------------------------------------
chmod 777 ./tools/algo_tool/find.sh
dirname="tools/algo_tool"
sed -i 's/\r//' $dirname/find.sh
. $dirname/find.sh

#-------------------------------------------------------------------------------------------------------------------------
[ "$bin_ota_sh" ] &&{
	chmod 777 ./tools/algo_tool/bin_ota.sh
	dirname="tools/algo_tool"
	sed -i 's/\r//' $dirname/bin_ota.sh
	. $dirname/bin_ota.sh
}
-------------------------------------------------------------------------------------------------------------------------
