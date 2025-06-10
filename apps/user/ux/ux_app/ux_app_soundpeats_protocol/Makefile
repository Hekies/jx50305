cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += $(CFLAGS_$(@D))
ccflags-y += -D__SOUNDPEATS_APP_PROTOCOL__

subdir-ccflags-y += -Iconfig/best2500i_ibrt \
					-Ibthost/service/ble_app_new/inc  \
					-Iservices/nv_section/log_section \
					-Iapps/user/ux/ux_event_tracking \
					-Iapps/user/ux/ \
					-Iapps/user/app_user \
					-Iapps/user/ux/ux_app \
					-Iapps/user/ux/ux_app/ux_app_baseus_protocol \
					-Iservices/ux/common/ibrt/ibrt_middleware/inc \
					-Iplatform/drivers/bt \
					-Iutils/cqueue \
					-Iutils/hsm \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iplatform/drivers/ana \
					-Iapps/honor_app \
					-Ibthost/service/ble_app_new/inc \
					-Iapps/user/bt \
					-Iapps/user/adapter/audio \
					-Iapps/user/adapter/bt

ifeq ($(AUDIO_DYNAMIC_BOOST),1)
ccflags-y += -D__AUDIO_DYNAMIC_BOOST__
endif


