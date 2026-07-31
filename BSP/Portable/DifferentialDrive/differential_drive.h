#ifndef DIFFERENTIAL_DRIVE_H
#define DIFFERENTIAL_DRIVE_H

#include <stdbool.h>
#include <stdint.h>

#define DIFFERENTIAL_DRIVE_PERMILLE_MAX 1000

typedef enum {
    DIFFERENTIAL_DRIVE_DISARMED = 0,
    DIFFERENTIAL_DRIVE_ARMED,
    DIFFERENTIAL_DRIVE_FAULT
} DifferentialDriveState;

typedef struct {
    DifferentialDriveState state;
    int16_t requested_left_permille;
    int16_t requested_right_permille;
    int16_t applied_left_permille;
    int16_t applied_right_permille;
    bool reversal_guard_active;
    uint32_t rejected_commands;
} DifferentialDriveStatus;

void DifferentialDrive_Init(void);
bool DifferentialDrive_SetArmed(bool armed);
bool DifferentialDrive_SetOpenLoopPermille(int16_t left_permille,
                                           int16_t right_permille);
void DifferentialDrive_Stop(void);
void DifferentialDrive_Brake(void);
bool DifferentialDrive_GetStatus(DifferentialDriveStatus *status);

#endif
