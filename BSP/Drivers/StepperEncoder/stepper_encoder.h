/**
 * @file stepper_encoder.h
 * @brief Multi-turn position from the MS42CG A/B hardware-QEI signals.
 */

#ifndef STEPPER_ENCODER_H
#define STEPPER_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

#define STEPPER_ENCODER_COUNTS_PER_REV 4000U
#define STEPPER_ENCODER_AXIS_SIGN      1
#define STEPPER_ENCODER_PWM_TIMEOUT_MS 100U
#define STEPPER_ENCODER_PWM_SCALE      4115.0f

bool StepperEncoder_Init(void);
void StepperEncoder_Tick(uint32_t elapsed_ms);
bool StepperEncoder_IsInitialized(void);
int32_t StepperEncoder_GetCount(void);
float StepperEncoder_GetAngleDeg(void);
float StepperEncoder_CalcSpeedDps(uint32_t period_ms);
void StepperEncoder_SetZero(void);
bool StepperEncoder_GetPwmAngleDeg(float *angle_deg);
int32_t StepperEncoder_GetZCount(void);
int32_t StepperEncoder_GetCountAtLastZ(void);
void StepperEncoder_PwmIRQHandler(void);
void StepperEncoder_ZIRQHandler(void);

#endif /* STEPPER_ENCODER_H */
