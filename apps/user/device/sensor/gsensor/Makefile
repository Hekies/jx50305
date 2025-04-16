cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/external_chip/sensor/gsensor \
                    -Iapps/user/adapter/bsp \
                    -Iapps/user/adapter/bsp/i2c \
                    -Iapps/user/adapter/system \
                    -Iapps/user/adapter/bt \
                    -Iapps/user/device \
                    -Iapps/user/ux \
                    -Iapps/user/app_user \
                    -Iutils/cqueue \
                    -Iplatform/drivers/bt \
                    -Iapps/audioplayers/a2dp_decoder \
					-Iapps/user/bt

ccflags-y += -Ithirdparty/cywee/inc
ccflags-y += -Ithirdparty/cywee/lib
ccflags-y += -Ithirdparty/cywee