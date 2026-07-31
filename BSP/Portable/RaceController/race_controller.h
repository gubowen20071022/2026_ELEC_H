#ifndef RACE_CONTROLLER_H
#define RACE_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    RACE_STATE_WAIT_START = 0,
    RACE_STATE_START_DELAY,
    RACE_STATE_RUNNING,
    RACE_STATE_BRAKING,
    RACE_STATE_FINISHED,
    RACE_STATE_FAULT
} RaceControllerState;

void RaceController_Init(void);
void RaceController_Loop(void);

RaceControllerState RaceController_GetState(void);
uint32_t RaceController_GetElapsedMs(void);
float RaceController_GetDistanceM(void);
float RaceController_GetSpeedMps(void);

#endif
