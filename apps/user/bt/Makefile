cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)


subdir-ccflags-y += -Iapps/user/adapter/bt \
                    -Iapps/user/ux \
					-Iapps/user/adapter/debug \
					-Iapps/user/audio \
					-Iapps/user/ux/ux_app \
					-Iapps/user/app_user \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iutils/cqueue \
					-Iplatform/drivers/bt \
					-Ithirdparty/cywee/inc\
					-Iapps/user/adapter/audio\
					-Iapps/user/adapter/system
