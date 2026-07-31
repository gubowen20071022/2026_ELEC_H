#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Portable/ChassisDrive/chassis_drive.h"
#include "BSP/Portable/DifferentialDrive/differential_drive.h"

static DifferentialDriveStatus g_drive_status;
static bool g_reject_arm;
static bool g_reject_motion;
static uint32_t g_stop_count;
static uint32_t g_brake_count;

void DifferentialDrive_Init(void)
{
    g_drive_status.state = DIFFERENTIAL_DRIVE_DISARMED;
    g_drive_status.requested_left_permille = 0;
    g_drive_status.requested_right_permille = 0;
    g_drive_status.applied_left_permille = 0;
    g_drive_status.applied_right_permille = 0;
    g_drive_status.reversal_guard_active = false;
    g_drive_status.rejected_commands = 0U;
    g_reject_arm = false;
    g_reject_motion = false;
    g_stop_count = 0U;
    g_brake_count = 0U;
}

bool DifferentialDrive_SetArmed(bool armed)
{
    if (g_reject_arm) {
        g_drive_status.state = DIFFERENTIAL_DRIVE_FAULT;
        return false;
    }
    g_drive_status.state = armed ? DIFFERENTIAL_DRIVE_ARMED
                                 : DIFFERENTIAL_DRIVE_DISARMED;
    g_drive_status.applied_left_permille = 0;
    g_drive_status.applied_right_permille = 0;
    return true;
}

bool DifferentialDrive_SetOpenLoopPermille(int16_t left_permille,
                                           int16_t right_permille)
{
    if (g_reject_motion ||
        (g_drive_status.state != DIFFERENTIAL_DRIVE_ARMED)) {
        return false;
    }
    g_drive_status.requested_left_permille = left_permille;
    g_drive_status.requested_right_permille = right_permille;
    g_drive_status.applied_left_permille = left_permille;
    g_drive_status.applied_right_permille = right_permille;
    return true;
}

void DifferentialDrive_Stop(void)
{
    g_drive_status.requested_left_permille = 0;
    g_drive_status.requested_right_permille = 0;
    g_drive_status.applied_left_permille = 0;
    g_drive_status.applied_right_permille = 0;
    g_stop_count++;
}

void DifferentialDrive_Brake(void)
{
    g_drive_status.requested_left_permille = 0;
    g_drive_status.requested_right_permille = 0;
    g_drive_status.applied_left_permille = 0;
    g_drive_status.applied_right_permille = 0;
    g_brake_count++;
}

bool DifferentialDrive_GetStatus(DifferentialDriveStatus *status)
{
    if (status == NULL) {
        return false;
    }
    *status = g_drive_status;
    return true;
}

static void test_lifecycle_and_mixing(void)
{
    ChassisDriveStatus status;

    assert(ChassisDrive_Init());
    assert(ChassisDrive_GetStatus(&status));
    assert(status.state == CHASSIS_DRIVE_DISARMED);
    assert(ChassisDrive_SetMotion(0, 0));
    assert(g_stop_count == 1U);

    assert(ChassisDrive_SetArmed(true));
    assert(ChassisDrive_SetMotion(300, 0));
    assert(g_drive_status.requested_left_permille == 300);
    assert(g_drive_status.requested_right_permille == 300);

    assert(ChassisDrive_SetMotion(300, 800));
    assert(g_drive_status.requested_left_permille == 450);
    assert(g_drive_status.requested_right_permille == 150);

    assert(ChassisDrive_SetMotion(0, -2200));
    assert(g_drive_status.requested_left_permille == -413);
    assert(g_drive_status.requested_right_permille == 413);

    assert(ChassisDrive_SetMotion(900, 2200));
    assert(g_drive_status.requested_left_permille == 1000);
    assert(g_drive_status.requested_right_permille == 487);
    assert(ChassisDrive_GetStatus(&status));
    assert(status.requested_forward == 900);
    assert(status.requested_turn == 2200);
    assert(status.requested_left_permille == 1000);
    assert(status.requested_right_permille == 487);
    assert(!ChassisDrive_GetStatus(NULL));

    ChassisDrive_Brake();
    assert(g_brake_count == 1U);

    assert(ChassisDrive_SetArmed(false));
    assert(ChassisDrive_GetStatus(&status));
    assert(status.state == CHASSIS_DRIVE_DISARMED);
}

static void test_fault_latching(void)
{
    ChassisDriveStatus status;

    assert(ChassisDrive_Init());
    assert(ChassisDrive_SetArmed(true));
    g_reject_motion = true;
    assert(!ChassisDrive_SetMotion(300, 0));
    assert(ChassisDrive_GetStatus(&status));
    assert(status.state == CHASSIS_DRIVE_FAULT);
    assert(status.rejected_commands == 1U);
    assert(g_drive_status.state == DIFFERENTIAL_DRIVE_DISARMED);
    assert(!ChassisDrive_SetMotion(300, 0));
    assert(!ChassisDrive_SetArmed(true));

    assert(ChassisDrive_Init());
    assert(ChassisDrive_SetArmed(true));
    g_reject_arm = true;
    assert(!ChassisDrive_SetArmed(false));
    assert(ChassisDrive_GetStatus(&status));
    assert(status.state == CHASSIS_DRIVE_FAULT);
}

int main(void)
{
    test_lifecycle_and_mixing();
    test_fault_latching();
    puts("chassis_drive_test: PASS");
    return 0;
}
