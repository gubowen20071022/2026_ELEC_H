#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "BSP/Portable/OpenLoopLineTracker/open_loop_line_tracker.h"
#include "BSP/Portable/OpenLoopLineTracker/open_loop_line_tracker_config.h"

static const uint16_t g_white[OPEN_LOOP_LINE_SENSOR_COUNT] = {
    0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
};

static int16_t clamp_forward(int32_t command)
{
    if (command < OPEN_LOOP_LINE_MIN_FORWARD_PERMILLE) {
        return OPEN_LOOP_LINE_MIN_FORWARD_PERMILLE;
    }
    if (command > OPEN_LOOP_LINE_MAX_FORWARD_PERMILLE) {
        return OPEN_LOOP_LINE_MAX_FORWARD_PERMILLE;
    }
    return (int16_t)command;
}

static void test_center_intersection_and_null_input(void)
{
    static const uint16_t center[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 1U, 1U, 0U, 0U, 0U
    };
    static const uint16_t all_black[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U
    };
    OpenLoopLineOutput output;

    OpenLoopLineTracker_Init();
    OpenLoopLineTracker_Update(center, &output);
    assert(output.state == OPEN_LOOP_LINE_TRACKING);
    assert(output.sensor_mask == 0x18U);
    assert(output.black_count == 2U);
    assert(output.line_error == 0);
    assert(output.left_command_permille ==
           OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);
    assert(output.right_command_permille ==
           OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);

    OpenLoopLineTracker_Update(all_black, &output);
    assert(output.state == OPEN_LOOP_LINE_INTERSECTION);
    assert(output.sensor_mask == 0xFFU);
    assert(output.left_command_permille ==
           OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);
    assert(output.right_command_permille ==
           OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);

    OpenLoopLineTracker_Update(NULL, &output);
    assert(output.state == OPEN_LOOP_LINE_STOPPED);
    assert(output.left_command_permille == 0);
    assert(output.right_command_permille == 0);
    OpenLoopLineTracker_Update(center, NULL);
}

static void test_old_weights_and_pd_response(void)
{
#if OPEN_LOOP_LINE_SENSOR_0_IS_LEFT
    static const uint16_t far_left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
    static const uint16_t far_right[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U
    };
#else
    static const uint16_t far_left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U
    };
    static const uint16_t far_right[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
#endif
    OpenLoopLineOutput output;

    OpenLoopLineTracker_Init();
    OpenLoopLineTracker_Update(far_left, &output);
    assert(output.line_error == -10);
    assert(output.left_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE -
        10 * OPEN_LOOP_LINE_KP_PERMILLE -
        10 * OPEN_LOOP_LINE_KD_PERMILLE));
    assert(output.right_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE +
        10 * OPEN_LOOP_LINE_KP_PERMILLE +
        10 * OPEN_LOOP_LINE_KD_PERMILLE));

    OpenLoopLineTracker_Update(far_left, &output);
    assert(output.left_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE -
        10 * OPEN_LOOP_LINE_KP_PERMILLE));
    assert(output.right_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE +
        10 * OPEN_LOOP_LINE_KP_PERMILLE));

    OpenLoopLineTracker_Update(far_right, &output);
    assert(output.line_error == 10);
    assert(output.left_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE +
        10 * OPEN_LOOP_LINE_KP_PERMILLE +
        20 * OPEN_LOOP_LINE_KD_PERMILLE));
    assert(output.right_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE -
        10 * OPEN_LOOP_LINE_KP_PERMILLE -
        20 * OPEN_LOOP_LINE_KD_PERMILLE));

    OpenLoopLineTracker_Init();
    OpenLoopLineTracker_Update(far_right, &output);
    assert(output.left_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE +
        10 * OPEN_LOOP_LINE_KP_PERMILLE +
        10 * OPEN_LOOP_LINE_KD_PERMILLE));
    assert(output.right_command_permille == clamp_forward(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE -
        10 * OPEN_LOOP_LINE_KP_PERMILLE -
        10 * OPEN_LOOP_LINE_KD_PERMILLE));
}

static void test_lost_line_search_stop_and_reacquire(void)
{
#if OPEN_LOOP_LINE_SENSOR_0_IS_LEFT
    static const uint16_t left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 1U, 0U, 0U, 0U, 0U, 0U, 0U
    };
#else
    static const uint16_t left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 0U, 0U, 0U, 1U, 0U
    };
#endif
    static const uint16_t center[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 1U, 1U, 0U, 0U, 0U
    };
    OpenLoopLineOutput output;
    uint16_t update;

    OpenLoopLineTracker_Init();
    OpenLoopLineTracker_Update(g_white, &output);
    assert(output.state == OPEN_LOOP_LINE_STOPPED);

    OpenLoopLineTracker_Update(left, &output);
    assert(output.line_error == -8);
    for (update = 0U; update < OPEN_LOOP_LINE_LOST_SEARCH_UPDATES; update++) {
        OpenLoopLineTracker_Update(g_white, &output);
        assert(output.state == OPEN_LOOP_LINE_SEARCHING);
        assert(output.left_command_permille ==
               OPEN_LOOP_LINE_LOST_INNER_PERMILLE);
        assert(output.right_command_permille ==
               OPEN_LOOP_LINE_LOST_OUTER_PERMILLE);
    }

    OpenLoopLineTracker_Update(g_white, &output);
    assert(output.state == OPEN_LOOP_LINE_STOPPED);
    assert(output.left_command_permille == 0);
    assert(output.right_command_permille == 0);

    OpenLoopLineTracker_Update(center, &output);
    assert(output.state == OPEN_LOOP_LINE_TRACKING);
    assert(output.line_error == 0);
    assert(output.left_command_permille > 0);
    assert(output.right_command_permille > 0);
}

int main(void)
{
    test_center_intersection_and_null_input();
    test_old_weights_and_pd_response();
    test_lost_line_search_stop_and_reacquire();
    return 0;
}
