cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/ux \
                    -Iapps/user/bt \
                    -Iapps/user/adapter/debug \
					-Iapps/user/adapter/bsp/uart \
					-Iapps/user/device/power \
					-Iapps/user/device/power/charge \
					-Iapps/user/adapter/system \
					-Iapps/user/device \
					-Iapps/user/ux/ux_box_analysis \
					-Iapps/user/ux/ux_spp_analysis \
					-Iapps/user/ux/ux_mass_data_dot \
					-Ibthost/service/bt_app/inc \
					-Ibthost/stack/bt_if/include \
					-Iutils/cqueue \
					-Iservices/norflash_api \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iservices/ux/product/earbud_tws/inc \
					-Iservices/ux/common/ibrt/ibrt_ui/inc \
					-Iapps/earbuds/conn \
					-Iservices/ux/common/ibrt/ibrt_middleware/inc \
					-Iplatform/drivers/bt \
					-Iapps/audioplayers \
					-Iservices/audio_bt \
					-Iplatform/drivers/bt \
					-Iplatform/drivers/ana \
					-Iapps/user/adapter/bt \
					-Iapps/user/adapter/bsp \
					-Iapps/user/adapter/bt \
                    -Iapps/user/adapter/ux \
					-Iapps/user/adapter/audio \
					-Iapps/user/adapter/timer \
					-Iapps/user/audio \
					-Iapps/user/app_user \
					-Iapps/user/ux/ux_app \
					-Iservices/tota_v2 \
					-Ibthost/service/bt_app/inc\
					-Iservices/gfps/inc \
					-Iservices/nv_section/factory_section \
					-Iapps/user/at \
					-Iservices/gfps/inc \
                    -Iapps/battery \
					-Iapps/user/device/power/battery \
					-Iapps/user/device/sensor/capsensor \
					-Iapps/user/device/sensor\
					-Ithirdparty/cywee/inc\
					-Iutils/hsm\
					-Iapps/user/device/sensor/gsensor\
					-Iapps/audioplayers/a2dp_decoder


subdir-ccflags-y += \
	-Iservices/audio_manager/audio_policy/bredr_policy/inc


ccflags-y += -Ithirdparty/cywee/inc
ccflags-y += -Ithirdparty/cywee/lib
ccflags-y += -Ithirdparty/cywee

#obj-y += ux_mass_data_dot/
obj-y += ux_box_analysis/
obj-y += ux_spp_analysis/
obj-y += ux_app/
