#ifndef HEADING_HOLD_H
#define HEADING_HOLD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HEADING_HOLD_STATUS_OK,
    HEADING_HOLD_STATUS_WAITING,
    HEADING_HOLD_STATUS_NOT_STARTED,
    HEADING_HOLD_STATUS_MPU_UNAVAILABLE,
    HEADING_HOLD_STATUS_MPU_STALE
} HeadingHoldStatus;

typedef struct {
    bool command_ready;
    int16_t forward_speed;
    int16_t turn_speed;
} HeadingHoldCommand;

void HeadingHold_Init(void);
HeadingHoldStatus HeadingHold_Start(void);
HeadingHoldStatus HeadingHold_Update(HeadingHoldCommand *command);
void HeadingHold_Reset(void);

float HeadingHold_GetCurrentYaw(void);
float HeadingHold_GetTargetYaw(void);
float HeadingHold_GetError(void);

#endif
