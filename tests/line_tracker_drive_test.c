#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Portable/LineTracker/app_irtracking.h"

static bool g_accept_command = true;
static int16_t g_forward_command;
static int16_t g_turn_command;

bool ChassisDrive_SetMotion(int16_t forward, int16_t turn)
{
    g_forward_command = forward;
    g_turn_command = turn;
    return g_accept_command;
}

int main(void)
{
    uint16_t center[8] = {1U, 1U, 1U, 0U, 0U, 1U, 1U, 1U};
    uint16_t left[8] = {0U, 1U, 1U, 1U, 1U, 1U, 1U, 1U};
    uint16_t white[8] = {1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U};
    uint16_t black[8] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

    LineWalking_Reset();
    assert(LineWalkingAtSpeed(center, 420));
    assert(g_debug_err == 0);
    assert(g_debug_pid_out == 0);
    assert(g_forward_command == 420);
    assert(g_turn_command == 0);

    assert(LineWalkingAtSpeed(left, 420));
    if (g_debug_err != -10) {
        fprintf(stderr,
                "logical 0 black sensor was not tracked: %d\n",
                g_debug_err);
        return 1;
    }
    if (g_debug_pid_out != -1600) {
        fprintf(stderr,
                "reference PID transient was changed: %d\n",
                g_debug_pid_out);
        return 1;
    }
    assert(g_forward_command == 420);
    assert(g_turn_command == g_debug_pid_out);

    assert(LineWalkingAtSpeed(white, 420));
    assert(g_debug_err == -10);
    assert(g_debug_pid_out == -1500);
    assert(g_turn_command == -1500);

    assert(LineWalkingAtSpeed(black, 420));
    assert(g_debug_err == 0);
    assert(g_debug_pid_out == 100);
    assert(g_turn_command == 100);

    g_accept_command = false;
    assert(!LineWalkingAtSpeed(center, 420));
    assert(g_forward_command == 420);
    assert(g_turn_command == 0);
    return 0;
}
