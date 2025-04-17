cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iapps/user/audio \
					-Iutils/codec_calib \
					-Iapps/user/adapter/system \
					-Iapps/user/adapter/audio \
					-Iapps/factory \
					-Iapps/user/bt \
					-Iservices/audio_bt