#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "BSP/Portable/DifferentialDrive/differential_drive.h"

static bool g_driver_enabled;
static bool g_direction[2];
static uint16_t g_pwm[2];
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
    (void)motor_id;
}

void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id)
{
    g_fast_brake_count[motor_id]++;
}

void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    g_pwm[motor_id] = compare_counts;
}

static void test_arm_mapping_and_stop(void)
{
    DifferentialDriveStatus status;

    DifferentialDrive_Init();
    assert(!g_driver_enabled);
    assert(!DifferentialDrive_SetOpenLoopPermille(225, 225));
    assert(DifferentialDrive_GetStatus(&status));
    assert(status.state == DIFFERENTIAL_DRIVE_DISARMED);
    assert(status.rejected_commands == 1U);

    assert(DifferentialDrive_SetArmed(true));
    assert(g_driver_enabled);
    assert(DifferentialDrive_SetOpenLoopPermille(300, 300));
    assert(g_pwm[0] == 960U);
    assert(g_pwm[1] == 960U);

    assert(DifferentialDrive_SetOpenLoopPermille(225, 500));
    assert(g_pwm[0] == 720U);
    assert(g_pwm[1] == 1600U);
    assert(!g_direction[0]);
    assert(!g_direction[1]);

    assert(DifferentialDrive_GetStatus(&status));
    assert(status.state == DIFFERENTIAL_DRIVE_ARMED);
    assert(status.requested_left_permille == 225);
    assert(status.requested_right_permille == 500);
    assert(status.applied_left_permille == 225);
    assert(status.applied_right_permille == 500);

    DifferentialDrive_Brake();
    assert(g_fast_brake_count[0] == 1U);
    assert(g_fast_brake_count[1] == 1U);

    DifferentialDrive_Stop();
    assert(g_driver_enabled);
    assert(g_pwm[0] == 0U);
    assert(g_pwm[1] == 0U);
    assert(DifferentialDrive_SetArmed(false));
    assert(!g_driver_enabled);
}

static void test_clamp_and_pair_reversal_guard(void)
{
    DifferentialDriveStatus status;

    DifferentialDrive_Init();
    assert(DifferentialDrive_SetArmed(true));
    assert(DifferentialDrive_SetOpenLoopPermille(1200, -1200));
    assert(g_pwm[0] == 2560U);
    assert(g_pwm[1] == 2560U);
    assert(DifferentialDrive_GetStatus(&status));
    assert(status.requested_left_permille == 1000);
    assert(status.requested_right_permille == -1000);
    assert(status.applied_left_permille == 800);
    assert(status.applied_right_permille == -800);

    assert(DifferentialDrive_SetOpenLoopPermille(-200, -200));
    assert(g_pwm[0] == 0U);
    assert(g_pwm[1] == 0U);
    assert(DifferentialDrive_GetStatus(&status));
    assert(status.reversal_guard_active);

    assert(DifferentialDrive_SetOpenLoopPermille(-200, -200));
    assert(g_pwm[0] == 640U);
    assert(g_pwm[1] == 640U);
    assert(DifferentialDrive_GetStatus(&status));
    assert(!status.reversal_guard_active);
    assert(status.applied_left_permille == -200);
    assert(status.applied_right_permille == -200);
}

int main(void)
{
    test_arm_mapping_and_stop();
    test_clamp_and_pair_reversal_guard();
    puts("differential_drive_test: PASS");
    return 0;
}
