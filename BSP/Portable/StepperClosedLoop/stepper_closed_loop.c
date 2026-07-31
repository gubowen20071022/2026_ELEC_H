/**
 * @file stepper_closed_loop.c
 * @brief Segmented position controller adapted to the Stepper42 driver.
 */

#include "stepper_closed_loop.h"

#include <limits.h>
#include <stddef.h>

#include "stepper_closed_loop_config.h"
#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Drivers/StepperEncoder/stepper_encoder.h"

typedef struct {
    bool initialized;
    int32_t target_count;
    bool active;
    bool reached;
    StepperClosedLoopFault fault;
    uint8_t settle_cycles;
    bool feedback_pending;
    int8_t expected_sign;
    uint32_t check_steps;
    uint32_t reverse_steps;
    int32_t check_start_position;
    bool positive_direction_is_reverse;
} StepperClosedLoopState;

static StepperClosedLoopState g_closed_loop;

static int32_t angle_to_count(float angle_deg)
{
    float scaled = angle_deg * (float)STEPPER_ENCODER_COUNTS_PER_REV /
        360.0f;

    return (scaled >= 0.0f) ? (int32_t)(scaled + 0.5f) :
                              (int32_t)(scaled - 0.5f);
}

static float count_to_angle(int32_t count)
{
    return (float)count * 360.0f /
        (float)STEPPER_ENCODER_COUNTS_PER_REV;
}

static uint32_t absolute_error(int64_t error)
{
    uint64_t magnitude = (error < 0) ? (uint64_t)(-error) :
                                       (uint64_t)error;

    return (magnitude > UINT32_MAX) ? UINT32_MAX : (uint32_t)magnitude;
}

static int32_t saturate_int32(int64_t value)
{
    if (value > INT32_MAX) {
        return INT32_MAX;
    }
    if (value < INT32_MIN) {
        return INT32_MIN;
    }
    return (int32_t)value;
}

static uint32_t select_frequency(uint32_t error)
{
    if (error > 800U) {
        return 3000U;
    }
    if (error > 200U) {
        return 1800U;
    }
    if (error > 50U) {
        return 900U;
    }
    if (error > 15U) {
        return 450U;
    }
    return 400U;
}

static uint32_t error_to_steps(uint32_t error)
{
    uint64_t numerator =
        (uint64_t)error * STEPPER_CLOSED_LOOP_MOTOR_STEPS_PER_REV;
    uint32_t steps = (uint32_t)(
        (numerator + STEPPER_ENCODER_COUNTS_PER_REV - 1U) /
        STEPPER_ENCODER_COUNTS_PER_REV);

    if (steps == 0U) {
        steps = 1U;
    }
    if (steps > STEPPER_CLOSED_LOOP_MAX_BURST_STEPS) {
        steps = STEPPER_CLOSED_LOOP_MAX_BURST_STEPS;
    }
    return steps;
}

static uint32_t interval_for_frequency(uint32_t frequency_hz)
{
    uint32_t period_us = 1000000U / frequency_hz;

    return period_us - STEPPER42_PULSE_HIGH_US;
}

static void set_fault(StepperClosedLoopFault fault)
{
    Stepper42_RequestStop();
    g_closed_loop.fault = fault;
    g_closed_loop.active = false;
    g_closed_loop.reached = false;
    g_closed_loop.feedback_pending = false;
    g_closed_loop.check_steps = 0U;
    g_closed_loop.reverse_steps = 0U;
}

static void check_feedback(int32_t current)
{
    int64_t movement;

    if (!g_closed_loop.feedback_pending) {
        return;
    }

    g_closed_loop.feedback_pending = false;
    movement = (int64_t)current - g_closed_loop.check_start_position;
    if (((g_closed_loop.expected_sign > 0) &&
         (movement >= STEPPER_CLOSED_LOOP_MOVE_CONFIRM_COUNTS)) ||
        ((g_closed_loop.expected_sign < 0) &&
         (movement <= -STEPPER_CLOSED_LOOP_MOVE_CONFIRM_COUNTS))) {
        g_closed_loop.check_steps = 0U;
        g_closed_loop.reverse_steps = 0U;
        return;
    }

    if (((g_closed_loop.expected_sign > 0) &&
         (movement <= -STEPPER_CLOSED_LOOP_REVERSE_COUNTS)) ||
        ((g_closed_loop.expected_sign < 0) &&
         (movement >= STEPPER_CLOSED_LOOP_REVERSE_COUNTS))) {
        g_closed_loop.reverse_steps += g_closed_loop.check_steps;
        g_closed_loop.check_steps = 0U;
        g_closed_loop.expected_sign = 0;
        if (g_closed_loop.reverse_steps >=
            STEPPER_CLOSED_LOOP_REVERSE_STEP_LIMIT) {
            set_fault(STEPPER_CLOSED_LOOP_FAULT_DIRECTION);
        }
        return;
    }

    if (g_closed_loop.check_steps >=
        STEPPER_CLOSED_LOOP_FEEDBACK_STEP_LIMIT) {
        set_fault(STEPPER_CLOSED_LOOP_FAULT_NO_ENCODER);
    }
}

bool StepperClosedLoop_Init(void)
{
    Stepper42State motor_state;

    g_closed_loop.initialized = false;
    if (!StepperEncoder_IsInitialized() ||
        !Stepper42_GetState(&motor_state) || !motor_state.initialized) {
        return false;
    }

    StepperEncoder_SetZero();
    g_closed_loop.initialized = true;
    g_closed_loop.target_count = 0;
    g_closed_loop.active = false;
    g_closed_loop.reached = true;
    g_closed_loop.fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_closed_loop.settle_cycles = 0U;
    g_closed_loop.feedback_pending = false;
    g_closed_loop.expected_sign = 0;
    g_closed_loop.check_steps = 0U;
    g_closed_loop.reverse_steps = 0U;
    g_closed_loop.check_start_position = 0;
    g_closed_loop.positive_direction_is_reverse =
        (STEPPER_CLOSED_LOOP_POSITIVE_DIR_IS_REVERSE != 0);
    return true;
}

void StepperClosedLoop_Process(void)
{
    Stepper42State motor_state;
    int32_t current;
    int64_t error;
    uint32_t error_magnitude;
    uint32_t steps;
    uint32_t frequency;
    bool reverse;
    int8_t expected_sign;
    Stepper42Status status;

    if (!g_closed_loop.initialized) {
        return;
    }

    current = StepperEncoder_GetCount();
    if (!Stepper42_GetState(&motor_state) || !motor_state.initialized) {
        set_fault(STEPPER_CLOSED_LOOP_FAULT_DRIVER);
        return;
    }
    if (motor_state.moving) {
        return;
    }

    check_feedback(current);
    if (!g_closed_loop.active ||
        (g_closed_loop.fault != STEPPER_CLOSED_LOOP_FAULT_NONE)) {
        return;
    }

    error = (int64_t)g_closed_loop.target_count - current;
    error_magnitude = absolute_error(error);
    if (error_magnitude <= STEPPER_CLOSED_LOOP_TOLERANCE_COUNTS) {
        if (g_closed_loop.settle_cycles <
            STEPPER_CLOSED_LOOP_SETTLE_CYCLES) {
            g_closed_loop.settle_cycles++;
        }
        if (g_closed_loop.settle_cycles >=
            STEPPER_CLOSED_LOOP_SETTLE_CYCLES) {
            g_closed_loop.reached = true;
        }
        return;
    }

    g_closed_loop.settle_cycles = 0U;
    g_closed_loop.reached = false;
    steps = error_to_steps(error_magnitude);
    frequency = select_frequency(error_magnitude);
    expected_sign = (error > 0) ? 1 : -1;
    reverse = (expected_sign > 0) ?
        g_closed_loop.positive_direction_is_reverse :
        !g_closed_loop.positive_direction_is_reverse;

    status = Stepper42_SetIntervalUs(interval_for_frequency(frequency));
    if (status == STEPPER42_STATUS_OK) {
        status = Stepper42_StartSteps(
            reverse ? -(int32_t)steps : (int32_t)steps);
    }
    if (status != STEPPER42_STATUS_OK) {
        set_fault(STEPPER_CLOSED_LOOP_FAULT_DRIVER);
        return;
    }

    if ((g_closed_loop.check_steps == 0U) ||
        (g_closed_loop.expected_sign != expected_sign)) {
        g_closed_loop.check_start_position = current;
        g_closed_loop.check_steps = 0U;
        g_closed_loop.expected_sign = expected_sign;
    }
    g_closed_loop.check_steps += steps;
    g_closed_loop.feedback_pending = true;
}

bool StepperClosedLoop_SetTargetAngle(float target_deg)
{
    if (!g_closed_loop.initialized || (target_deg != target_deg) ||
        (target_deg > 100000.0f) || (target_deg < -100000.0f) ||
        (g_closed_loop.fault != STEPPER_CLOSED_LOOP_FAULT_NONE)) {
        return false;
    }

    g_closed_loop.target_count = angle_to_count(target_deg);
    g_closed_loop.active = true;
    g_closed_loop.reached = false;
    g_closed_loop.settle_cycles = 0U;
    return true;
}

void StepperClosedLoop_SetZero(void)
{
    if (!g_closed_loop.initialized) {
        return;
    }

    Stepper42_RequestStop();
    StepperEncoder_SetZero();
    g_closed_loop.target_count = 0;
    g_closed_loop.active = false;
    g_closed_loop.reached = true;
    g_closed_loop.fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_closed_loop.feedback_pending = false;
    g_closed_loop.check_steps = 0U;
    g_closed_loop.reverse_steps = 0U;
}

void StepperClosedLoop_Stop(void)
{
    if (!g_closed_loop.initialized) {
        return;
    }

    Stepper42_RequestStop();
    g_closed_loop.active = false;
    g_closed_loop.reached = false;
    g_closed_loop.feedback_pending = false;
    g_closed_loop.check_steps = 0U;
    g_closed_loop.reverse_steps = 0U;
}

void StepperClosedLoop_ClearFault(void)
{
    if (!g_closed_loop.initialized) {
        return;
    }

    Stepper42_RequestStop();
    g_closed_loop.target_count = StepperEncoder_GetCount();
    g_closed_loop.active = false;
    g_closed_loop.reached = true;
    g_closed_loop.fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_closed_loop.feedback_pending = false;
    g_closed_loop.check_steps = 0U;
    g_closed_loop.reverse_steps = 0U;
}

bool StepperClosedLoop_TogglePositiveDirection(void)
{
    Stepper42State motor_state;

    if (!g_closed_loop.initialized ||
        !Stepper42_GetState(&motor_state) || motor_state.moving) {
        return false;
    }

    g_closed_loop.positive_direction_is_reverse =
        !g_closed_loop.positive_direction_is_reverse;
    g_closed_loop.reverse_steps = 0U;
    return true;
}

bool StepperClosedLoop_IsReached(void)
{
    return g_closed_loop.initialized && g_closed_loop.reached;
}

StepperClosedLoopFault StepperClosedLoop_GetFault(void)
{
    return g_closed_loop.initialized ? g_closed_loop.fault :
        STEPPER_CLOSED_LOOP_FAULT_DRIVER;
}

float StepperClosedLoop_GetCurrentAngleDeg(void)
{
    return StepperEncoder_GetAngleDeg();
}

bool StepperClosedLoop_GetSnapshot(StepperClosedLoopSnapshot *snapshot)
{
    int64_t error;

    if (!g_closed_loop.initialized || (snapshot == NULL)) {
        return false;
    }

    snapshot->current_count = StepperEncoder_GetCount();
    snapshot->target_count = g_closed_loop.target_count;
    error = (int64_t)snapshot->target_count - snapshot->current_count;
    snapshot->error_count = saturate_int32(error);
    snapshot->current_angle_deg = count_to_angle(snapshot->current_count);
    snapshot->target_angle_deg = count_to_angle(snapshot->target_count);
    snapshot->active = g_closed_loop.active;
    snapshot->reached = g_closed_loop.reached;
    snapshot->fault = g_closed_loop.fault;
    return true;
}
