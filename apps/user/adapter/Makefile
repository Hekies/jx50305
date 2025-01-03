cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)



obj-y += audio/
obj-y += bsp/
obj-y += bt/
obj-y += system/
obj-y += ux/
obj-y += debug/

subdir-ccflags-y += -Iapps/user/bsp \
                    -Iapps/earbuds/conn \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iutils/cqueue \
					-Iplatform/drivers/bt \
					-Ibthost/service/bt_app


