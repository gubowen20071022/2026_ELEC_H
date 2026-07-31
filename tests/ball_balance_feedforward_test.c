#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Portable/VehicleMotion/ball_balance_feedforward.h"

static short g_raw_acceleration[3];
static bool g_read_ok = true;

int MPU6050_ReadAcc(short acceleration[3])
{
    if (!g_read_ok) {
        return -1;
    }
    acceleration[0] = g_raw_acceleration[0];
    acceleration[1] = g_raw_acceleration[1];
    acceleration[2] = g_raw_acceleration[2];
    return 0;
}

static BallBalanceFeedforwardOutput output(void)
{
    BallBalanceFeedforwardOutput value;

    assert(BallBalanceFeedforward_GetOutput(&value));
    return value;
}

static uint32_t calibrate(uint32_t now_ms, short zero_raw)
{
    g_raw_acceleration[0] = zero_raw;
    g_raw_acceleration[1] = 0;
    g_raw_acceleration[2] = 16384;
    for (uint32_t index = 0U; index < 30U; index++) {
        now_ms += 10U;
        BallBalanceFeedforward_Task(now_ms, true);
    }
    assert(output().sensor_available);
    assert(output().calibrated);
    return now_ms;
}

static void assert_close(float actual, float expected, float tolerance)
{
    assert(fabsf(actual - expected) <= tolerance);
}

int main(void)
{
    BallBalanceFeedforwardOutput value;
    uint32_t now_ms = 0U;

    BallBalanceFeedforward_Init(now_ms, true);
    now_ms = calibrate(now_ms, 1000);
    BallBalanceFeedforward_BeginMotion();

    /* About +0.50 m/s2 forward: lower the right end of the 25 cm lever. */
    g_raw_acceleration[0] = 1835;
    for (uint32_t index = 0U; index < 20U; index++) {
        now_ms += 10U;
        BallBalanceFeedforward_Task(now_ms, false);
    }
    value = output();
    assert_close(value.acceleration_mps2, 0.50f, 0.02f);
    assert_close(value.actuator_offset_mm, -12.74f, 0.6f);
    assert(value.action == BALL_BALANCE_ACTION_LOWER_RIGHT);
    assert((value.target_steps >= 170U) &&
           (value.target_steps <= 185U));

    /* About -0.50 m/s2 (braking): raise the right end. */
    BallBalanceFeedforward_Init(now_ms, true);
    now_ms = calibrate(now_ms, 1000);
    BallBalanceFeedforward_BeginMotion();
    g_raw_acceleration[0] = 165;
    for (uint32_t index = 0U; index < 20U; index++) {
        now_ms += 10U;
        BallBalanceFeedforward_Task(now_ms, false);
    }
    value = output();
    assert_close(value.acceleration_mps2, -0.50f, 0.02f);
    assert(value.actuator_offset_mm > 0.0f);
    assert(value.action == BALL_BALANCE_ACTION_RAISE_RIGHT);

    /* The crank command is limited to 60 degrees, away from dead points. */
    BallBalanceFeedforward_Init(now_ms, true);
    now_ms = calibrate(now_ms, 1000);
    BallBalanceFeedforward_BeginMotion();
    g_raw_acceleration[0] = 7000;
    for (uint32_t index = 0U; index < 20U; index++) {
        now_ms += 10U;
        BallBalanceFeedforward_Task(now_ms, false);
    }
    value = output();
    assert_close(value.actuator_offset_mm, -17.32f, 0.1f);
    assert((value.target_steps >= 265U) &&
           (value.target_steps <= 268U));
    assert(value.action == BALL_BALANCE_ACTION_LOWER_RIGHT);

    /* Small stationary noise remains a HOLD recommendation. */
    BallBalanceFeedforward_Init(now_ms, true);
    now_ms = calibrate(now_ms, 1000);
    BallBalanceFeedforward_BeginMotion();
    g_raw_acceleration[0] = 1010;
    for (uint32_t index = 0U; index < 20U; index++) {
        now_ms += 10U;
        BallBalanceFeedforward_Task(now_ms, false);
    }
    value = output();
    assert(value.acceleration_mps2 == 0.0f);
    assert(value.target_steps == 0U);
    assert(value.action == BALL_BALANCE_ACTION_HOLD);

    /* A transient I2C error is reported, then the next sample recovers. */
    g_read_ok = false;
    now_ms += 10U;
    BallBalanceFeedforward_Task(now_ms, false);
    assert(!output().sensor_available);
    g_read_ok = true;
    now_ms += 10U;
    BallBalanceFeedforward_Task(now_ms, false);
    assert(output().sensor_available);
    assert(output().calibrated);

    puts("ball_balance_feedforward_test: PASS");
    return 0;
}
