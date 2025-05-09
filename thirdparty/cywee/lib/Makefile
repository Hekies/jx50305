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
    -Iapps/user/adapter/system\
    -Iservices/multimedia/audio/process/common/include 

subdir-ccflags-y += -Ithirdparty/cywee/inc

subdir-ccflags-y +=  \
    -Iapps/user/device/sensor/gsensor\
    -Iapps/user/ux\
    -Iservices/btservice/common/ibrt/ibrt_core/inc\
    -Iservices/btservice/common/ibrt/ibrt_middleware/inc\
    -Iapps/user/adapter/ux\
    -Ibthost/adapter/inc/bt/common\
    -Ibthost/adapter/inc/adapter_service\
    -Ibthost/stack/common\
    -Ibthost/adapter/inc/bt/source\
    -Ibthost/adapter/inc/bt/me\
    -Ibthost/adapter/inc/bt/a2dp\
    -Ibthost/adapter/inc/bt/avrcp\
    -Ibthost/adapter/inc/bt/hfp\
    -Ibthost/adapter/inc/bt/ibrt\
    -Ibthost/adapter/inc/bt/dip\
    -Ibthost/adapter/inc/bt/hid\
    -Ibthost/stack/bt_if/inc\
    -Ibthost/stack/bt_profiles/inc\
    -Iutils/cqueue\
    -Iplatform/drivers/bt\
    -Iapps/key\
    -Ibthost/service/bt_app/inc/a2dp_codecs\
    -Iservices/audio_manager\
    -Iapps/user/bt\
    -Iservices/norflash_api\
    -Iservices/btservice/module/common/inc\
    -Iservices/btservice/module/bt/if\
    -Ibthost/adapter/inc

ccflags-y +=  \
	-Iservices/ux/product/earbud_tws/inc \
	-Iservices/ux/common/ibrt/ibrt_middleware/inc \
	-Iservices/ux/common/ibrt/ibrt_ui/inc \
	-Iservices/ux/common/ibrt/ibrt_core/inc \
	-Iservices/ota/bes_ota/inc