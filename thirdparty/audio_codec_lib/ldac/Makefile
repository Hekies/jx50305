cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := src/bes_mem_api.c
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
# src_obj := \
	# src/ldacBT.c \
	# src/ldaclib.c
# src_obj := $(src_obj:.c=.o)
APP_LDAC_LIB_NAME := ldac_lib
# $(APP_LDAC_LIB_NAME)-y := $(src_obj)
LIB_BIN_DIR := lib/thirdparty/audio_codec/ldac
obj-y += $(APP_LDAC_LIB_NAME).a


subdir-ccflags-y += \
		-Ithirdparty/audio_codec_lib/ldac/inc  \
		-Iservices/multimedia/speech/process/common/include \
		-Iservices/bt_app \
		-Iinclude/cmsis_dsp \
		-Ithirdparty/audio_codec_lib/ldac/bco_decoder \
		-Iutils/heap \
		-Iapps/common \
		-Iplatform/hal

subdir-ccflags-y += -Wall -Wno-long-long


		
	