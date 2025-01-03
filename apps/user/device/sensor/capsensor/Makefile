cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/external_chip/sensor/capsensor \
                    -Iapps/user/adapter/bsp \
                    -Iapps/user/adapter/system \
                    -Iapps/user/device \
                    -Iapps/user/ux \
                    -Iapps/user/app_user \
                    -Iservices/capsensor \
                    -Iapps/user/external_chip/sensor/capsensor \
                    -Iplatform/drivers/capsensor \
                    -Iservices/capsensor/capsensor_algorithm \
                    -Iapps/user/ux/ux_mass_data_dot \
                    -Iplatform/drivers/capsensor/best1306p 

