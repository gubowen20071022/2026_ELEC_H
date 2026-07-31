#ifndef RACE_MOTION_PROFILE_H
#define RACE_MOTION_PROFILE_H

#include <stdint.h>

#define RACE_MOTION_TRACK_LENGTH_M        6.14f
#define RACE_MOTION_ACCEL_DISTANCE_M      1.50f
#define RACE_MOTION_CRUISE_DISTANCE_M     3.14f
#define RACE_MOTION_DECEL_START_M         4.64f
#define RACE_MOTION_TOTAL_TIME_MS         27500U
#define RACE_MOTION_CRUISE_SPEED_MPS      0.3323636f
#define RACE_MOTION_ACCELERATION_MPS2     0.03682186f
#define RACE_MOTION_START_SPEED_MPS       0.01f

typedef struct {
    uint8_t reserved;
} RaceMotionProfile;

void RaceMotionProfile_Init(RaceMotionProfile *profile);
float RaceMotionProfile_TargetSpeed(RaceMotionProfile *profile,
                                    uint32_t motion_elapsed_ms,
                                    float distance_m);

#endif
