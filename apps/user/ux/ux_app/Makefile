
PROTOCOL_SELECTION ?= BASEUS_V2   # 可选：SOUNDPEATS 或 BASEUS_V1/BASEUS_V2
$(info [DEBUG] PROTOCOL_SELECTION is '$(strip $(PROTOCOL_SELECTION))')

cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

$(info [DEBUG] PROTOCOL_SELECTION is '$(strip $(PROTOCOL_SELECTION))')

ifeq ($(strip $(PROTOCOL_SELECTION)), SOUNDPEATS)
    PROTOCOL_DIR := ux_app_soundpeats_protocol
    ccflags-y += -D__SOUNDPEATS_APP_PROTOCOL__   
    $(info [INFO] Compiling with PROTOCOL_SELECTION=SOUNDPEATS)
else ifeq ($(strip $(PROTOCOL_SELECTION)), BASEUS_V1)
    PROTOCOL_DIR := ux_app_baseus_protocol_v1
    ccflags-y += -D__BASEUS_APP_PROTOCOL_V1__    
    $(info [INFO] Compiling with PROTOCOL_SELECTION=BASEUS_V1)
else ifeq ($(strip $(PROTOCOL_SELECTION)), BASEUS_V2)
    PROTOCOL_DIR := ux_app_baseus_protocol_v2
    ccflags-y += -D__BASEUS_APP_PROTOCOL_V2__    
    $(info [INFO] Compiling with PROTOCOL_SELECTION=BASEUS_V2)
else
    $(error "Invalid PROTOCOL_SELECTION. Please choose SOUNDPEATS or BASEUS_V1/V2.")
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
obj-y += $(PROTOCOL_DIR)/


subdir-ccflags-y += -Iconfig/best2500i_ibrt \
                    -Ibthost/service/ble_app_new/inc  \
                    -Iservices/nv_section/log_section \
                    -Iapps/user/ux/ux_event_tracking \
                    -Iapps/user/ux/ \
                    -Iapps/user/app_user \
                    -Iapps/user/ux/ux_app \
                    -Iapps/user/ux/ux_app/$(PROTOCOL_DIR) \
                    -Iservices/ux/common/ibrt/ibrt_middleware/inc \
                    -Iplatform/drivers/bt \
                    -Iutils/cqueue \
                    -Iutils/hsm \
                    -Iservices/ux/common/ibrt/ibrt_core/inc \
                    -Iplatform/drivers/ana \
                    -Iapps/honor_app \
                    -Ibthost/service/ble_app_new/inc \
                    -Iapps/user/bt \
                    -Iapps/user/adapter/audio \
                    -Iapps/user/adapter/bt \
                    -Iapps/user/ux/ux_app/$(PROTOCOL_DIR) \
                    -Iapps/user/adapter/system \
                    -Iservices/ota/bes_ota/inc \
                    -Iapps/user/audio

ifeq ($(AUDIO_DYNAMIC_BOOST),1)
ccflags-y += -D__AUDIO_DYNAMIC_BOOST__
endif

ifeq ($(SDK_WITH_USER_PROGRAM),1)
subdir-ccflags-y += \
    -Iapps/user/audio\
    -Iservices/btservice/module/common/if
endif