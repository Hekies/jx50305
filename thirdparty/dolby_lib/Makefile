cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(obj-y:.cpp=.o)


LIB_BIN_DIR := thirdparty/dolby_lib/lib


#obj-y += $(cur_dir)/dlb_sec_boot.a
#obj-y += $(cur_dir)/liblwh_cortex-m33_gf32_advanced_sec.a
#obj-y += $(cur_dir)/liblwh_cortex-m33_gf32_sec_basic.a
#obj-y := dlb_sec_boot.a $(src_obj)
obj-y := liblwh_cortex-m33_gf32_advanced_sec.a $(src_obj)
#obj-y := liblwh_cortex-m33_gf32_sec_basic.a $(src_obj)
#obj-y := liblwh_cortex-m33_gf32_sec_basic.a $(src_obj)






ccflags-y := \
    -Ithirdparty/userapi/spa_dummy_app/inc\
    -Iplatform/qc_application/qc_ui/inc \
    -Iplatform/qc_application/qc_drivers/inc \
    -Ibthost/service/bt_app/inc \
    -Ibthost/adapter/inc/bt\
	-Ibthost/adapter/inc/bt/common\
	-Ibthost/adapter/inc/adapter_service \
	-Ibthost/adapter/inc/ble/common\
    -Ibthost/stack/bt_if/inc \
    -Ibthost/stack/bt_profiles/inc \
	-Iapps/common\
	-Iapps/audioplayers\
    -Iapps/audioplayers/a2dp_decoder \
	-Iservices/audio_bt\
	-Iutils/heap\
	-Iutils/cqueue \
	-Ithirdparty/dolby_lib \
    -Ithirdparty/dolby_lib/inc \
    -Iapps/key \
    -Iapps/anc/inc \
    -Iservices/multimedia/audio/process/common/include

ifeq ($(SBC_REDUCE_SIZE),1)
ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc_reduce/inc \
	-Iservices/multimedia/audio/codec/sbc_reduce/src/inc
else
ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc/inc \
	-Iservices/multimedia/audio/codec/sbc/src/inc
endif



