cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/device \
                    -Iapps/user/device/sensor \
                    -Iapps/user/adapter/debug \
                    -Iapps/user/adapter/bsp \
                    -Iapps/user/adapter/bsp/i2c \
                    -Iapps/user/app_user \
                    -Iplatform/hal/best1306p

