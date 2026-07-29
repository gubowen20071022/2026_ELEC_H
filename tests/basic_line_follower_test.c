#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "BSP/Portable/BasicLineFollower/basic_line_follower.h"
#include "BSP/Portable/OpenLoopLineTracker/open_loop_line_tracker_config.h"

static bool g_drive_armed;
static bool g_reject_drive_command;
static int16_t g_left_command;
static int16_t g_right_command;
static uint32_t g_stop_count;

void DifferentialDrive_Init(void)
{
    g_drive_armed = false;
    g_reject_drive_command = false;
    g_left_command = 0;
    g_right_command = 0;
    g_stop_count = 0U;
}

bool DifferentialDrive_SetArmed(bool armed)
{
    g_drive_armed = armed;
    if (!armed) {
        g_left_command = 0;
        g_right_command = 0;
    }
    return true;
}

bool DifferentialDrive_SetOpenLoopPermille(int16_t left_permille,
                                           int16_t right_permille)
{
    if (!g_drive_armed || g_reject_drive_command) {
        return false;
    }
    g_left_command = left_permille;
    g_right_command = right_permille;
    return true;
}

void DifferentialDrive_Stop(void)
{
    g_left_command = 0;
    g_right_command = 0;
    g_stop_count++;
}

static void test_boot_arm_update_and_stop(void)
{
    static const uint16_t center[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 1U, 1U, 0U, 0U, 0U
    };
    BasicLineFollowerStatus status;

    BasicLineFollower_Init();
    assert(BasicLineFollower_GetStatus(&status));
    assert(!status.armed);
    assert(status.state == BASIC_LINE_FOLLOWER_READY);

    BasicLineFollower_Update(center);
    assert(g_left_command == 0);
    assert(g_right_command == 0);

    assert(BasicLineFollower_SetRunning(true));
    BasicLineFollower_Update(center);
    assert(g_left_command == OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);
    assert(g_right_command == OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE);
    assert(BasicLineFollower_GetStatus(&status));
    assert(status.armed);
    assert(status.state == BASIC_LINE_FOLLOWER_TRACKING);
    assert(status.update_count == 1U);

    assert(BasicLineFollower_SetRunning(false));
    assert(!g_drive_armed);
    assert(g_left_command == 0);
    assert(g_right_command == 0);
    assert(BasicLineFollower_GetStatus(&status));
    assert(!status.armed);
    assert(status.state == BASIC_LINE_FOLLOWER_READY);
}

static void test_lost_stop_reacquire_and_fault(void)
{
#if OPEN_LOOP_LINE_SENSOR_0_IS_LEFT
    static const uint16_t left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
#else
    static const uint16_t left[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U
    };
#endif
    static const uint16_t white[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
    static const uint16_t center[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        0U, 0U, 0U, 1U, 1U, 0U, 0U, 0U
    };
    BasicLineFollowerStatus status;
    uint16_t update;

    BasicLineFollower_Init();
    assert(BasicLineFollower_SetRunning(true));
    BasicLineFollower_Update(left);
    for (update = 0U; update < OPEN_LOOP_LINE_LOST_SEARCH_UPDATES; update++) {
        BasicLineFollower_Update(white);
        assert(g_left_command == OPEN_LOOP_LINE_LOST_INNER_PERMILLE);
        assert(g_right_command == OPEN_LOOP_LINE_LOST_OUTER_PERMILLE);
    }
    BasicLineFollower_Update(white);
    assert(g_left_command == 0);
    assert(g_right_command == 0);
    assert(g_stop_count == 1U);
    assert(BasicLineFollower_GetStatus(&status));
    assert(status.armed);
    assert(status.state == BASIC_LINE_FOLLOWER_LOST);

    BasicLineFollower_Update(center);
    assert(g_left_command > 0);
    assert(g_right_command > 0);
    assert(BasicLineFollower_GetStatus(&status));
    assert(status.state == BASIC_LINE_FOLLOWER_TRACKING);

    g_reject_drive_command = true;
    BasicLineFollower_Update(center);
    assert(BasicLineFollower_GetStatus(&status));
    assert(!status.armed);
    assert(status.state == BASIC_LINE_FOLLOWER_FAULT);
    assert(status.drive_error_count == 1U);
    assert(!BasicLineFollower_GetStatus(NULL));
}

int main(void)
{
    test_boot_arm_update_and_stop();
    test_lost_stop_reacquire_and_fault();
    return 0;
}
