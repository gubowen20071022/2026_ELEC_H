#ifndef RACE_CONTROLLER_UI_H
#define RACE_CONTROLLER_UI_H

#include <stdbool.h>
#include <stdint.h>

#include "../VehicleMotion/ball_balance_feedforward.h"

void RaceControllerUI_Init(void);
void RaceControllerUI_Task(uint32_t now_ms);
void RaceControllerUI_SetBalanceTelemetry(
    const BallBalanceFeedforwardOutput *balance);
void RaceControllerUI_ShowTelemetry(const char *status,
                                    uint32_t elapsed_ms,
                                    float distance_m,
                                    float speed_mps);

#endif
