#include "differential_drive.h"

#include <stddef.h>

#include "../../Drivers/L520Motor/l520_motor.h"
#include "../../Port/MSPM0/bsp_port_config.h"

#define DIFFERENTIAL_DRIVE_MOTOR_A_IS_LEFT 1

static DifferentialDriveStatus g_status;

static int16_t clamp_permille(int32_t command)
{
    if (command > DIFFERENTIAL_DRIVE_PERMILLE_MAX) {
        return DIFFERENTIAL_DRIVE_PERMILLE_MAX;
    }
    if (command < -DIFFERENTIAL_DRIVE_PERMILLE_MAX) {
        return -DIFFERENTIAL_DRIVE_PERMILLE_MAX;
    }
    return (int16_t)command;
}

static int32_t permille_to_counts(int16_t command)
{
    int32_t magnitude = (command < 0) ? -(int32_t)command : command;
    int32_t counts =
        ((magnitude * (int32_t)BSP_L520_PWM_PERIOD_COUNTS) + 500) / 1000;

    return (command < 0) ? -counts : counts;
}

static int16_t counts_to_permille(int32_t counts)
{
    int32_t magnitude = (counts < 0) ? -counts : counts;
    int32_t permille =
        ((magnitude * 1000) +
         ((int32_t)BSP_L520_PWM_PERIOD_COUNTS / 2)) /
        (int32_t)BSP_L520_PWM_PERIOD_COUNTS;

    return clamp_permille((counts < 0) ? -permille : permille);
}

static void update_applied_status(void)
{
    L520_MotorStatus motor_status;
    int32_t motor_a;
    int32_t motor_b;

    if (!L520_Motor_GetStatus(&motor_status)) {
        g_status.state = DIFFERENTIAL_DRIVE_FAULT;
        g_status.applied_left_permille = 0;
        g_status.applied_right_permille = 0;
        g_status.reversal_guard_active = false;
        return;
    }

    motor_a = motor_status.applied_pwm[L520_MOTOR_A] *
              BSP_L520_MOTOR_POLARITY_A;
    motor_b = motor_status.applied_pwm[L520_MOTOR_B] *
              BSP_L520_MOTOR_POLARITY_B;
#if DIFFERENTIAL_DRIVE_MOTOR_A_IS_LEFT
    g_status.applied_left_permille = counts_to_permille(motor_a);
    g_status.applied_right_permille = counts_to_permille(motor_b);
#else
    g_status.applied_left_permille = counts_to_permille(motor_b);
    g_status.applied_right_permille = counts_to_permille(motor_a);
#endif
    g_status.reversal_guard_active = motor_status.reversal_guard_active;
}

void DifferentialDrive_Init(void)
{
    L520_Motor_Init();
    g_status.state = DIFFERENTIAL_DRIVE_DISARMED;
    g_status.requested_left_permille = 0;
    g_status.requested_right_permille = 0;
    g_status.applied_left_permille = 0;
    g_status.applied_right_permille = 0;
    g_status.reversal_guard_active = false;
    g_status.rejected_commands = 0U;
}

bool DifferentialDrive_SetArmed(bool armed)
{
    if (!L520_Motor_EnablePair(armed)) {
        g_status.state = DIFFERENTIAL_DRIVE_FAULT;
        return false;
    }

    g_status.requested_left_permille = 0;
    g_status.requested_right_permille = 0;
    g_status.state = armed ? DIFFERENTIAL_DRIVE_ARMED
                           : DIFFERENTIAL_DRIVE_DISARMED;
    update_applied_status();
    return true;
}

bool DifferentialDrive_SetOpenLoopPermille(int16_t left_permille,
                                           int16_t right_permille)
{
    int32_t left_counts;
    int32_t right_counts;
    int32_t motor_a;
    int32_t motor_b;

    if (g_status.state != DIFFERENTIAL_DRIVE_ARMED) {
        g_status.rejected_commands++;
        L520_Motor_StopAll();
        update_applied_status();
        return false;
    }

    g_status.requested_left_permille = clamp_permille(left_permille);
    g_status.requested_right_permille = clamp_permille(right_permille);
    left_counts = permille_to_counts(g_status.requested_left_permille);
    right_counts = permille_to_counts(g_status.requested_right_permille);

#if DIFFERENTIAL_DRIVE_MOTOR_A_IS_LEFT
    motor_a = left_counts * BSP_L520_MOTOR_POLARITY_A;
    motor_b = right_counts * BSP_L520_MOTOR_POLARITY_B;
#else
    motor_a = right_counts * BSP_L520_MOTOR_POLARITY_A;
    motor_b = left_counts * BSP_L520_MOTOR_POLARITY_B;
#endif

    if (!L520_Motor_SetPairSignedPwm(motor_a, motor_b)) {
        g_status.rejected_commands++;
        g_status.state = DIFFERENTIAL_DRIVE_FAULT;
        (void)L520_Motor_EnablePair(false);
        update_applied_status();
        return false;
    }

    update_applied_status();
    return true;
}

void DifferentialDrive_Stop(void)
{
    L520_Motor_StopAll();
    g_status.requested_left_permille = 0;
    g_status.requested_right_permille = 0;
    update_applied_status();
}

void DifferentialDrive_Brake(void)
{
    L520_Motor_BrakeAll();
    g_status.requested_left_permille = 0;
    g_status.requested_right_permille = 0;
    update_applied_status();
}

bool DifferentialDrive_GetStatus(DifferentialDriveStatus *status)
{
    if (status == NULL) {
        return false;
    }
    update_applied_status();
    *status = g_status;
    return true;
}
