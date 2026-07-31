#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "BSP/Drivers/L520Motor/l520_motor.h"

static bool g_driver_enabled;
static bool g_direction[2];
static uint16_t g_pwm[2];
static unsigned int g_safe_stop_count[2];
static unsigned int g_fast_brake_count[2];

void bsp_port_l520_motor_init_safe(void)
{
    g_driver_enabled = false;
    g_pwm[0] = 0U;
    g_pwm[1] = 0U;
}

void bsp_port_l520_motor_set_driver_enabled(bool enabled)
{
    g_driver_enabled = enabled;
}

void bsp_port_l520_motor_set_direction(uint8_t motor_id, bool positive)
{
    g_direction[motor_id] = positive;
}

void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id)
{
    g_safe_stop_count[motor_id]++;
}

void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id)
{
    g_fast_brake_count[motor_id]++;
}

void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    g_pwm[motor_id] = compare_counts;
}

int main(void)
{
    L520_MotorStatus status;

    L520_Motor_Init();
    assert(!g_driver_enabled);
    assert(!L520_Motor_IsEnabled(L520_MOTOR_A));
    assert(L520_Motor_SetSignedPwm(L520_MOTOR_A, 100) == 0);

    assert(L520_Motor_Enable(L520_MOTOR_A, true));
    assert(g_driver_enabled);
    assert(L520_Motor_SetSignedPwm(L520_MOTOR_A, 3000) == 2560);
    assert(g_pwm[0] == 2560U);
    assert(g_direction[0]);

    assert(L520_Motor_SetSignedPwm(L520_MOTOR_A, -500) == 0);
    assert(g_pwm[0] == 0U);
    assert(g_safe_stop_count[0] == 1U);
    assert(L520_Motor_SetSignedPwm(L520_MOTOR_A, -500) == -500);
    assert(!g_direction[0]);

    assert(L520_Motor_Enable(L520_MOTOR_B, true));
    assert(L520_Motor_Enable(L520_MOTOR_A, false));
    assert(g_driver_enabled);
    assert(L520_Motor_Enable(L520_MOTOR_B, false));
    assert(!g_driver_enabled);

    assert(L520_Motor_EnablePair(true));
    assert(g_driver_enabled);
    assert(L520_Motor_SetPairSignedPwm(4000, -4000));
    assert(g_pwm[L520_MOTOR_A] == 2560U);
    assert(g_pwm[L520_MOTOR_B] == 2560U);
    assert(g_direction[L520_MOTOR_A]);
    assert(!g_direction[L520_MOTOR_B]);

    assert(L520_Motor_SetPairSignedPwm(-800, -600));
    assert(g_pwm[L520_MOTOR_A] == 0U);
    assert(g_pwm[L520_MOTOR_B] == 0U);
    assert(L520_Motor_GetStatus(&status));
    assert(status.reversal_guard_active);
    assert(status.applied_pwm[L520_MOTOR_A] == 0);
    assert(status.applied_pwm[L520_MOTOR_B] == 0);

    assert(L520_Motor_SetPairSignedPwm(-800, -600));
    assert(g_pwm[L520_MOTOR_A] == 800U);
    assert(g_pwm[L520_MOTOR_B] == 600U);
    assert(L520_Motor_GetStatus(&status));
    assert(!status.reversal_guard_active);
    assert(status.applied_pwm[L520_MOTOR_A] == -800);
    assert(status.applied_pwm[L520_MOTOR_B] == -600);

    L520_Motor_BrakeAll();
    if ((g_pwm[L520_MOTOR_A] != 3200U) ||
        (g_pwm[L520_MOTOR_B] != 3200U)) {
        fprintf(stderr, "short-brake PWM is not fully high\n");
        return 1;
    }
    assert(g_fast_brake_count[L520_MOTOR_A] == 1U);
    assert(g_fast_brake_count[L520_MOTOR_B] == 1U);

    assert(L520_Motor_EnablePair(false));
    assert(!g_driver_enabled);
    assert(g_pwm[L520_MOTOR_A] == 0U);
    assert(g_pwm[L520_MOTOR_B] == 0U);
    assert(!L520_Motor_SetPairSignedPwm(100, 100));
    assert(!L520_Motor_GetStatus(NULL));

    puts("l520_motor_test: PASS");
    return 0;
}
