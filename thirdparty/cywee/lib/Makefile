cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.S=.o)

obj-y += cwm_algo_task.o
obj-y += cwm_customio.o

subdir-ccflags-y +=  \
    -Iinclude/rtos/freertos\
    -Iinclude/rtos/freertos/ARM_CM4F\
    -Iinclude/rtos/freertos/ARM_CM33\
    -Iapps/user/adapter/debug\
    -Iplatform/hal\
    -Ithirdparty/cywee/inc\
    -Iinclude/rtos/freertos\
    -Iinclude/rtos/rtx\
    -Ithirdparty/userapi/spa_dummy_app/inc\
    -Iplatform/hal\
    -Iapps/user/external_chip/sensor/gsensor/stk8327\
    -Iplatform/qc_application/qc_ui/inc \
    -Iplatform/qc_application/qc_drivers/inc \
    -Ibthost/service/bt_app/inc \
    -Ibthost/adapter/inc/bt\
    -Iservices/multimedia/audio/process/common/include 

subdir-ccflags-y += -Ithirdparty/cywee/inc
