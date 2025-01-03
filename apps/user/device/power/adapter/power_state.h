#ifndef __POWER_STATE_H__
#define __POWER_STATE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

typedef enum {
    POWER_STATE_DEFUALT,
    POWER_STATE_DISCHARGE,
    POWER_STATE_CHARGING,
    POWER_STATE_CONNECT,
} POWER_STATE_T;

struct POWER_FSM {
    bool transfer;
    // POWER_STATE_PROCESS_T last_state_process;
    void (*last_state_process)(struct POWER_FSM *fsm, uint32_t event);
    void (*curr_state_process)(struct POWER_FSM *fsm, uint32_t event);
    // POWER_STATE_PROCESS_T curr_state_process;
};

typedef struct POWER_FSM POWER_FSM_T;
typedef void (*POWER_STATE_PROCESS_T)(POWER_FSM_T *fsm, uint32_t event);

void power_state_process_defualt(POWER_FSM_T *fsm, uint32_t event);

void power_state_process_discharge(POWER_FSM_T *fsm, uint32_t event);

void power_state_process_charging(POWER_FSM_T *fsm, uint32_t event);

void power_state_process_connect(POWER_FSM_T *fsm, uint32_t event);

void power_fsm_dispatch(POWER_FSM_T *fsm, uint32_t event);

POWER_STATE_T power_get_fsm_state();

POWER_FSM_T *power_get_fsm(void);

#ifdef __cplusplus
}
#endif
#endif

