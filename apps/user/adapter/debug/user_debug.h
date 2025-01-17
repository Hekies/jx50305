#ifndef __USER_DEBUG_H__
#define __USER_DEBUG_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define USER_DEBUG_OPEN

void user_log_save(uint32_t attr, const char *fmt, ...);
int user_dump8(const char *fmt, const void *buffer, unsigned int size);
void user_log_init();

#ifdef USER_DEBUG_OPEN
#define USER_TRACE(n, s, ...)      {user_log_save(n, s, ##__VA_ARGS__); TRACE(n, "[USR]" s, ##__VA_ARGS__);}
#define USER_DUMP8(str, buf, cnt)   user_dump8(str, buf, cnt);
#else
#define USER_TRACE(...)
#define USER_DUMP8(...)
#endif

#ifdef __cplusplus
}
#endif
#endif

