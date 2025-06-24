cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)


ccflags-y += \
        -Iapps/common \
		-Iapps/anc/src \
		-Iapps/audioplayers/a2dp_decoder \
		-Iservices/audio_process \
		-Iservices/audio_bt \
		-Iapps/voice_assist/inc \
		-Ibthost/service/bt_app/inc \
		-Iservices/ux/product/earbud_tws/inc

ifeq ($(AUDIO_DYNAMIC_BOOST),1)
ccflags-y += -D__AUDIO_DYNAMIC_BOOST__
endif

subdir-ccflags-y += \
	-Iservices/audio_manager/audio_policy/bredr_policy/inc

ifeq ($(DOLBY_AUDIO_ENABLE), 1)
ifeq ($(PRODUCT_PM136),1)
subdir-ccflags-y += \
	-Ithirdparty/thirdparty_lib/inc
endif
ifeq ($(PRODUCT_BO1165),1)
subdir-ccflags-y += \
	-Ithirdparty/thirdparty_lib_50311/inc
endif
endif