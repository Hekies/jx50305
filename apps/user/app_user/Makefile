cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/device/power/adapter \
                    -Iapps/user/adapter/debug \
                    -Iapps/user/bsp \
                    -Iapps/user/ux \
                    -Iapps/user/device \
                    -Iapps/user/ux/ux_app \
                    -Iapps/user/audio \
                    -Iapps/user/at \
                    -Iapps/user/adapter/bt \
                    -Iservices/ux/common/ibrt/ibrt_core/inc \
                    -Iutils/cqueue \
                    -Iplatform/drivers/bt \
                    -Iapps/user/bt \
                    -Iapps/user/adapter/system \
                    -Iplatform/drivers/capsensor/best1306p \
                    -Iapps/user/adapter/audio
