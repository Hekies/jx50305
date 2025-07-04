cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.S=.o)

obj-y += example.o

subdir-ccflags-y +=  \
    -Ithirdparty/userapi/spa_dummy_app/inc\
    -Iplatform/qc_application/qc_ui/inc \
    -Iplatform/qc_application/qc_drivers/inc \
    -Ibthost/service/bt_app/inc \
    -Ibthost/adapter/inc/bt\
    -Ibthost/adapter/inc/bt/common\
    -Ibthost/adapter/inc/adapter_service \
    -Ibthost/stack/bt_if/inc \
    -Ibthost/stack/bt_profiles/inc \
    -Iapps/key \
    -Iapps/anc/inc \
    -Iapps/common \
    -Iservices/audio_manager/audio_policy/bredr_policy/inc \
    -Ibthost/stack/common \
    -Iservices/audio_bt \
    -Ibthost/adapter/inc/bt/source \
    -Ibthost/adapter/inc/bt/me \
    -Ibthost/adapter/inc/bt/a2dp \
    -Ibthost/adapter/inc/bt/avrcp \
    -Ibthost/adapter/inc/bt/hfp \
    -Ibthost/adapter/inc/bt/ibrt \
    -Ibthost/adapter/inc/bt/dip \
    -Ibthost/adapter/inc/bt/hid \
    -Ibthost/adapter/inc/bt \
    -Iplatform/hal \
    -Iapps/audioplayers/a2dp_decoder\
    -Iutils/cqueue\
    -Iapps/user/adapter/audio\
    -Iapps/user/audio\
    -Imultimedia/inc/audio/process/common/include\
    -Iapps/user/audio\
    -Iapps/user/app_user\
    -Iservices/multimedia/audio/process/common/include\
    -Iservices/audio_process\
    -Imultimedia/inc/audio/process/filters/include \
	-Iapps/user/ux \
	-Iapps/user/device/sensor/gsensor \
	-Iapps/user/adapter/system

subdir-ccflags-y += -Ithirdparty/thirdparty_lib_50311/inc