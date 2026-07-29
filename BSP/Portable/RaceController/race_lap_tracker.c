#include "race_lap_tracker.h"

#include <math.h>
#include <string.h>

static float race_lap_wrap_deg(float angle_deg)
{
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    return angle_deg;
}

static RaceLapDirection race_lap_direction(float signed_turn_deg)
{
    if (signed_turn_deg < 0.0f) {
        return RACE_LAP_DIRECTION_CLOCKWISE;
    }
    if (signed_turn_deg > 0.0f) {
        return RACE_LAP_DIRECTION_COUNTERCLOCKWISE;
    }
    return RACE_LAP_DIRECTION_UNKNOWN;
}

bool RaceLapTracker_Init(RaceLapTracker *tracker,
                         const RaceLapTrackerConfig *config)
{
    if ((tracker == NULL) || (config == NULL) ||
        (config->minimum_turn_deg < 0.0f) ||
        (config->maximum_turn_deg < config->minimum_turn_deg) ||
        (config->heading_tolerance_deg < 0.0f)) {
        return false;
    }

    memset(tracker, 0, sizeof(*tracker));
    tracker->config = *config;
    return true;
}

void RaceLapTracker_ResetOrigin(RaceLapTracker *tracker)
{
    if (tracker != NULL) {
        tracker->signed_turn_deg = 0.0f;
    }
}

bool RaceLapTracker_Update(RaceLapTracker *tracker, float raw_yaw_deg,
                           RaceLapEvent *event)
{
    float absolute_turn;
    float heading_error;

    if (tracker == NULL) {
        return false;
    }

    if (!tracker->initialized) {
        tracker->previous_raw_yaw_deg = raw_yaw_deg;
        tracker->signed_turn_deg = 0.0f;
        tracker->initialized = true;
        if (event != NULL) {
            memset(event, 0, sizeof(*event));
        }
        return false;
    }

    tracker->signed_turn_deg += race_lap_wrap_deg(
        raw_yaw_deg - tracker->previous_raw_yaw_deg);
    tracker->previous_raw_yaw_deg = raw_yaw_deg;

    absolute_turn = fabsf(tracker->signed_turn_deg);
    heading_error = fabsf(race_lap_wrap_deg(tracker->signed_turn_deg));
    if (event != NULL) {
        event->signed_turn_deg = tracker->signed_turn_deg;
        event->heading_error_deg = heading_error;
        event->direction = race_lap_direction(tracker->signed_turn_deg);
    }

    return (absolute_turn >= tracker->config.minimum_turn_deg) &&
           (absolute_turn <= tracker->config.maximum_turn_deg) &&
           (heading_error <= tracker->config.heading_tolerance_deg);
}

float RaceLapTracker_GetSignedTurn(const RaceLapTracker *tracker)
{
    return (tracker != NULL) ? tracker->signed_turn_deg : 0.0f;
}

float RaceLapTracker_GetRelativeHeading(const RaceLapTracker *tracker)
{
    return (tracker != NULL) ?
           race_lap_wrap_deg(tracker->signed_turn_deg) : 0.0f;
}
