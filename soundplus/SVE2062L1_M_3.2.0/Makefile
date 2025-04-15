cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(obj-y:.cpp=.o)

sndp_lib := libv3.0alpha_31ebf551_bes2600_release.a
obj-y += $(sndp_lib)
gccrn_lib := libgccrn_net_57k_bcbc2f09_bes2600.a
obj-y += $(gccrn_lib)

ccflags-y := \
    -Iplatform/cmsis/inc  \
	-Iplatform/hal \
	-Iservices/bt_app \
	-Iutils/list \
	-Iutils/heap \
	-Iservices/bt_profiles/inc \
	-Iservices/norflash_api 

ifeq ($(WIN_SHELL),y)
sndp_lib_md5 := $(shell setlocal enabledelayedexpansion && cd /d $(cur_dir)/lib/ && for /f "tokens=1" %%i in ('certutil -hashfile $(sndp_lib) MD5') do ( set /a n+=1 && if !n!==2 ( echo %%i)))
gccrn_lib_md5 := $(shell setlocal enabledelayedexpansion && cd /d $(cur_dir)/lib/ && for /f "tokens=1" %%i in ('certutil -hashfile $(gccrn_lib) MD5') do ( set /a n+=1 && if !n!==2 ( echo %%i)))
else
sndp_lib_md5 := $(shell md5sum $(cur_dir)/lib/$(sndp_lib) | cut -d" " -f1)
gccrn_lib_md5 := $(shell md5sum $(cur_dir)/lib/$(gccrn_lib) | cut -d" " -f1)
endif
$(info )
$(info $(cur_dir)/lib/$(sndp_lib))
$(info **********************************************)
$(info ***                                        ***)
$(info ***  MD5:$(sndp_lib_md5)  ***)
$(info ***                                        ***)
$(info **********************************************)
$(info $(cur_dir)/lib/$(gccrn_lib))
$(info **********************************************)
$(info ***                                        ***)
$(info ***  MD5:$(gccrn_lib_md5)  ***)
$(info ***                                        ***)
$(info **********************************************)
$(info )

