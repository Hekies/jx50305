cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y +=  \
	-Iservices/ux/product/earbud_tws/inc \
	-Iservices/ux/common/ibrt/ibrt_middleware/inc \
	-Iservices/ux/common/ibrt/ibrt_ui/inc \
	-Iservices/ux/common/ibrt/ibrt_core/inc \
	-Iservices/ota/bes_ota/inc

ifeq ($(PRODUCT_PM136), 1)
subdir-ccflags-y += \
	-Ibthost/service/ble_app_new/inc \
	-Iservices/btservice/module/common/inc\
	-Iservices/btservice/module/tws/if\
	-Iservices/btservice/module/bt/inc\
	-Iutils/hsm
endif
