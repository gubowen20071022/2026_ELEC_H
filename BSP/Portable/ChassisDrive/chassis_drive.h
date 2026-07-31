#ifndef CHASSIS_DRIVE_H
#define CHASSIS_DRIVE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CHASSIS_DRIVE_UNINITIALIZED = 0,
    CHASSIS_DRIVE_DISARMED,
    CHASSIS_DRIVE_ARMED,
    CHASSIS_DRIVE_FAULT
} ChassisDriveState;

typedef struct {
    ChassisDriveState state;
    int16_t requested_forward;
    int16_t requested_turn;
    int16_t requested_left_permille;
    int16_t requested_right_permille;
    int16_t applied_left_permille;
    int16_t applied_right_permille;
    bool reversal_guard_active;
    uint32_t rejected_commands;
} ChassisDriveStatus;

bool ChassisDrive_Init(void);
bool ChassisDrive_SetArmed(bool armed);
bool ChassisDrive_SetMotion(int16_t forward, int16_t turn);
void ChassisDrive_Stop(void);
void ChassisDrive_Brake(void);
bool ChassisDrive_GetStatus(ChassisDriveStatus *status);

#endif
