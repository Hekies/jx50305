cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
    -Iapps/apps_user \
    -Iapps/user/device/ \
    -Iapps/user/device/power \
    -Iapps/user/device/power/charge \
    -Iapps/user/device/power/battery \
    -Iapps/user/device/power/adc_ntc \
    -Iapps/user/ux \
    -Iapps/user/ux/ux_mass_data_dot

