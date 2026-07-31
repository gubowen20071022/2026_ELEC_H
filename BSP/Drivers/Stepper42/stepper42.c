/**
 * @file stepper42.c
 * @brief Interrupt-driven motion and state handling for Stepper42.
 */

#include "stepper42.h"

#include <limits.h>
#include <stddef.h>

#include "bsp_port_stepper42.h"

typedef enum {
    STEPPER42_MOTION_IDLE = 0,
    STEPPER42_MOTION_FIXED,
    STEPPER42_MOTION_ACCEL_STEPS,
    STEPPER42_MOTION_ACCEL_TIME
} Stepper42MotionMode;

typedef struct {
    bool initialized;
    bool enabled;
    bool moving;
    bool stop_requested;
    Stepper42Direction direction;
    int32_t position;
    uint32_t interval_us;
    Stepper42Status last_status;
    Stepper42MotionMode motion_mode;
    uint32_t total_pulses;
    uint32_t completed_pulses;
    uint32_t current_period_us;
    uint64_t time_budget_us;
    uint64_t elapsed_us;
} Stepper42DriverState;

static volatile Stepper42DriverState g_stepper42 = {
    false,
    false,
    false,
    false,
    STEPPER42_DIRECTION_FORWARD,
    0,
    STEPPER42_DEFAULT_INTERVAL_US,
    STEPPER42_STATUS_NOT_INITIALIZED,
    STEPPER42_MOTION_IDLE,
    0U,
    0U,
    0U,
    0U,
    0U
};

static Stepper42Status set_status(Stepper42Status status)
{
    g_stepper42.last_status = status;
    return status;
}

static Stepper42Status map_port_status(BspStepper42PortStatus status)
{
    switch (status) {
        case BSP_STEPPER42_PORT_STATUS_OK:
            return STEPPER42_STATUS_OK;
        case BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED:
            return STEPPER42_STATUS_PORT_NOT_CONFIGURED;
        case BSP_STEPPER42_PORT_STATUS_ERROR:
        default:
            return STEPPER42_STATUS_PORT_ERROR;
    }
}

static Stepper42Status require_ready(void)
{
    if (!g_stepper42.initialized) {
        return set_status(STEPPER42_STATUS_NOT_INITIALIZED);
    }
    if (g_stepper42.moving) {
        return set_status(STEPPER42_STATUS_BUSY);
    }
    return STEPPER42_STATUS_OK;
}

static bool endpoint_fits(Stepper42Direction direction, uint32_t count)
{
    int64_t endpoint = (int64_t)g_stepper42.position;

    endpoint += (direction == STEPPER42_DIRECTION_FORWARD) ?
        (int64_t)count : -(int64_t)count;
    return (endpoint >= INT32_MIN) && (endpoint <= INT32_MAX);
}

static bool next_position_fits(void)
{
    return !(((g_stepper42.direction == STEPPER42_DIRECTION_FORWARD) &&
              (g_stepper42.position == INT32_MAX)) ||
             ((g_stepper42.direction == STEPPER42_DIRECTION_REVERSE) &&
              (g_stepper42.position == INT32_MIN)));
}

static uint32_t period_from_interval(uint32_t interval_us)
{
    return STEPPER42_PULSE_HIGH_US + interval_us;
}

static uint32_t interpolate_interval(uint32_t start,
                                     uint32_t end,
                                     uint64_t numerator,
                                     uint64_t denominator)
{
    int64_t difference;
    int64_t value;

    if (denominator == 0U) {
        return end;
    }

    difference = (int64_t)end - (int64_t)start;
    value = (int64_t)start +
        (difference * (int64_t)numerator) / (int64_t)denominator;
    return (uint32_t)value;
}

static uint32_t acceleration_interval(uint32_t index,
                                      uint32_t phase_count,
                                      bool accelerating)
{
    uint32_t target_interval = g_stepper42.interval_us;
    uint32_t start = accelerating ? STEPPER42_ACCEL_START_INTERVAL_US :
                                    target_interval;
    uint32_t end = accelerating ? target_interval :
                                  STEPPER42_ACCEL_START_INTERVAL_US;

    if (phase_count <= 1U) {
        return end;
    }
    return interpolate_interval(start, end, index, phase_count - 1U);
}

static uint32_t stepped_acceleration_period(uint32_t total,
                                            uint32_t pulse_index)
{
    uint32_t accel_count = total / 4U;
    uint32_t decel_count = total / 4U;
    uint32_t cruise_count = total - accel_count - decel_count;
    uint32_t interval_us;

    if (pulse_index < accel_count) {
        interval_us = acceleration_interval(pulse_index, accel_count, true);
    } else if (pulse_index < (accel_count + cruise_count)) {
        interval_us = g_stepper42.interval_us;
    } else {
        interval_us = acceleration_interval(
            pulse_index - accel_count - cruise_count,
            decel_count,
            false);
    }
    return period_from_interval(interval_us);
}

static uint32_t timed_acceleration_period(uint64_t budget_us,
                                          uint64_t elapsed_us)
{
    uint64_t accel_end = budget_us / 4U;
    uint64_t cruise_end = accel_end + (budget_us / 2U);
    uint32_t interval_us;

    if ((elapsed_us < accel_end) && (accel_end != 0U)) {
        interval_us = interpolate_interval(
            STEPPER42_ACCEL_START_INTERVAL_US,
            g_stepper42.interval_us,
            elapsed_us,
            accel_end);
    } else if (elapsed_us < cruise_end) {
        interval_us = g_stepper42.interval_us;
    } else {
        interval_us = interpolate_interval(
            g_stepper42.interval_us,
            STEPPER42_ACCEL_START_INTERVAL_US,
            elapsed_us - cruise_end,
            budget_us - cruise_end);
    }
    return period_from_interval(interval_us);
}

static void reset_motion_fields(void)
{
    g_stepper42.motion_mode = STEPPER42_MOTION_IDLE;
    g_stepper42.total_pulses = 0U;
    g_stepper42.completed_pulses = 0U;
    g_stepper42.current_period_us = 0U;
    g_stepper42.time_budget_us = 0U;
    g_stepper42.elapsed_us = 0U;
}

static Stepper42Status fail_motion_start(Stepper42Status status)
{
    (void)bsp_port_stepper42_stop_pulses();
    g_stepper42.moving = false;
    g_stepper42.stop_requested = false;
    reset_motion_fields();
    if ((status == STEPPER42_STATUS_PORT_ERROR) ||
        (status == STEPPER42_STATUS_PORT_NOT_CONFIGURED)) {
        (void)bsp_port_stepper42_set_enabled(false);
        g_stepper42.enabled = false;
    }
    return set_status(status);
}

static void finish_motion_from_irq(Stepper42Status status)
{
    Stepper42Status stop_status = map_port_status(
        bsp_port_stepper42_stop_pulses());

    if ((status == STEPPER42_STATUS_OK) &&
        (stop_status != STEPPER42_STATUS_OK)) {
        status = stop_status;
    }
    if ((status == STEPPER42_STATUS_PORT_ERROR) ||
        (status == STEPPER42_STATUS_PORT_NOT_CONFIGURED)) {
        (void)bsp_port_stepper42_set_enabled(false);
        g_stepper42.enabled = false;
    }

    g_stepper42.stop_requested = false;
    reset_motion_fields();
    g_stepper42.last_status = status;
    g_stepper42.moving = false;
}

static Stepper42Status start_motion(Stepper42Direction direction,
                                    Stepper42MotionMode mode,
                                    uint32_t pulse_count,
                                    uint64_t time_budget_us,
                                    uint32_t first_period_us)
{
    Stepper42Status status = require_ready();

    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    if ((mode != STEPPER42_MOTION_ACCEL_TIME) &&
        !endpoint_fits(direction, pulse_count)) {
        return set_status(STEPPER42_STATUS_POSITION_OVERFLOW);
    }
    if ((mode == STEPPER42_MOTION_ACCEL_TIME) && !next_position_fits()) {
        return set_status(STEPPER42_STATUS_POSITION_OVERFLOW);
    }

    status = Stepper42_SetDirection(direction);
    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    if (!g_stepper42.enabled) {
        status = Stepper42_SetEnabled(true);
        if (status != STEPPER42_STATUS_OK) {
            return status;
        }
    }

    g_stepper42.stop_requested = false;
    g_stepper42.motion_mode = mode;
    g_stepper42.total_pulses = pulse_count;
    g_stepper42.completed_pulses = 0U;
    g_stepper42.current_period_us = first_period_us;
    g_stepper42.time_budget_us = time_budget_us;
    g_stepper42.elapsed_us = 0U;
    g_stepper42.last_status = STEPPER42_STATUS_OK;
    g_stepper42.moving = true;

    status = map_port_status(
        bsp_port_stepper42_start_pulses(first_period_us));
    if (status != STEPPER42_STATUS_OK) {
        return fail_motion_start(status);
    }
    return STEPPER42_STATUS_OK;
}

static Stepper42Status start_fixed(Stepper42Direction direction,
                                   uint32_t pulse_count,
                                   uint32_t period_us)
{
    if (pulse_count == 0U) {
        return (require_ready() == STEPPER42_STATUS_OK) ?
            set_status(STEPPER42_STATUS_OK) : g_stepper42.last_status;
    }
    return start_motion(direction,
                        STEPPER42_MOTION_FIXED,
                        pulse_count,
                        0U,
                        period_us);
}

static Stepper42Status wait_for_motion(void)
{
    while (g_stepper42.moving) {
        /* Pulses and completion are serviced by STEPPER_PULSE IRQ. */
    }
    return g_stepper42.last_status;
}

static Stepper42Direction direction_from_steps(int32_t steps)
{
    return (steps < 0) ? STEPPER42_DIRECTION_REVERSE :
                         STEPPER42_DIRECTION_FORWARD;
}

static uint32_t magnitude_from_steps(int32_t steps)
{
    return (steps < 0) ? (uint32_t)(-(int64_t)steps) : (uint32_t)steps;
}

Stepper42Status Stepper42_Init(void)
{
    Stepper42Status status;

    g_stepper42.initialized = false;
    g_stepper42.enabled = false;
    g_stepper42.moving = false;
    g_stepper42.stop_requested = false;
    g_stepper42.direction = STEPPER42_DIRECTION_FORWARD;
    g_stepper42.position = 0;
    g_stepper42.interval_us = STEPPER42_DEFAULT_INTERVAL_US;
    reset_motion_fields();

    status = map_port_status(bsp_port_stepper42_init_safe());
    if (status != STEPPER42_STATUS_OK) {
        return set_status(status);
    }

    g_stepper42.initialized = true;
    return set_status(STEPPER42_STATUS_OK);
}

Stepper42Status Stepper42_SetEnabled(bool enabled)
{
    Stepper42Status status = require_ready();

    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    if (g_stepper42.enabled == enabled) {
        return set_status(STEPPER42_STATUS_OK);
    }

    status = map_port_status(bsp_port_stepper42_set_enabled(enabled));
    if (status != STEPPER42_STATUS_OK) {
        return set_status(status);
    }
    g_stepper42.enabled = enabled;
    if (enabled) {
        bsp_port_stepper42_delay_us(STEPPER42_ENABLE_SETTLE_US);
    }
    return set_status(STEPPER42_STATUS_OK);
}

Stepper42Status Stepper42_SetDirection(Stepper42Direction direction)
{
    Stepper42Status status = require_ready();
    bool direction_changed;

    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    if ((direction != STEPPER42_DIRECTION_FORWARD) &&
        (direction != STEPPER42_DIRECTION_REVERSE)) {
        return set_status(STEPPER42_STATUS_INVALID_ARGUMENT);
    }

    direction_changed = (g_stepper42.direction != direction);
    status = map_port_status(bsp_port_stepper42_set_direction(
        direction == STEPPER42_DIRECTION_REVERSE));
    if (status != STEPPER42_STATUS_OK) {
        return set_status(status);
    }
    g_stepper42.direction = direction;
    if (direction_changed) {
        bsp_port_stepper42_delay_us(STEPPER42_DIRECTION_SETUP_US);
    }
    return set_status(STEPPER42_STATUS_OK);
}

Stepper42Status Stepper42_SetIntervalUs(uint32_t interval_us)
{
    Stepper42Status status = require_ready();

    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    if ((interval_us < STEPPER42_MIN_INTERVAL_US) ||
        (interval_us > STEPPER42_MAX_INTERVAL_US)) {
        return set_status(STEPPER42_STATUS_INVALID_ARGUMENT);
    }
    g_stepper42.interval_us = interval_us;
    return set_status(STEPPER42_STATUS_OK);
}

Stepper42Status Stepper42_StartSteps(int32_t steps)
{
    return start_fixed(direction_from_steps(steps),
                       magnitude_from_steps(steps),
                       period_from_interval(g_stepper42.interval_us));
}

Stepper42Status Stepper42_StartStepsAccel(int32_t steps)
{
    Stepper42Direction direction = direction_from_steps(steps);
    uint32_t pulse_count = magnitude_from_steps(steps);

    if (pulse_count == 0U) {
        return (require_ready() == STEPPER42_STATUS_OK) ?
            set_status(STEPPER42_STATUS_OK) : g_stepper42.last_status;
    }
    return start_motion(direction,
                        STEPPER42_MOTION_ACCEL_STEPS,
                        pulse_count,
                        0U,
                        stepped_acceleration_period(pulse_count, 0U));
}

Stepper42Status Stepper42_MoveSteps(int32_t steps)
{
    Stepper42Status status = Stepper42_StartSteps(steps);

    return (status == STEPPER42_STATUS_OK) ? wait_for_motion() : status;
}

Stepper42Status Stepper42_MoveStepsAccel(int32_t steps)
{
    Stepper42Status status = Stepper42_StartStepsAccel(steps);

    return (status == STEPPER42_STATUS_OK) ? wait_for_motion() : status;
}

Stepper42Status Stepper42_RunForMs(uint32_t time_ms)
{
    uint64_t budget_us;
    uint32_t period_us;
    uint64_t pulse_count;
    Stepper42Status status;

    if (time_ms == 0U) {
        return (require_ready() == STEPPER42_STATUS_OK) ?
            set_status(STEPPER42_STATUS_OK) : g_stepper42.last_status;
    }

    budget_us = (uint64_t)time_ms * 1000U;
    period_us = period_from_interval(g_stepper42.interval_us);
    pulse_count = budget_us / period_us;
    if (pulse_count > UINT32_MAX) {
        return set_status(STEPPER42_STATUS_POSITION_OVERFLOW);
    }

    status = start_fixed(g_stepper42.direction,
                         (uint32_t)pulse_count,
                         period_us);
    return (status == STEPPER42_STATUS_OK) ? wait_for_motion() : status;
}

Stepper42Status Stepper42_RunForMsAccel(uint32_t time_ms)
{
    uint64_t budget_us = (uint64_t)time_ms * 1000U;
    uint32_t first_period_us;
    Stepper42Status status;

    if (time_ms == 0U) {
        return (require_ready() == STEPPER42_STATUS_OK) ?
            set_status(STEPPER42_STATUS_OK) : g_stepper42.last_status;
    }

    first_period_us = timed_acceleration_period(budget_us, 0U);
    if (first_period_us > budget_us) {
        return (require_ready() == STEPPER42_STATUS_OK) ?
            set_status(STEPPER42_STATUS_OK) : g_stepper42.last_status;
    }

    status = start_motion(g_stepper42.direction,
                          STEPPER42_MOTION_ACCEL_TIME,
                          0U,
                          budget_us,
                          first_period_us);
    return (status == STEPPER42_STATUS_OK) ? wait_for_motion() : status;
}

Stepper42Status Stepper42_SetPosition(int32_t position)
{
    Stepper42Status status = require_ready();

    if (status != STEPPER42_STATUS_OK) {
        return status;
    }
    g_stepper42.position = position;
    return set_status(STEPPER42_STATUS_OK);
}

Stepper42Status Stepper42_MoveTo(int32_t position)
{
    int64_t difference;
    Stepper42Direction direction;
    uint32_t pulse_count;
    Stepper42Status status;

    if (require_ready() != STEPPER42_STATUS_OK) {
        return g_stepper42.last_status;
    }
    difference = (int64_t)position - (int64_t)g_stepper42.position;
    direction = (difference < 0) ? STEPPER42_DIRECTION_REVERSE :
                                   STEPPER42_DIRECTION_FORWARD;
    pulse_count = (difference < 0) ? (uint32_t)(-difference) :
                                     (uint32_t)difference;
    status = start_fixed(direction,
                         pulse_count,
                         period_from_interval(g_stepper42.interval_us));
    return (status == STEPPER42_STATUS_OK) ? wait_for_motion() : status;
}

void Stepper42_RequestStop(void)
{
    if (g_stepper42.moving) {
        g_stepper42.stop_requested = true;
    }
}

void Stepper42_PulseIRQHandler(void)
{
    uint32_t next_period_us;
    Stepper42Status status;

    if (!g_stepper42.moving) {
        return;
    }
    if (!next_position_fits()) {
        finish_motion_from_irq(STEPPER42_STATUS_POSITION_OVERFLOW);
        return;
    }

    if (g_stepper42.direction == STEPPER42_DIRECTION_FORWARD) {
        g_stepper42.position++;
    } else {
        g_stepper42.position--;
    }
    g_stepper42.completed_pulses++;

    if (g_stepper42.motion_mode == STEPPER42_MOTION_ACCEL_TIME) {
        g_stepper42.elapsed_us += g_stepper42.current_period_us;
    }

    if (g_stepper42.stop_requested) {
        finish_motion_from_irq(STEPPER42_STATUS_ABORTED);
        return;
    }
    if ((g_stepper42.motion_mode != STEPPER42_MOTION_ACCEL_TIME) &&
        (g_stepper42.completed_pulses >= g_stepper42.total_pulses)) {
        finish_motion_from_irq(STEPPER42_STATUS_OK);
        return;
    }

    switch (g_stepper42.motion_mode) {
        case STEPPER42_MOTION_FIXED:
            next_period_us = g_stepper42.current_period_us;
            break;
        case STEPPER42_MOTION_ACCEL_STEPS:
            next_period_us = stepped_acceleration_period(
                g_stepper42.total_pulses,
                g_stepper42.completed_pulses);
            break;
        case STEPPER42_MOTION_ACCEL_TIME:
            next_period_us = timed_acceleration_period(
                g_stepper42.time_budget_us,
                g_stepper42.elapsed_us);
            if (next_period_us >
                (g_stepper42.time_budget_us - g_stepper42.elapsed_us)) {
                finish_motion_from_irq(STEPPER42_STATUS_OK);
                return;
            }
            if (!next_position_fits()) {
                finish_motion_from_irq(STEPPER42_STATUS_POSITION_OVERFLOW);
                return;
            }
            break;
        case STEPPER42_MOTION_IDLE:
        default:
            finish_motion_from_irq(STEPPER42_STATUS_PORT_ERROR);
            return;
    }

    status = map_port_status(
        bsp_port_stepper42_update_period(next_period_us));
    if (status != STEPPER42_STATUS_OK) {
        finish_motion_from_irq(status);
        return;
    }
    g_stepper42.current_period_us = next_period_us;
}

bool Stepper42_GetState(Stepper42State *state)
{
    if (state == NULL) {
        return false;
    }
    state->initialized = g_stepper42.initialized;
    state->enabled = g_stepper42.enabled;
    state->moving = g_stepper42.moving;
    state->direction = g_stepper42.direction;
    state->position = g_stepper42.position;
    state->interval_us = g_stepper42.interval_us;
    state->last_status = g_stepper42.last_status;
    return true;
}

Stepper42Status Stepper42_GetLastStatus(void)
{
    return g_stepper42.last_status;
}

void Stepper_Init(void) { (void)Stepper42_Init(); }
void Stepper_Enable(void) { (void)Stepper42_SetEnabled(true); }
void Stepper_Disable(void) { (void)Stepper42_SetEnabled(false); }

void Stepper_SetDirection(uint8_t direction)
{
    (void)Stepper42_SetDirection((direction == 0U) ?
        STEPPER42_DIRECTION_FORWARD : STEPPER42_DIRECTION_REVERSE);
}

void Stepper_ToggleDirection(void)
{
    (void)Stepper42_SetDirection(
        (g_stepper42.direction == STEPPER42_DIRECTION_FORWARD) ?
            STEPPER42_DIRECTION_REVERSE : STEPPER42_DIRECTION_FORWARD);
}

void Stepper_SetSpeed(uint32_t speed_us)
{
    if (speed_us < STEPPER42_MIN_INTERVAL_US) {
        speed_us = STEPPER42_MIN_INTERVAL_US;
    } else if (speed_us > STEPPER42_MAX_INTERVAL_US) {
        speed_us = STEPPER42_MAX_INTERVAL_US;
    }
    (void)Stepper42_SetIntervalUs(speed_us);
}

void Stepper_MoveSteps(int32_t steps) { (void)Stepper42_MoveSteps(steps); }
void Stepper_MoveStepsAccel(int32_t steps)
{
    (void)Stepper42_MoveStepsAccel(steps);
}
void Stepper_RunTime(uint32_t time_ms) { (void)Stepper42_RunForMs(time_ms); }
void Stepper_RunTimeAccel(uint32_t time_ms)
{
    (void)Stepper42_RunForMsAccel(time_ms);
}
void Stepper_SetPosition(int32_t position)
{
    (void)Stepper42_SetPosition(position);
}
int32_t Stepper_GetPosition(void) { return g_stepper42.position; }
void Stepper_MoveTo(int32_t position) { (void)Stepper42_MoveTo(position); }
void Stepper_Stop(void) { Stepper42_RequestStop(); }
uint8_t Stepper_IsMoving(void) { return g_stepper42.moving ? 1U : 0U; }
void Stepper_Pin_Init(void) { Stepper_Init(); }

void moter_run(int32_t speed, uint32_t pulse_count)
{
    uint32_t half_period_us;
    uint32_t period_us;
    Stepper42Direction direction;
    Stepper42Status status;

    if (speed == INT32_MIN) {
        (void)set_status(STEPPER42_STATUS_INVALID_ARGUMENT);
        return;
    }

    direction = (speed < 0) ? STEPPER42_DIRECTION_REVERSE :
                              STEPPER42_DIRECTION_FORWARD;
    half_period_us = (speed < 0) ? (uint32_t)(-speed) : (uint32_t)speed;
    if (half_period_us < STEPPER42_MIN_INTERVAL_US) {
        half_period_us = STEPPER42_MIN_INTERVAL_US;
    } else if (half_period_us > STEPPER42_MAX_INTERVAL_US) {
        half_period_us = STEPPER42_MAX_INTERVAL_US;
    }

    period_us = half_period_us * 2U;
    status = start_fixed(direction, pulse_count, period_us);
    if (status == STEPPER42_STATUS_OK) {
        (void)wait_for_motion();
    }
}

void moter_on(void) { Stepper_Enable(); }
void moter_off(void) { Stepper_Disable(); }
