cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/device \
                    -Iapps/user/device/sensor \
                    -Iapps/user/device/sensor/capsensor \
					-Iplatform/drivers/capsensor \
					-Iplatform/drivers/capsensor/best1306p \
                    -Iapps/capsensor \
					-Iservices/capsensor/capsensor_algorithm \
					-Iapps/user/adapter/debug \
					-Iapps/user/app_user


