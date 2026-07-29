#ifndef RACE_CONTROLLER_H
#define RACE_CONTROLLER_H

#include <stdint.h>

#include "race_selection.h"

typedef enum {
    RACE_STATE_SERVO_ALIGNING,
    RACE_STATE_SELECTING,
    RACE_STATE_WAIT_NO_LAPS,
    RACE_STATE_RUNNING,
    RACE_STATE_FINISHED,
    RACE_STATE_FAULT
} RaceControllerState;

void RaceController_Init(void);
void RaceController_Loop(void);

uint8_t RaceController_GetTargetLaps(void);
uint8_t RaceController_GetCompletedLaps(void);
RaceTrackMode RaceController_GetTrackMode(void);
uint8_t RaceController_GetModePressCount(void);
RaceControllerState RaceController_GetState(void);

#endif
