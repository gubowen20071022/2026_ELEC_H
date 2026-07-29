#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "BSP/Portable/Attitude/attitude.h"
#include "BSP/Portable/HeadingHold/heading_hold.h"
#include "BSP/Portable/HeadingHold/heading_hold_config.h"

static AttitudeSample g_test_sample;
static bool g_test_sample_available;
static uint32_t g_test_now_ms;

bool Attitude_GetLatest(AttitudeSample *sample)
{
    if (!g_test_sample_available || (sample == 0)) {
        return false;
    }
    *sample = g_test_sample;
    return true;
}

uint32_t bsp_port_time_ms(void)
{
    return g_test_now_ms;
}

static void set_sample(float yaw_deg, uint32_t timestamp_ms,
                       uint32_t now_ms)
{
    g_test_sample.yaw_deg = yaw_deg;
    g_test_sample.timestamp_ms = timestamp_ms;
    g_test_sample_available = true;
    g_test_now_ms = now_ms;
}

static bool float_near(float actual, float expected)
{
    float difference = actual - expected;

    if (difference < 0.0f) {
        difference = -difference;
    }
    return difference < 0.01f;
}

int main(void)
{
    HeadingHoldCommand command;

    g_test_sample_available = false;
    g_test_now_ms = 0U;
    HeadingHold_Init();
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_NOT_STARTED);
    assert(HeadingHold_Start() == HEADING_HOLD_STATUS_MPU_UNAVAILABLE);

    set_sample(170.0f, 100U, 100U);
    assert(HeadingHold_Start() == HEADING_HOLD_STATUS_OK);
    assert(float_near(HeadingHold_GetCurrentYaw(), 170.0f));
    assert(float_near(HeadingHold_GetTargetYaw(), -100.0f));
    assert(float_near(HeadingHold_GetError(), -90.0f));

    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_OK);
    assert(command.command_ready);
    assert(command.forward_speed == 300);
    assert(command.turn_speed == 0);

    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_WAITING);
    assert(!command.command_ready);

    set_sample(171.0f, 105U, 105U);
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_WAITING);

    set_sample(-99.0f, 110U, 110U);
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_OK);
    assert(command.command_ready);
    assert(command.turn_speed ==
           (int16_t)(HEADING_HOLD_KP * HEADING_HOLD_OUTPUT_SIGN));

    set_sample(-100.2f, 120U, 120U);
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_OK);
    assert(float_near(HeadingHold_GetError(), 0.0f));
    assert(command.turn_speed == 0);

    set_sample(0.0f, 130U, 130U);
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_OK);
    assert(command.turn_speed == 800);

    g_test_now_ms = 331U;
    assert(HeadingHold_Update(&command) == HEADING_HOLD_STATUS_MPU_STALE);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed == 0);

    g_test_sample_available = false;
    assert(HeadingHold_Update(&command) ==
           HEADING_HOLD_STATUS_MPU_UNAVAILABLE);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed == 0);
    return 0;
}
