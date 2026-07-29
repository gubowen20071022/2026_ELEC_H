#ifndef BASIC_LINE_FOLLOWER_H
#define BASIC_LINE_FOLLOWER_H

#include <stdbool.h>
#include <stdint.h>

#include "../OpenLoopLineTracker/open_loop_line_tracker.h"

typedef enum {
    BASIC_LINE_FOLLOWER_READY = 0,
    BASIC_LINE_FOLLOWER_TRACKING,
    BASIC_LINE_FOLLOWER_INTERSECTION,
    BASIC_LINE_FOLLOWER_SEARCHING,
    BASIC_LINE_FOLLOWER_LOST,
    BASIC_LINE_FOLLOWER_FAULT
} BasicLineFollowerState;

typedef struct {
    bool armed;
    BasicLineFollowerState state;
    OpenLoopLineOutput line_output;
    uint32_t update_count;
    uint32_t drive_error_count;
} BasicLineFollowerStatus;

void BasicLineFollower_Init(void);
bool BasicLineFollower_SetRunning(bool running);
void BasicLineFollower_Update(
    const uint16_t sensors[OPEN_LOOP_LINE_SENSOR_COUNT]);
bool BasicLineFollower_GetStatus(BasicLineFollowerStatus *status);

#endif
