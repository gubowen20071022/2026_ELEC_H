#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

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

    assert(LineWalking(center));
    assert(g_debug_err == 0);
    assert(g_debug_pid_out == 0);
    assert(g_forward_command == 300);
    assert(g_turn_command == 0);

    assert(LineWalking(left));
    assert(g_debug_err == -10);
    assert(g_debug_pid_out == -1600);
    assert(g_forward_command == 300);
    assert(g_turn_command == -1600);

    assert(LineWalking(white));
    assert(g_debug_err == -10);
    assert(g_debug_pid_out == -1500);
    assert(g_turn_command == -1500);

    assert(LineWalking(black));
    assert(g_debug_err == 0);
    assert(g_debug_pid_out == 100);
    assert(g_turn_command == 100);

    g_accept_command = false;
    assert(!LineWalking(center));
    assert(g_forward_command == 300);
    assert(g_turn_command == 0);
    return 0;
}
