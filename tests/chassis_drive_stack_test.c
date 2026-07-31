#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Portable/ChassisDrive/chassis_drive.h"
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

int main(void)
{
    ChassisDriveStatus status;

    assert(ChassisDrive_Init());
    assert(!g_driver_enabled);
    assert(ChassisDrive_SetArmed(true));
    assert(g_driver_enabled);

    assert(ChassisDrive_SetMotion(900, 2200));
    assert(g_pwm[0] == 2560U);
    assert(g_pwm[1] == 1558U);
    assert(!g_direction[0]);
    assert(!g_direction[1]);
    assert(ChassisDrive_GetStatus(&status));
    assert(status.requested_left_permille == 1000);
    assert(status.requested_right_permille == 487);
    assert(status.applied_left_permille == 800);
    assert(status.applied_right_permille == 487);

    assert(ChassisDrive_SetMotion(-300, 0));
    assert(g_pwm[0] == 0U);
    assert(g_pwm[1] == 0U);
    assert(ChassisDrive_GetStatus(&status));
    assert(status.reversal_guard_active);
    assert(ChassisDrive_SetMotion(-300, 0));
    assert(g_pwm[0] == 960U);
    assert(g_pwm[1] == 960U);
    assert(g_direction[0]);
    assert(g_direction[1]);

    ChassisDrive_Brake();
    assert(g_fast_brake_count[0] == 1U);
    assert(g_fast_brake_count[1] == 1U);
    assert(g_driver_enabled);

    assert(DifferentialDrive_SetArmed(false));
    assert(!ChassisDrive_SetMotion(300, 0));
    assert(ChassisDrive_GetStatus(&status));
    assert(status.state == CHASSIS_DRIVE_FAULT);
    assert(!g_driver_enabled);
    assert(g_pwm[0] == 0U);
    assert(g_pwm[1] == 0U);
    puts("chassis_drive_stack_test: PASS");
    return 0;
}
