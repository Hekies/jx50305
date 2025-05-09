cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y +=  \
	-Iservices/ux/product/earbud_tws/inc \
	-Iservices/ux/common/ibrt/ibrt_middleware/inc \
	-Iservices/ux/common/ibrt/ibrt_ui/inc \
	-Iservices/ux/common/ibrt/ibrt_core/inc \
	-Ibthost/service/bt_app/inc \
    -Ibthost/stack/bt_if/inc \
	-Iservices/nv_section/userdata_section \
	-Iapps/main \
	-Iapps/factory \
	-Iservices/tota_v2 \
	-Ibthost/adapter/inc/bt/common \
	-Ibthost/adapter/inc/ble/gap \
	-Iapps/user/ux \
	-Iapps/user/adapter/system \
	-Iapps/audioplayers/audio_trigger/version1 \
	-Iutils/hsm\
	-Iapps/user/ux/ux_app

ifeq ($(PRODUCT_PM136), 1)
subdir-ccflags-y += \
	-Iservices/audio_manager/audio_policy/bredr_policy/inc \
	
endif