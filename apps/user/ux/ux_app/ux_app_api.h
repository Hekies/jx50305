/*******************
ux_app对外提供的使用接口
********************************************/
#ifndef __UX_APP_API_H__
#define __UX_APP_API_H__
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "ux_app.h"

#ifdef __cplusplus
extern "C" {
#endif
//外部模块主动上报电量接口; level传入0xff表示无效，如 50 50 0xff表示只上报本地和对耳电量50%，无充电盒电量
void ux_app_update_battery(uint8_t local_level, uint8_t peer_level, uint8_t box_level); 

#ifdef __cplusplus
}
#endif

#endif


