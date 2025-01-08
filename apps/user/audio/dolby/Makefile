cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += inc/
obj-y += lib/

subdir-ccflags-y += \
	-Iutils/heap \
	-Iapps/user/audio/dolby/inc \
	-Iservices/multimedia/audio/process/common/include \
	-Iapps/common \
	-Iapps/user/ux

