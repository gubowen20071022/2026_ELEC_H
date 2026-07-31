#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Portable/StepperClosedLoop/stepper_closed_loop.h"

static bool g_encoder_initialized;
static int32_t g_encoder_count;
static bool g_motor_initialized;
static bool g_motor_moving;
static bool g_stop_requested;
static int32_t g_last_steps;
static uint32_t g_last_interval_us;
static Stepper42Status g_motor_status;

bool StepperEncoder_IsInitialized(void)
{
    return g_encoder_initialized;
}

int32_t StepperEncoder_GetCount(void)
{
    return g_encoder_count;
}

float StepperEncoder_GetAngleDeg(void)
{
    return (float)g_encoder_count * 360.0f / 4000.0f;
}

void StepperEncoder_SetZero(void)
{
    g_encoder_count = 0;
}

bool Stepper42_GetState(Stepper42State *state)
{
    if (state == NULL) {
        return false;
    }
    state->initialized = g_motor_initialized;
    state->enabled = true;
    state->moving = g_motor_moving;
    state->direction = STEPPER42_DIRECTION_FORWARD;
    state->position = 0;
    state->interval_us = g_last_interval_us;
    state->last_status = g_motor_status;
    return true;
}

Stepper42Status Stepper42_SetIntervalUs(uint32_t interval_us)
{
    g_last_interval_us = interval_us;
    return g_motor_status;
}

Stepper42Status Stepper42_StartSteps(int32_t steps)
{
    if (g_motor_status == STEPPER42_STATUS_OK) {
        g_last_steps = steps;
        g_motor_moving = true;
    }
    return g_motor_status;
}

void Stepper42_RequestStop(void)
{
    g_stop_requested = true;
    g_motor_moving = false;
}

static void reset_fakes(void)
{
    g_encoder_initialized = true;
    g_encoder_count = 0;
    g_motor_initialized = true;
    g_motor_moving = false;
    g_stop_requested = false;
    g_last_steps = 0;
    g_last_interval_us = 0U;
    g_motor_status = STEPPER42_STATUS_OK;
}

static void finish_burst(int32_t encoder_delta)
{
    assert(g_motor_moving);
    g_motor_moving = false;
    g_encoder_count += encoder_delta;
}

static StepperClosedLoopSnapshot get_snapshot(void)
{
    StepperClosedLoopSnapshot snapshot;

    assert(StepperClosedLoop_GetSnapshot(&snapshot));
    return snapshot;
}

static void test_init_target_and_reached(void)
{
    StepperClosedLoopSnapshot snapshot;

    reset_fakes();
    assert(StepperClosedLoop_Init());
    assert(StepperClosedLoop_IsReached());
    assert(StepperClosedLoop_SetTargetAngle(90.0f));
    StepperClosedLoop_Process();
    assert(g_last_steps == -8);
    assert(g_last_interval_us == 323U);

    finish_burst(10);
    StepperClosedLoop_Process();
    assert(g_motor_moving);
    finish_burst(990);
    StepperClosedLoop_Process();
    StepperClosedLoop_Process();
    StepperClosedLoop_Process();
    assert(StepperClosedLoop_IsReached());
    snapshot = get_snapshot();
    assert(snapshot.current_count == 1000);
    assert(snapshot.target_count == 1000);
    assert(snapshot.fault == STEPPER_CLOSED_LOOP_FAULT_NONE);
}

static void test_no_feedback_fault(void)
{
    unsigned int burst;

    reset_fakes();
    assert(StepperClosedLoop_Init());
    assert(StepperClosedLoop_SetTargetAngle(360.0f));
    for (burst = 0U; burst < 8U; burst++) {
        StepperClosedLoop_Process();
        assert(g_motor_moving);
        finish_burst(0);
    }
    StepperClosedLoop_Process();
    assert(StepperClosedLoop_GetFault() ==
           STEPPER_CLOSED_LOOP_FAULT_NO_ENCODER);
    assert(g_stop_requested);
}

static void test_reverse_and_driver_faults(void)
{
    unsigned int burst;

    reset_fakes();
    assert(StepperClosedLoop_Init());
    assert(StepperClosedLoop_SetTargetAngle(360.0f));
    for (burst = 0U; burst < 8U; burst++) {
        StepperClosedLoop_Process();
        assert(g_motor_moving);
        finish_burst(-3);
    }
    StepperClosedLoop_Process();
    assert(StepperClosedLoop_GetFault() ==
           STEPPER_CLOSED_LOOP_FAULT_DIRECTION);

    StepperClosedLoop_ClearFault();
    g_motor_status = STEPPER42_STATUS_PORT_ERROR;
    assert(StepperClosedLoop_SetTargetAngle(10.0f));
    StepperClosedLoop_Process();
    assert(StepperClosedLoop_GetFault() ==
           STEPPER_CLOSED_LOOP_FAULT_DRIVER);
}

static void test_commands_and_validation(void)
{
    StepperClosedLoopSnapshot snapshot;

    reset_fakes();
    assert(StepperClosedLoop_Init());
    assert(!StepperClosedLoop_SetTargetAngle(0.0f / 0.0f));
    assert(!StepperClosedLoop_SetTargetAngle(100001.0f));
    assert(StepperClosedLoop_TogglePositiveDirection());
    assert(StepperClosedLoop_SetTargetAngle(-5.0f));
    StepperClosedLoop_Process();
    assert(g_last_steps < 0);
    StepperClosedLoop_Stop();
    assert(!StepperClosedLoop_IsReached());
    StepperClosedLoop_SetZero();
    assert(StepperClosedLoop_IsReached());
    snapshot = get_snapshot();
    assert(!snapshot.active);
    assert(snapshot.current_count == 0);
    assert(!StepperClosedLoop_GetSnapshot(NULL));
}

int main(void)
{
    test_init_target_and_reached();
    test_no_feedback_fault();
    test_reverse_and_driver_faults();
    test_commands_and_validation();
    puts("stepper_closed_loop_test: PASS");
    return 0;
}
