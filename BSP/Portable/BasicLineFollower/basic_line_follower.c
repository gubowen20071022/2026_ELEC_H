#include "basic_line_follower.h"

#include <stddef.h>

#include "../DifferentialDrive/differential_drive.h"

static BasicLineFollowerStatus g_status;

static void clear_line_output(void)
{
    g_status.line_output.left_command_permille = 0;
    g_status.line_output.right_command_permille = 0;
    g_status.line_output.line_error = 0;
    g_status.line_output.black_count = 0U;
    g_status.line_output.sensor_mask = 0U;
    g_status.line_output.state = OPEN_LOOP_LINE_STOPPED;
}

static void set_fault(void)
{
    DifferentialDrive_Stop();
    (void)DifferentialDrive_SetArmed(false);
    g_status.armed = false;
    g_status.state = BASIC_LINE_FOLLOWER_FAULT;
    g_status.drive_error_count++;
}

void BasicLineFollower_Init(void)
{
    DifferentialDrive_Init();
    OpenLoopLineTracker_Init();
    g_status.armed = false;
    g_status.state = BASIC_LINE_FOLLOWER_READY;
    g_status.update_count = 0U;
    g_status.drive_error_count = 0U;
    clear_line_output();
}

bool BasicLineFollower_SetRunning(bool running)
{
    if (!running) {
        if (!DifferentialDrive_SetArmed(false)) {
            set_fault();
            return false;
        }
        OpenLoopLineTracker_Init();
        clear_line_output();
        g_status.armed = false;
        g_status.state = BASIC_LINE_FOLLOWER_READY;
        return true;
    }

    OpenLoopLineTracker_Init();
    clear_line_output();
    if (!DifferentialDrive_SetArmed(true)) {
        set_fault();
        return false;
    }
    g_status.armed = true;
    g_status.state = BASIC_LINE_FOLLOWER_TRACKING;
    return true;
}

void BasicLineFollower_Update(
    const uint16_t sensors[OPEN_LOOP_LINE_SENSOR_COUNT])
{
    if (!g_status.armed) {
        return;
    }

    OpenLoopLineTracker_Update(sensors, &g_status.line_output);
    g_status.update_count++;

    switch (g_status.line_output.state) {
        case OPEN_LOOP_LINE_TRACKING:
            g_status.state = BASIC_LINE_FOLLOWER_TRACKING;
            break;
        case OPEN_LOOP_LINE_INTERSECTION:
            g_status.state = BASIC_LINE_FOLLOWER_INTERSECTION;
            break;
        case OPEN_LOOP_LINE_SEARCHING:
            g_status.state = BASIC_LINE_FOLLOWER_SEARCHING;
            break;
        case OPEN_LOOP_LINE_STOPPED:
        default:
            DifferentialDrive_Stop();
            g_status.state = BASIC_LINE_FOLLOWER_LOST;
            return;
    }

    if (!DifferentialDrive_SetOpenLoopPermille(
            g_status.line_output.left_command_permille,
            g_status.line_output.right_command_permille)) {
        set_fault();
    }
}

bool BasicLineFollower_GetStatus(BasicLineFollowerStatus *status)
{
    if (status == NULL) {
        return false;
    }
    *status = g_status;
    return true;
}
