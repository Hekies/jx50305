cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(obj-y:.cpp=.o)


LIB_BIN_DIR := thirdparty/cywee/lib

ifeq ($(PRODUCT_PM136),1)
obj-y := CWM_LIB_gcc_m33.a $(src_obj)

obj-y += cwm_app_gcc_m33.a $(src_obj)

obj-y += CWM_LIB_DML_gcc_m33.a $(src_obj)
else
obj-y := CWM_LIB_gcc_m33_bo1165.a $(src_obj)

obj-y += cwm_app_gcc_m33_bo1165.a $(src_obj)

obj-y += CWM_LIB_DML_gcc_m33_bo1165.a $(src_obj)
endif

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



