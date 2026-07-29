#include "square_line_tracker.h"

#include <stddef.h>

#include "square_line_tracker_config.h"
#include "../PID/pid.h"

typedef enum {
    SQUARE_INTERNAL_TRACKING,
    SQUARE_INTERNAL_APPROACH_STRAIGHT,
    SQUARE_INTERNAL_TURNING,
    SQUARE_INTERNAL_FAULT
} SquareInternalState;

static SquareInternalState g_state;
static SquareLineResult g_fault_result;
static PID_t g_turn_pid;
static uint32_t g_last_update_ms;
static uint32_t g_approach_start_ms;
static uint32_t g_turn_start_ms;
static uint32_t g_last_yaw_timestamp_ms;
static int16_t g_approach_speed;
static uint8_t g_corner_confirm_count;
static bool g_corner_rearm_required;
static float g_current_yaw_deg;
static float g_target_yaw_deg;
static float g_yaw_error_deg;

static float square_wrap_deg(float angle_deg)
{
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    return angle_deg;
}

static float square_absf(float value)
{
    return (value < 0.0f) ? -value : value;
}

static int16_t square_to_i16(float value)
{
    return (int16_t)((value >= 0.0f) ? (value + 0.5f) : (value - 0.5f));
}

static int16_t square_nonnegative_speed(int16_t speed)
{
    return (speed > 0) ? speed : 0;
}

static void square_clear_command(SquareLineCommand *command)
{
    command->command_ready = false;
    command->forward_speed = 0;
    command->turn_speed = 0;
}

static void square_set_command(SquareLineCommand *command,
                               int16_t forward_speed, int16_t turn_speed)
{
    command->command_ready = true;
    command->forward_speed = forward_speed;
    command->turn_speed = turn_speed;
}

static uint8_t square_count_left_black(
    const uint16_t sensors[SQUARE_LINE_SENSOR_COUNT])
{
    uint8_t black_count = 0U;
    uint8_t index;

    for (index = 0U; index < SQUARE_CORNER_LEFT_SENSOR_COUNT; index++) {
        if (sensors[index] == 0U) {
            black_count++;
        }
    }
    return black_count;
}

static void square_enter_fault(SquareLineResult result,
                               SquareLineCommand *command)
{
    g_state = SQUARE_INTERNAL_FAULT;
    g_fault_result = result;
    PID_Reset(&g_turn_pid);
    square_set_command(command, 0, 0);
}

static SquareLineResult square_update_tracking(
    const uint16_t sensors[SQUARE_LINE_SENSOR_COUNT],
    uint32_t now_ms,
    int16_t requested_speed,
    SquareLineCommand *command,
    SquareLineEvent *event)
{
    uint8_t black_count;

    if (sensors == NULL) {
        square_enter_fault(SQUARE_LINE_LOST, command);
        return g_fault_result;
    }

    black_count = square_count_left_black(sensors);
    if (g_corner_rearm_required) {
        g_corner_confirm_count = 0U;
        if (black_count < SQUARE_CORNER_LEFT_BLACK_MIN) {
            g_corner_rearm_required = false;
        }
        return SQUARE_LINE_OK;
    }

    if (black_count < SQUARE_CORNER_LEFT_BLACK_MIN) {
        g_corner_confirm_count = 0U;
        return SQUARE_LINE_OK;
    }

    if (g_corner_confirm_count < SQUARE_CORNER_CONFIRM_COUNT) {
        g_corner_confirm_count++;
    }
    if (g_corner_confirm_count < SQUARE_CORNER_CONFIRM_COUNT) {
        return SQUARE_LINE_OK;
    }

    g_corner_confirm_count = 0U;
    g_approach_speed = square_nonnegative_speed(requested_speed);
    g_approach_start_ms = now_ms;
    g_state = SQUARE_INTERNAL_APPROACH_STRAIGHT;
    if (event != NULL) {
        event->corner_started = true;
    }
    square_set_command(command, g_approach_speed, 0);
    return SQUARE_LINE_OK;
}

static SquareLineResult square_begin_turn(uint32_t now_ms,
                                          float yaw_deg,
                                          uint32_t yaw_timestamp_ms,
                                          SquareLineCommand *command)
{
    float pid_output;

    g_state = SQUARE_INTERNAL_TURNING;
    g_turn_start_ms = now_ms;
    g_last_yaw_timestamp_ms = yaw_timestamp_ms;
    g_current_yaw_deg = square_wrap_deg(yaw_deg);
    g_target_yaw_deg = square_wrap_deg(
        g_current_yaw_deg + SQUARE_TURN_YAW_OFFSET_DEG);
    g_yaw_error_deg = square_wrap_deg(
        g_current_yaw_deg - g_target_yaw_deg);
    PID_Reset(&g_turn_pid);
    pid_output = PID_UpdateDt(&g_turn_pid, g_yaw_error_deg,
                              (float)SQUARE_YAW_CONTROL_PERIOD_MS / 1000.0f);
    square_set_command(command, 0, square_to_i16(
        pid_output * SQUARE_TURN_OUTPUT_SIGN));
    return SQUARE_LINE_OK;
}

static SquareLineResult square_update_approach(
    uint32_t now_ms,
    float yaw_deg,
    uint32_t yaw_timestamp_ms,
    SquareLineCommand *command)
{
    if ((uint32_t)(now_ms - g_approach_start_ms) <
        SQUARE_APPROACH_STRAIGHT_MS) {
        square_set_command(command, g_approach_speed, 0);
        return SQUARE_LINE_OK;
    }

    return square_begin_turn(now_ms, yaw_deg, yaw_timestamp_ms, command);
}

static SquareLineResult square_update_turning(
    uint32_t now_ms,
    float yaw_deg,
    uint32_t yaw_timestamp_ms,
    SquareLineCommand *command,
    SquareLineEvent *event)
{
    uint32_t elapsed_ms;
    float pid_output;

    g_current_yaw_deg = square_wrap_deg(yaw_deg);
    g_yaw_error_deg = square_wrap_deg(
        g_current_yaw_deg - g_target_yaw_deg);

    if (square_absf(g_yaw_error_deg) <
        SQUARE_TURN_COMPLETE_TOLERANCE_DEG) {
        g_state = SQUARE_INTERNAL_TRACKING;
        g_corner_rearm_required = true;
        g_corner_confirm_count = 0U;
        PID_Reset(&g_turn_pid);
        if (event != NULL) {
            event->corner_completed = true;
        }
        square_set_command(command, 0, 0);
        return SQUARE_LINE_OK;
    }

    if ((uint32_t)(now_ms - g_turn_start_ms) >= SQUARE_TURN_TIMEOUT_MS) {
        square_enter_fault(SQUARE_LINE_TURN_TIMEOUT, command);
        return g_fault_result;
    }

    elapsed_ms = (uint32_t)(yaw_timestamp_ms - g_last_yaw_timestamp_ms);
    if ((yaw_timestamp_ms == g_last_yaw_timestamp_ms) ||
        (elapsed_ms < SQUARE_YAW_CONTROL_PERIOD_MS)) {
        return SQUARE_LINE_OK;
    }

    g_last_yaw_timestamp_ms = yaw_timestamp_ms;
    pid_output = PID_UpdateDt(&g_turn_pid, g_yaw_error_deg,
                              (float)elapsed_ms / 1000.0f);
    square_set_command(command, 0, square_to_i16(
        pid_output * SQUARE_TURN_OUTPUT_SIGN));
    return SQUARE_LINE_OK;
}

void SquareLineTracker_Init(uint32_t now_ms)
{
    PID_Init(&g_turn_pid, SQUARE_TURN_KP, SQUARE_TURN_KI,
             SQUARE_TURN_KD);
    PID_SetOutputLimits(&g_turn_pid, -SQUARE_TURN_LIMIT,
                        SQUARE_TURN_LIMIT);
    PID_SetIntegralLimits(&g_turn_pid, -SQUARE_TURN_INTEGRAL_LIMIT,
                          SQUARE_TURN_INTEGRAL_LIMIT);

    g_state = SQUARE_INTERNAL_TRACKING;
    g_fault_result = SQUARE_LINE_OK;
    g_last_update_ms = now_ms - SQUARE_CONTROL_PERIOD_MS;
    g_approach_start_ms = now_ms;
    g_turn_start_ms = now_ms;
    g_last_yaw_timestamp_ms = 0U;
    g_approach_speed = 0;
    g_corner_confirm_count = 0U;
    g_corner_rearm_required = false;
    g_current_yaw_deg = 0.0f;
    g_target_yaw_deg = 0.0f;
    g_yaw_error_deg = 0.0f;
}

SquareLineResult SquareLineTracker_Update(
    const uint16_t sensors[SQUARE_LINE_SENSOR_COUNT],
    uint32_t now_ms,
    int16_t requested_speed,
    float yaw_deg,
    uint32_t yaw_timestamp_ms,
    SquareLineCommand *command,
    SquareLineEvent *event)
{
    if (command == NULL) {
        return SQUARE_LINE_LOST;
    }
    square_clear_command(command);
    if (event != NULL) {
        event->corner_started = false;
        event->corner_completed = false;
    }

    if ((uint32_t)(now_ms - g_last_update_ms) <
        SQUARE_CONTROL_PERIOD_MS) {
        return (g_state == SQUARE_INTERNAL_FAULT) ?
               g_fault_result : SQUARE_LINE_OK;
    }
    g_last_update_ms = now_ms;

    if (g_state == SQUARE_INTERNAL_FAULT) {
        square_set_command(command, 0, 0);
        return g_fault_result;
    }
    if (g_state == SQUARE_INTERNAL_APPROACH_STRAIGHT) {
        return square_update_approach(now_ms, yaw_deg, yaw_timestamp_ms,
                                      command);
    }
    if (g_state == SQUARE_INTERNAL_TURNING) {
        return square_update_turning(now_ms, yaw_deg, yaw_timestamp_ms,
                                     command, event);
    }
    return square_update_tracking(sensors, now_ms, requested_speed,
                                  command, event);
}

SquareLineState SquareLineTracker_GetState(void)
{
    switch (g_state) {
        case SQUARE_INTERNAL_TRACKING:
            return SQUARE_LINE_STATE_TRACKING;
        case SQUARE_INTERNAL_APPROACH_STRAIGHT:
            return SQUARE_LINE_STATE_APPROACH_STRAIGHT;
        case SQUARE_INTERNAL_TURNING:
            return SQUARE_LINE_STATE_TURNING;
        default:
            return SQUARE_LINE_STATE_FAULT;
    }
}

float SquareLineTracker_GetTargetYaw(void)
{
    return g_target_yaw_deg;
}

float SquareLineTracker_GetYawError(void)
{
    return g_yaw_error_deg;
}
