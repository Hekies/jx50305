cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/adapter/system \
					-Iapps/user/ux \
					-Iservices/app_ai/inc \
					-Ibthost/service/bt_app/inc \
					-Iservices/app_ai/inc \
					-Iapps/user/app_user \
					-Iapps/main \
					-Iplatform/drivers/bt