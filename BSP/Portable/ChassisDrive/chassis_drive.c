#include "chassis_drive.h"

#include <stddef.h>

#include "chassis_drive_config.h"
#include "../DifferentialDrive/differential_drive.h"

#if CHASSIS_DRIVE_TURN_DIVISOR <= 0
#error "CHASSIS_DRIVE_TURN_DIVISOR must be positive."
#endif

static ChassisDriveStatus g_status;

static int16_t clamp_permille(int32_t command)
{
    if (command > DIFFERENTIAL_DRIVE_PERMILLE_MAX) {
        return DIFFERENTIAL_DRIVE_PERMILLE_MAX;
    }
    if (command < -DIFFERENTIAL_DRIVE_PERMILLE_MAX) {
        return -DIFFERENTIAL_DRIVE_PERMILLE_MAX;
    }
    return (int16_t)command;
}

static bool sync_drive_status(void)
{
    DifferentialDriveStatus drive_status;

    if (!DifferentialDrive_GetStatus(&drive_status)) {
        return false;
    }
    g_status.applied_left_permille = drive_status.applied_left_permille;
    g_status.applied_right_permille = drive_status.applied_right_permille;
    g_status.reversal_guard_active = drive_status.reversal_guard_active;
    return drive_status.state != DIFFERENTIAL_DRIVE_FAULT;
}

static void clear_request(void)
{
    g_status.requested_forward = 0;
    g_status.requested_turn = 0;
    g_status.requested_left_permille = 0;
    g_status.requested_right_permille = 0;
}

static void latch_fault(void)
{
    DifferentialDrive_Stop();
    (void)DifferentialDrive_SetArmed(false);
    clear_request();
    (void)sync_drive_status();
    g_status.state = CHASSIS_DRIVE_FAULT;
}

bool ChassisDrive_Init(void)
{
    DifferentialDrive_Init();
    g_status.state = CHASSIS_DRIVE_UNINITIALIZED;
    g_status.applied_left_permille = 0;
    g_status.applied_right_permille = 0;
    g_status.reversal_guard_active = false;
    g_status.rejected_commands = 0U;
    clear_request();

    if (!sync_drive_status()) {
        latch_fault();
        return false;
    }
    g_status.state = CHASSIS_DRIVE_DISARMED;
    return true;
}

bool ChassisDrive_SetArmed(bool armed)
{
    if ((g_status.state == CHASSIS_DRIVE_UNINITIALIZED) ||
        (g_status.state == CHASSIS_DRIVE_FAULT)) {
        g_status.rejected_commands++;
        return false;
    }
    if (!DifferentialDrive_SetArmed(armed) || !sync_drive_status()) {
        g_status.rejected_commands++;
        latch_fault();
        return false;
    }

    clear_request();
    g_status.state = armed ? CHASSIS_DRIVE_ARMED : CHASSIS_DRIVE_DISARMED;
    return true;
}

bool ChassisDrive_SetMotion(int16_t forward, int16_t turn)
{
    int32_t spin;
    int16_t left;
    int16_t right;

    if ((forward == 0) && (turn == 0)) {
        ChassisDrive_Stop();
        return g_status.state != CHASSIS_DRIVE_FAULT;
    }
    if (g_status.state != CHASSIS_DRIVE_ARMED) {
        g_status.rejected_commands++;
        if (g_status.state != CHASSIS_DRIVE_UNINITIALIZED) {
            latch_fault();
        }
        return false;
    }

    spin = ((int32_t)turn * CHASSIS_DRIVE_HALF_TRACK_COMMAND) /
           CHASSIS_DRIVE_TURN_DIVISOR;
    left = clamp_permille((int32_t)forward + spin);
    right = clamp_permille((int32_t)forward - spin);

    g_status.requested_forward = forward;
    g_status.requested_turn = turn;
    g_status.requested_left_permille = left;
    g_status.requested_right_permille = right;
    if (!DifferentialDrive_SetOpenLoopPermille(left, right) ||
        !sync_drive_status()) {
        g_status.rejected_commands++;
        latch_fault();
        return false;
    }
    return true;
}

void ChassisDrive_Stop(void)
{
    if (g_status.state == CHASSIS_DRIVE_UNINITIALIZED) {
        return;
    }
    DifferentialDrive_Stop();
    clear_request();
    if (!sync_drive_status()) {
        latch_fault();
    }
}

void ChassisDrive_Brake(void)
{
    if (g_status.state == CHASSIS_DRIVE_UNINITIALIZED) {
        return;
    }
    DifferentialDrive_Brake();
    clear_request();
    if (!sync_drive_status()) {
        latch_fault();
    }
}

bool ChassisDrive_GetStatus(ChassisDriveStatus *status)
{
    if (status == NULL) {
        return false;
    }
    if ((g_status.state != CHASSIS_DRIVE_UNINITIALIZED) &&
        (g_status.state != CHASSIS_DRIVE_FAULT) &&
        !sync_drive_status()) {
        latch_fault();
    }
    *status = g_status;
    return true;
}
