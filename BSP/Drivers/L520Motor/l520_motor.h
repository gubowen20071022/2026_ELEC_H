#ifndef L520_MOTOR_H
#define L520_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    L520_MOTOR_A = 0,
    L520_MOTOR_B = 1,
    L520_MOTOR_COUNT = 2
} L520_MotorId;

typedef struct {
    bool initialized;
    bool driver_enabled;
    bool channel_enabled[L520_MOTOR_COUNT];
    bool reversal_guard_active;
    int32_t applied_pwm[L520_MOTOR_COUNT];
} L520_MotorStatus;

void L520_Motor_Init(void);
bool L520_Motor_Enable(L520_MotorId id, bool enable);
bool L520_Motor_EnablePair(bool enable);
int32_t L520_Motor_SetSignedPwm(L520_MotorId id, int32_t pwm_counts);
bool L520_Motor_SetPairSignedPwm(int32_t motor_a_pwm_counts,
                                 int32_t motor_b_pwm_counts);
void L520_Motor_Stop(L520_MotorId id);
void L520_Motor_StopAll(void);
void L520_Motor_BrakeAll(void);
bool L520_Motor_IsEnabled(L520_MotorId id);
int32_t L520_Motor_GetAppliedPwm(L520_MotorId id);
bool L520_Motor_GetStatus(L520_MotorStatus *status);

#endif
