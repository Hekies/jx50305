#ifndef __AT_ANALYSIS_H__
#define __AT_ANALYSIS_H__

#include "app_at.h"

#ifdef __cplusplus
extern "C" {
#endif

AT_ERROE_CODE_T app_at_cmd_analysis(uint8_t *buff, uint8_t len, uint8_t *cmd_value, uint8_t *cmd_data_len, uint8_t *head_len);

#ifdef __cplusplus
}
#endif

#endif

