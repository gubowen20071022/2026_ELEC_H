#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Portable/ChassisDrive/chassis_drive.h"
#include "BSP/Portable/LineTracker/app_irtracking.h"

static bool g_driver_enabled;
static uint16_t g_pwm[2];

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
    (void)motor_id;
    (void)positive;
}

void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id)
{
    (void)motor_id;
}

void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id)
{
    (void)motor_id;
}

void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    g_pwm[motor_id] = compare_counts;
}

static void reset_drive(void)
{
    assert(ChassisDrive_Init());
    assert(ChassisDrive_SetArmed(true));
    assert(g_driver_enabled);
    LineWalking_Reset();
}

int main(void)
{
    const uint16_t left_black[8] =
        {0U, 1U, 1U, 1U, 1U, 1U, 1U, 1U};
    const uint16_t center_black[8] =
        {1U, 1U, 1U, 0U, 0U, 1U, 1U, 1U};
    const uint16_t right_black[8] =
        {1U, 1U, 1U, 1U, 1U, 1U, 1U, 0U};

    reset_drive();
    assert(LineWalkingAtSpeed(left_black, 500));
    assert(g_pwm[1] > g_pwm[0]);

    reset_drive();
    assert(LineWalkingAtSpeed(center_black, 500));
    assert(g_pwm[0] == g_pwm[1]);

    reset_drive();
    assert(LineWalkingAtSpeed(right_black, 500));
    assert(g_pwm[0] > g_pwm[1]);

    puts("line_tracker_motor_integration_test: PASS");
    return 0;
}
