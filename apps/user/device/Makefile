cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += power/

ifeq ($(USER_CAPSENSOR_CFG), 1)
obj-y += sensor/
endif

subdir-ccflags-y += -Iapps/user/adapter/debug \
                    -Iapps/user/adapter/system \
                    -Iapps/user/device/power \
                    -Iapps/user/device/power/adapter \
                    -Iapps/user/device/power/charge \
                    -Iapps/user/device/sensor \
                    -Iapps/user/device/sensor/capsensor \
                    -Iapps/user/device/sensor/gsensor \
                    -Iapps/user/ux

ifeq ($(CYWEE_ALGO), 1)
subdir-ccflags-y += \
    -Ithirdparty/cywee/inc
endif