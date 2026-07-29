#include "heading_hold.h"

#include <stddef.h>

#include "heading_hold_config.h"
#include "../Attitude/attitude.h"
#include "../PID/pid.h"
#include "../../Port/MSPM0/bsp_port_time.h"

static PID_t g_heading_pid;
static float g_current_yaw_deg;
static float g_target_yaw_deg;
static float g_error_deg;
static uint32_t g_last_control_timestamp_ms;
static bool g_started;
static bool g_first_command_pending;

static float heading_hold_wrap_deg(float angle_deg)
{
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    return angle_deg;
}

static float heading_hold_absf(float value)
{
    return (value < 0.0f) ? -value : value;
}

static int16_t heading_hold_to_i16(float value)
{
    return (int16_t)((value >= 0.0f) ? (value + 0.5f) : (value - 0.5f));
}

static void heading_hold_clear_command(HeadingHoldCommand *command)
{
    if (command != NULL) {
        command->command_ready = false;
        command->forward_speed = 0;
        command->turn_speed = 0;
    }
}

static void heading_hold_stop_command(HeadingHoldCommand *command)
{
    if (command != NULL) {
        command->command_ready = true;
        command->forward_speed = 0;
        command->turn_speed = 0;
    }
}

static HeadingHoldStatus heading_hold_get_sample(AttitudeSample *sample)
{
    uint32_t now_ms;

    if ((sample == NULL) || !Attitude_GetLatest(sample)) {
        return HEADING_HOLD_STATUS_MPU_UNAVAILABLE;
    }
    now_ms = bsp_port_time_ms();
    if ((uint32_t)(now_ms - sample->timestamp_ms) >
        HEADING_HOLD_MPU_STALE_MS) {
        return HEADING_HOLD_STATUS_MPU_STALE;
    }
    return HEADING_HOLD_STATUS_OK;
}

void HeadingHold_Init(void)
{
    PID_Init(&g_heading_pid, HEADING_HOLD_KP, HEADING_HOLD_KI,
             HEADING_HOLD_KD);
    PID_SetOutputLimits(&g_heading_pid, -HEADING_HOLD_TURN_LIMIT,
                        HEADING_HOLD_TURN_LIMIT);
    PID_SetIntegralLimits(&g_heading_pid, -HEADING_HOLD_INTEGRAL_LIMIT,
                          HEADING_HOLD_INTEGRAL_LIMIT);
    HeadingHold_Reset();
}

HeadingHoldStatus HeadingHold_Start(void)
{
    AttitudeSample sample;
    HeadingHoldStatus status = heading_hold_get_sample(&sample);

    if (status != HEADING_HOLD_STATUS_OK) {
        HeadingHold_Reset();
        return status;
    }

    PID_Reset(&g_heading_pid);
    g_current_yaw_deg = heading_hold_wrap_deg(sample.yaw_deg);
    g_target_yaw_deg = heading_hold_wrap_deg(
        g_current_yaw_deg + HEADING_HOLD_TARGET_OFFSET_DEG);
    g_error_deg = heading_hold_wrap_deg(
        g_current_yaw_deg - g_target_yaw_deg);
    g_last_control_timestamp_ms = sample.timestamp_ms;
    g_started = true;
    g_first_command_pending = true;
    return HEADING_HOLD_STATUS_OK;
}

HeadingHoldStatus HeadingHold_Update(HeadingHoldCommand *command)
{
    AttitudeSample sample;
    HeadingHoldStatus status;
    uint32_t elapsed_ms;
    float pid_output;

    heading_hold_clear_command(command);
    if (command == NULL) {
        return HEADING_HOLD_STATUS_NOT_STARTED;
    }
    if (!g_started) {
        return HEADING_HOLD_STATUS_NOT_STARTED;
    }

    status = heading_hold_get_sample(&sample);
    if (status != HEADING_HOLD_STATUS_OK) {
        heading_hold_stop_command(command);
        return status;
    }

    g_current_yaw_deg = heading_hold_wrap_deg(sample.yaw_deg);
    if (g_first_command_pending) {
        g_first_command_pending = false;
        g_last_control_timestamp_ms = sample.timestamp_ms;
        command->command_ready = true;
        command->forward_speed = HEADING_HOLD_FORWARD_SPEED;
        command->turn_speed = 0;
        return HEADING_HOLD_STATUS_OK;
    }

    elapsed_ms = (uint32_t)(sample.timestamp_ms -
                            g_last_control_timestamp_ms);
    if ((sample.timestamp_ms == g_last_control_timestamp_ms) ||
        (elapsed_ms < HEADING_HOLD_CONTROL_PERIOD_MS)) {
        return HEADING_HOLD_STATUS_WAITING;
    }
    g_last_control_timestamp_ms = sample.timestamp_ms;
    g_error_deg = heading_hold_wrap_deg(
        g_current_yaw_deg - g_target_yaw_deg);

    if (heading_hold_absf(g_error_deg) <= HEADING_HOLD_DEADBAND_DEG) {
        g_error_deg = 0.0f;
        PID_Reset(&g_heading_pid);
        pid_output = 0.0f;
    } else {
        pid_output = PID_UpdateDt(&g_heading_pid, g_error_deg,
                                  (float)elapsed_ms / 1000.0f);
    }

    command->command_ready = true;
    command->forward_speed = HEADING_HOLD_FORWARD_SPEED;
    command->turn_speed = heading_hold_to_i16(
        pid_output * HEADING_HOLD_OUTPUT_SIGN);
    return HEADING_HOLD_STATUS_OK;
}

void HeadingHold_Reset(void)
{
    PID_Reset(&g_heading_pid);
    g_current_yaw_deg = 0.0f;
    g_target_yaw_deg = 0.0f;
    g_error_deg = 0.0f;
    g_last_control_timestamp_ms = 0U;
    g_started = false;
    g_first_command_pending = false;
}

float HeadingHold_GetCurrentYaw(void)
{
    return g_current_yaw_deg;
}

float HeadingHold_GetTargetYaw(void)
{
    return g_target_yaw_deg;
}

float HeadingHold_GetError(void)
{
    return g_error_deg;
}
