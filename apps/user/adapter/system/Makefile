cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)


subdir-ccflags-y += -Iapps/main \
                    -Itests/programmer/inc \
					-Iservices/communication/comminication_knowles  \
					-Iplatform/hal \
					-Iplatform/drivers/ana \
					-Iapps/factory \
					-Iapps/user/ux \
					-Iapps/user/adapter/timer \
					-Iapps/user/adapter/bt 



