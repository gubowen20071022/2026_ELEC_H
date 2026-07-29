#ifndef SQUARE_LINE_TRACKER_H
#define SQUARE_LINE_TRACKER_H

#include <stdbool.h>
#include <stdint.h>

#define SQUARE_LINE_SENSOR_COUNT 8U

typedef enum {
    SQUARE_LINE_OK,
    SQUARE_LINE_LOST,
    SQUARE_LINE_TURN_TIMEOUT
} SquareLineResult;

typedef struct {
    bool command_ready;
    int16_t forward_speed;
    int16_t turn_speed;
} SquareLineCommand;

typedef struct {
    bool corner_started;
    bool corner_completed;
} SquareLineEvent;

typedef enum {
    SQUARE_LINE_STATE_TRACKING,
    SQUARE_LINE_STATE_APPROACH_STRAIGHT,
    SQUARE_LINE_STATE_TURNING,
    SQUARE_LINE_STATE_FAULT
} SquareLineState;

void SquareLineTracker_Init(uint32_t now_ms);

SquareLineResult SquareLineTracker_Update(
    const uint16_t sensors[SQUARE_LINE_SENSOR_COUNT],
    uint32_t now_ms,
    int16_t requested_speed,
    float yaw_deg,
    uint32_t yaw_timestamp_ms,
    SquareLineCommand *command,
    SquareLineEvent *event);

SquareLineState SquareLineTracker_GetState(void);
float SquareLineTracker_GetTargetYaw(void);
float SquareLineTracker_GetYawError(void);

#endif
