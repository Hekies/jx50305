cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
        -Iapps/common \
		-Iapps/user/adapter/audio \
		-Iapps/user/adapter/debug \
		-Iapps/user/adapter/system \
		-Iapps/user/adapter/bt \
		-Iapps/user/bt \
		-Iapps/user/ux \
		-Iapps/user/app_user \
		-Iapps/user/ux/ux_app \
		-Iutils/cqueue \
		-Iservices/ux/common/ibrt/ibrt_core/inc \
		-Iplatform/drivers/bt \
		-Iservices/multimedia/audio/process/filters \
		-Iapps/user/adapter/audio

ifeq ($(SPEECH_TX_THIRDPARTY_SNDP),1)
ifeq ($(PRODUCT_NT24241),1)
ccflags-y += \
		-Iapps/soundplus/soundplus_24241
endif
ifeq ($(PRODUCT_NT24232),1)
ccflags-y += \
		-Iapps/soundplus/soundplus_24232
endif
endif

ifeq ($(MASS_DATA_DOT_ENABLED),1)
ccflags-y += -Iapps/user/ux/ux_mass_data_dot
endif

ifeq ($(SDK_WITH_USER_PROGRAM),1)
ccflags-y += \
		-Iapps/audioplayers/a2dp_decoder\
		-Iapps/user/adapter/ux
ifeq ($(DOLBY_AUDIO_ENABLE),1)
ifeq ($(PRODUCT_PM136),1)
ccflags-y += \
		-Ithirdparty/thirdparty_lib/inc
endif
ifeq ($(PRODUCT_BO1165),1)
ccflags-y += \
		-Ithirdparty/thirdparty_lib_50311/inc
endif
endif
endif