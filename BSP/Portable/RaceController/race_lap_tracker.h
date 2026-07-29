#ifndef RACE_LAP_TRACKER_H
#define RACE_LAP_TRACKER_H

#include <stdbool.h>

typedef enum {
    RACE_LAP_DIRECTION_UNKNOWN = 0,
    RACE_LAP_DIRECTION_CLOCKWISE = -1,
    RACE_LAP_DIRECTION_COUNTERCLOCKWISE = 1
} RaceLapDirection;

typedef struct {
    float minimum_turn_deg;
    float maximum_turn_deg;
    float heading_tolerance_deg;
} RaceLapTrackerConfig;

typedef struct {
    bool initialized;
    float previous_raw_yaw_deg;
    float signed_turn_deg;
    RaceLapTrackerConfig config;
} RaceLapTracker;

typedef struct {
    float signed_turn_deg;
    float heading_error_deg;
    RaceLapDirection direction;
} RaceLapEvent;

bool RaceLapTracker_Init(RaceLapTracker *tracker,
                         const RaceLapTrackerConfig *config);
void RaceLapTracker_ResetOrigin(RaceLapTracker *tracker);
bool RaceLapTracker_Update(RaceLapTracker *tracker, float raw_yaw_deg,
                           RaceLapEvent *event);

float RaceLapTracker_GetSignedTurn(const RaceLapTracker *tracker);
float RaceLapTracker_GetRelativeHeading(const RaceLapTracker *tracker);

#endif
