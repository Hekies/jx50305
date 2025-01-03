#ifndef __POWER_PUBLIC_H__
#define __POWER_PUBLIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#define POWER_DEBUG 1
#ifdef POWER_DEBUG
#define POWER_TRACE(n, s, ...)            TRACE(n, "[POWER]" s, ##__VA_ARGS__)
#else
#define POWER_TRACE(n, s, ...)            TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif

#endif