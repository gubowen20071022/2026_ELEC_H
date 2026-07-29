#ifndef OPEN_LOOP_LINE_TRACKER_H
#define OPEN_LOOP_LINE_TRACKER_H

#include <stdint.h>

#define OPEN_LOOP_LINE_SENSOR_COUNT 8U

typedef enum {
    OPEN_LOOP_LINE_TRACKING = 0,
    OPEN_LOOP_LINE_INTERSECTION,
    OPEN_LOOP_LINE_SEARCHING,
    OPEN_LOOP_LINE_STOPPED
} OpenLoopLineState;

typedef struct {
    int16_t left_command_permille;
    int16_t right_command_permille;
    int8_t line_error;
    uint8_t black_count;
    uint8_t sensor_mask;
    OpenLoopLineState state;
} OpenLoopLineOutput;

void OpenLoopLineTracker_Init(void);
void OpenLoopLineTracker_Update(
    const uint16_t sensors[OPEN_LOOP_LINE_SENSOR_COUNT],
    OpenLoopLineOutput *output);

#endif
