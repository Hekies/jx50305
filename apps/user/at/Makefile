cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/at \
					-Iapps/user/adapter/bt \
					-Iapps/user/ux \
					-Iapps/user/at/at_analysis \
					-Iapps/user/adapter/debug \
					-Iapps/user/at/at_system_cmd \
					-Iapps/user/at/at_audio_cmd \
					-Iapps/user/at/at_box_cmd \
					-Iapps/user/at/at_bt_cmd \
					-Iapps/user/at/at_power_cmd \
					-Iapps/user/at/at_ux_cmd \
					-Iapps/user/bsp \
					-Iapps/user/at/at_bsp_cmd \
					-Iapps/user/at/at_aging_cmd \
					-Iapps/user/app_user \
					-Iapps/user/audio



obj-y += at_analysis/
obj-y += at_system_cmd/
obj-y += at_audio_cmd/
obj-y += at_box_cmd/
obj-y += at_bt_cmd/
obj-y += at_power_cmd/
obj-y += at_ux_cmd/
obj-y += at_bsp_cmd/
obj-y += at_aging_cmd/
