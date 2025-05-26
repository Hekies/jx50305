ifeq ($(BT_BUILD_WITH_CUSTOMER_HOST),1)
obj-y :=
else
obj-y := userapi/
endif

ifeq ($(TILE_DATAPATH_ENABLED), 1)
obj-y += tile
endif

ifeq ($(SPEECH_TX_DTLN), 1)
obj-y += tflite/
endif

ifeq ($(THIRDPARTY_LIB),)
THIRDPARTY_LIB := demo
$(info demo)
else ifeq ($(THIRDPARTY_LIB),voicespot)
KBUILD_CPPFLAGS += -D_VOICESPOT_
endif

ifneq ($(THIRDPARTY_LIB),kws/bes)
ifneq ($(VOICE_DETECTOR_SENS_EN),1)
obj-y += $(foreach lib,$(THIRDPARTY_LIB),$(lib)_lib/)
endif
endif

ifeq ($(DOLBY_AUDIO_ENABLE),1)
ifeq ($(PRODUCT_PM136),1)
obj-y += thirdparty_lib/
obj-y += thirdparty_lib/lib/
endif
ifeq ($(PRODUCT_BO1165),1)
obj-y += thirdparty_lib_50311/
obj-y += thirdparty_lib_50311/lib/
endif
endif

ifeq ($(CYWEE_ALGO),1)
obj-y += cywee/
obj-y += cywee/lib/
endif