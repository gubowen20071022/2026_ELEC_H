#include <assert.h>
#include <math.h>
#include <stdint.h>

#include "BSP/Portable/LineTracker/square_line_tracker.h"
#include "BSP/Portable/LineTracker/square_line_tracker_config.h"

static const uint16_t g_line_sensors[SQUARE_LINE_SENSOR_COUNT] = {
    1U, 1U, 1U, 0U, 1U, 1U, 1U, 1U
};

static const uint16_t g_corner_sensors[SQUARE_LINE_SENSOR_COUNT] = {
    0U, 0U, 0U, 0U, 1U, 1U, 1U, 1U
};

static const uint16_t g_five_left_black[SQUARE_LINE_SENSOR_COUNT] = {
    0U, 0U, 0U, 0U, 0U, 1U, 1U, 1U
};

static const uint16_t g_three_left_three_right[SQUARE_LINE_SENSOR_COUNT] = {
    0U, 0U, 0U, 1U, 1U, 0U, 0U, 0U
};

static const uint16_t g_right_only_sensors[SQUARE_LINE_SENSOR_COUNT] = {
    1U, 1U, 1U, 1U, 1U, 0U, 0U, 0U
};

static const uint16_t g_turning_sensor_noise[SQUARE_LINE_SENSOR_COUNT] = {
    0U, 1U, 0U, 1U, 0U, 1U, 0U, 1U
};

static void expect_no_command(const SquareLineCommand *command)
{
    assert(!command->command_ready);
    assert(command->forward_speed == 0);
    assert(command->turn_speed == 0);
}

static void start_corner_at(uint32_t first_ms, int16_t speed,
                            SquareLineCommand *command,
                            SquareLineEvent *event)
{
    assert(SquareLineTracker_Update(
        g_corner_sensors, first_ms, speed, 0.0f, first_ms,
        command, event) == SQUARE_LINE_OK);
    expect_no_command(command);
    assert(!event->corner_started);

    assert(SquareLineTracker_Update(
        g_corner_sensors, first_ms + SQUARE_CONTROL_PERIOD_MS, speed, 0.0f,
        first_ms + SQUARE_CONTROL_PERIOD_MS,
        command, event) == SQUARE_LINE_OK);
    assert(command->command_ready);
    assert(command->forward_speed == speed);
    assert(command->turn_speed == 0);
    assert(event->corner_started);
    assert(SquareLineTracker_GetState() ==
           SQUARE_LINE_STATE_APPROACH_STRAIGHT);
}

static void test_left_threshold_and_confirmation(void)
{
    SquareLineCommand command;
    SquareLineEvent event;

    SquareLineTracker_Init(0U);

    /* Right-side black sensors do not contribute to corner detection. */
    assert(SquareLineTracker_Update(
        g_right_only_sensors, 0U, 500, 0.0f, 0U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);

    /* Six black sensors still do not trigger when only three are on the left. */
    assert(SquareLineTracker_Update(
        g_three_left_three_right, 5U, 500, 0.0f, 5U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);

    /* One qualifying sample is insufficient, and a non-qualifying sample resets it. */
    assert(SquareLineTracker_Update(
        g_corner_sensors, 10U, 500, 0.0f, 10U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);
    assert(SquareLineTracker_Update(
        g_three_left_three_right, 15U, 500, 0.0f, 15U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);

    start_corner_at(20U, 500, &command, &event);

    /* Five left-side black sensors also satisfy the same threshold. */
    SquareLineTracker_Init(100U);
    assert(SquareLineTracker_Update(
        g_five_left_black, 100U, 500, 0.0f, 100U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);
    assert(SquareLineTracker_Update(
        g_five_left_black, 105U, 500, 0.0f, 105U,
        &command, &event) == SQUARE_LINE_OK);
    assert(command.command_ready);
    assert(event.corner_started);
}

static void test_corner_sequence_and_rearm(void)
{
    SquareLineCommand command;
    SquareLineEvent event;
    uint32_t approach_started_ms;
    uint32_t turn_started_ms;

    SquareLineTracker_Init(100U);
    assert(SquareLineTracker_Update(
        g_line_sensors, 100U, 600, 170.0f, 100U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);

    start_corner_at(105U, 600, &command, &event);
    approach_started_ms = 105U + SQUARE_CONTROL_PERIOD_MS;
    turn_started_ms = approach_started_ms + SQUARE_APPROACH_STRAIGHT_MS;

    assert(SquareLineTracker_Update(
        g_turning_sensor_noise, approach_started_ms + 15U, 700, 170.0f,
        approach_started_ms + 15U,
        &command, &event) == SQUARE_LINE_OK);
    assert(command.command_ready);
    assert(command.forward_speed == 600);
    assert(command.turn_speed == 0);

    assert(SquareLineTracker_Update(
        g_five_left_black, approach_started_ms + 19U, 700, 170.0f,
        approach_started_ms + 19U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);
    assert(SquareLineTracker_GetState() ==
           SQUARE_LINE_STATE_APPROACH_STRAIGHT);

    assert(SquareLineTracker_Update(
        g_turning_sensor_noise, turn_started_ms, 700, 170.0f,
        turn_started_ms,
        &command, &event) == SQUARE_LINE_OK);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed == -2200);
    assert(SquareLineTracker_GetState() == SQUARE_LINE_STATE_TURNING);
    assert(fabsf(SquareLineTracker_GetTargetYaw() - (-100.0f)) < 0.01f);
    assert(fabsf(SquareLineTracker_GetYawError() - (-90.0f)) < 0.01f);

    /* Live grayscale changes are present but cannot override the MPU command. */
    assert(SquareLineTracker_Update(
        g_five_left_black, turn_started_ms + 10U, 700, -110.0f,
        turn_started_ms + 10U,
        &command, &event) == SQUARE_LINE_OK);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed <= 2200);
    assert(command.turn_speed >= -2200);
    assert(!event.corner_completed);
    assert(fabsf(SquareLineTracker_GetYawError() - (-10.0f)) < 0.01f);

    /* Exactly 10 degrees keeps MPU control; strictly below 10 completes. */
    assert(SquareLineTracker_Update(
        g_turning_sensor_noise, turn_started_ms + 15U, 700, -109.9f,
        turn_started_ms + 15U,
        &command, &event) == SQUARE_LINE_OK);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed == 0);
    assert(event.corner_completed);
    assert(SquareLineTracker_GetState() == SQUARE_LINE_STATE_TRACKING);

    /* A still-wide corner cannot immediately retrigger the state machine. */
    assert(SquareLineTracker_Update(
        g_corner_sensors, turn_started_ms + 20U, 600, -105.0f,
        turn_started_ms + 20U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);
    assert(!event.corner_started);
    assert(SquareLineTracker_Update(
        g_corner_sensors, turn_started_ms + 25U, 600, -105.0f,
        turn_started_ms + 25U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);

    /* Leaving the wide black area rearms the next two-sample detection. */
    assert(SquareLineTracker_Update(
        g_line_sensors, turn_started_ms + 30U, 600, -105.0f,
        turn_started_ms + 30U,
        &command, &event) == SQUARE_LINE_OK);
    expect_no_command(&command);
    start_corner_at(turn_started_ms + 35U, 600, &command, &event);
}

static void test_turn_timeout(void)
{
    SquareLineCommand command;
    SquareLineEvent event;
    uint32_t turn_started_ms;

    SquareLineTracker_Init(0U);
    start_corner_at(0U, 500, &command, &event);
    turn_started_ms = SQUARE_CONTROL_PERIOD_MS +
                      SQUARE_APPROACH_STRAIGHT_MS;
    assert(SquareLineTracker_Update(
        g_turning_sensor_noise, turn_started_ms, 500, 0.0f,
        turn_started_ms,
        &command, &event) == SQUARE_LINE_OK);
    assert(SquareLineTracker_GetState() == SQUARE_LINE_STATE_TURNING);

    assert(SquareLineTracker_Update(
        g_five_left_black,
        turn_started_ms + SQUARE_TURN_TIMEOUT_MS - SQUARE_CONTROL_PERIOD_MS,
        500, 0.0f,
        turn_started_ms + SQUARE_TURN_TIMEOUT_MS - SQUARE_CONTROL_PERIOD_MS,
        &command, &event) == SQUARE_LINE_OK);
    assert(SquareLineTracker_Update(
        g_turning_sensor_noise, turn_started_ms + SQUARE_TURN_TIMEOUT_MS,
        500, 0.0f, turn_started_ms + SQUARE_TURN_TIMEOUT_MS,
        &command, &event) == SQUARE_LINE_TURN_TIMEOUT);
    assert(command.command_ready);
    assert(command.forward_speed == 0);
    assert(command.turn_speed == 0);
    assert(SquareLineTracker_GetState() == SQUARE_LINE_STATE_FAULT);
}

int main(void)
{
    test_left_threshold_and_confirmation();
    test_corner_sequence_and_rearm();
    test_turn_timeout();
    return 0;
}
