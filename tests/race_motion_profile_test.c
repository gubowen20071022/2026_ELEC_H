#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "../BSP/Portable/VehicleMotion/race_motion_profile.h"

static int nearly_equal(float actual, float expected, float tolerance)
{
    return fabsf(actual - expected) <= tolerance;
}

int main(void)
{
    RaceMotionProfile profile;
    float acceleration_time_s;
    float cruise_time_s;

    RaceMotionProfile_Init(&profile);

    acceleration_time_s =
        RACE_MOTION_CRUISE_SPEED_MPS / RACE_MOTION_ACCELERATION_MPS2;
    cruise_time_s =
        RACE_MOTION_CRUISE_DISTANCE_M / RACE_MOTION_CRUISE_SPEED_MPS;
    if (!nearly_equal((2.0f * acceleration_time_s) + cruise_time_s,
                      27.5f, 0.001f)) {
        fprintf(stderr, "planned motion time is not 27.5 s\n");
        return 2;
    }

    {
        float target = RaceMotionProfile_TargetSpeed(&profile, 0U, 0.0f);
        if (!nearly_equal(target, 0.01f, 0.0001f)) {
            fprintf(stderr,
                    "motion profile startup seed is wrong: %.5f\n",
                    target);
            return 1;
        }
    }
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 4500U, 0.375f),
                        0.16618f, 0.0002f));
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 9026U, 1.50f),
                        0.33236f, 0.0002f));
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 13750U, 3.00f),
                        0.33236f, 0.0002f));
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 18474U, 4.64f),
                        0.33236f, 0.0002f));
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 23000U, 5.765f),
                        0.16618f, 0.0002f));
    assert(RaceMotionProfile_TargetSpeed(&profile, 26000U, 5.90f) > 0.0f);
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 27500U, 6.14f),
                        0.0f, 0.0001f));
    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 30000U, 6.14f),
                        0.0f, 0.0001f));

    assert(nearly_equal(RaceMotionProfile_TargetSpeed(&profile, 26000U, 6.14f),
                        0.0f, 0.0001f));

    puts("race_motion_profile_test: PASS");
    return 0;
}
