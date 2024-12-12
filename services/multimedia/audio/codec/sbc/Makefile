obj-y :=

ifeq ($(ROM_UTILS_ON),1)
ifneq ($(filter best1503 best1306p best1307 best1502p, $(CHIP)),)
obj-y +=
else ifeq ($(CHIP),best1306)
obj-y += sbc_rom_adapter/
else
obj-y += sbc/src/
endif
else
obj-y += sbc_reduce/
endif

sbc_api-y := sbc_api/
obj-y += sbc_api.o

subdir-ccflags-y += -O2
