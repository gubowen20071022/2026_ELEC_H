#ifndef RACE_CONTROLLER_UI_H
#define RACE_CONTROLLER_UI_H

#include <stdbool.h>
#include <stdint.h>

#include "race_selection.h"

void RaceControllerUI_Init(void);
void RaceControllerUI_Task(uint32_t now_ms);
void RaceControllerUI_ShowServoSearch(uint16_t angle);
void RaceControllerUI_ShowSelection(uint32_t remaining_ms,
                                    uint8_t target_laps,
                                    RaceTrackMode track_mode);
void RaceControllerUI_StartRunning(void);
void RaceControllerUI_ShowRunning(RaceTrackMode track_mode, bool turning);
void RaceControllerUI_SetBluetoothStatus(bool initialized, bool connected);
void RaceControllerUI_ShowFault(const char *message);
void RaceControllerUI_ShowNoLaps(void);
void RaceControllerUI_ShowFinished(void);

#endif
