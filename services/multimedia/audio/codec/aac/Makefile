obj-y :=
aac_api-y :=
aac_tool-y :=
aac_tool-y += tools/
obj-y += aac_tool.o
ifeq ($(AAC_IN_ROM),1)
ifneq ($(filter best1503 best1306p best1307 best1502p best1307s, $(CHIP)),)
aac_api-y += aac_rom_adapter/
else
$(error "invalid option: AAC_IN_ROM=1")
endif
else ifeq ($(AAC_REDUCE_SIZE),1)
obj-y += fdkaac_codec_2_0_1_reduce/
else
obj-y += fdkaac_codec_2_0_1/
endif
aac_api-y += api/
obj-y += aac_api.o

ifneq ($(AAC_IN_ROM),1)
AAC_PNS_ENABLE ?= 0
AAC_PNS_SKIP ?= 0
ifeq ($(AAC_PNS_ENABLE),1)
subdir-ccflags-y += -DAAC_PNS_ENABLE
else ifeq ($(AAC_PNS_SKIP),1)
subdir-ccflags-y += -DAAC_PNS_SKIP
endif
endif
