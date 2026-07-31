#include "race_motion_profile.h"

#include <math.h>
#include <stddef.h>

static float clamp_max(float value, float maximum)
{
    if (value > maximum) {
        return maximum;
    }
    return value;
}

static float speed_from_distance(float distance_m)
{
    if (distance_m <= 0.0f) {
        return 0.0f;
    }
    return sqrtf(2.0f * RACE_MOTION_ACCELERATION_MPS2 * distance_m);
}

void RaceMotionProfile_Init(RaceMotionProfile *profile)
{
    if (profile != NULL) {
        profile->reserved = 0U;
    }
}

float RaceMotionProfile_TargetSpeed(RaceMotionProfile *profile,
                                    uint32_t motion_elapsed_ms,
                                    float distance_m)
{
    float target_speed_mps;
    float remaining_m;

    (void)profile;

    if ((motion_elapsed_ms >= RACE_MOTION_TOTAL_TIME_MS) ||
        (distance_m >= RACE_MOTION_TRACK_LENGTH_M)) {
        return 0.0f;
    }

    if (distance_m < RACE_MOTION_ACCEL_DISTANCE_M) {
        target_speed_mps = speed_from_distance(distance_m);
        if (target_speed_mps < RACE_MOTION_START_SPEED_MPS) {
            target_speed_mps = RACE_MOTION_START_SPEED_MPS;
        }
        return clamp_max(target_speed_mps,
                         RACE_MOTION_CRUISE_SPEED_MPS);
    }

    if (distance_m < RACE_MOTION_DECEL_START_M) {
        return RACE_MOTION_CRUISE_SPEED_MPS;
    }

    remaining_m = RACE_MOTION_TRACK_LENGTH_M - distance_m;
    target_speed_mps = speed_from_distance(remaining_m);
    return clamp_max(target_speed_mps, RACE_MOTION_CRUISE_SPEED_MPS);
}
