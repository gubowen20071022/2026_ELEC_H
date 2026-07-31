#ifndef ARC_LINE_TRACKER_H
#define ARC_LINE_TRACKER_H

#include <stdbool.h>
#include <stdint.h>

#define ARC_LINE_SENSOR_COUNT 8U

typedef struct {
    bool start_line_seen;
    bool finish_line_armed;
} ArcLineTracker;

void ArcLineTracker_Init(ArcLineTracker *tracker);
bool ArcLineTracker_IsStartFinishLine(
    const uint16_t sensors[ARC_LINE_SENSOR_COUNT]);
bool ArcLineTracker_Update(
    ArcLineTracker *tracker,
    const uint16_t sensors[ARC_LINE_SENSOR_COUNT]);

#endif
