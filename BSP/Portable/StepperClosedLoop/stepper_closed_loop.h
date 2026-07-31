/**
 * @file stepper_closed_loop.h
 * @brief Non-blocking burst position control using A/B encoder feedback.
 */

#ifndef STEPPER_CLOSED_LOOP_H
#define STEPPER_CLOSED_LOOP_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    STEPPER_CLOSED_LOOP_FAULT_NONE = 0,
    STEPPER_CLOSED_LOOP_FAULT_NO_ENCODER,
    STEPPER_CLOSED_LOOP_FAULT_DIRECTION,
    STEPPER_CLOSED_LOOP_FAULT_DRIVER
} StepperClosedLoopFault;

typedef struct {
    int32_t current_count;
    int32_t target_count;
    int32_t error_count;
    float current_angle_deg;
    float target_angle_deg;
    bool active;
    bool reached;
    StepperClosedLoopFault fault;
} StepperClosedLoopSnapshot;

bool StepperClosedLoop_Init(void);
void StepperClosedLoop_Process(void);
bool StepperClosedLoop_SetTargetAngle(float target_deg);
void StepperClosedLoop_SetZero(void);
void StepperClosedLoop_Stop(void);
void StepperClosedLoop_ClearFault(void);
bool StepperClosedLoop_TogglePositiveDirection(void);
bool StepperClosedLoop_IsReached(void);
StepperClosedLoopFault StepperClosedLoop_GetFault(void);
float StepperClosedLoop_GetCurrentAngleDeg(void);
bool StepperClosedLoop_GetSnapshot(StepperClosedLoopSnapshot *snapshot);

#endif /* STEPPER_CLOSED_LOOP_H */
