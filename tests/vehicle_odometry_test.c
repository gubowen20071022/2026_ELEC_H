#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "../BSP/Portable/VehicleMotion/vehicle_odometry.h"

static int nearly_equal(float actual, float expected, float tolerance)
{
    return fabsf(actual - expected) <= tolerance;
}

int main(void)
{
    VehicleOdometry odometry;
    VehicleOdometrySample sample;

    VehicleOdometry_Init(&odometry, 0U, 0, 0);
    VehicleOdometry_Update(&odometry, 100U, 364, 364);
    VehicleOdometry_GetSample(&odometry, &sample);

    if (!nearly_equal(sample.distance_m, 0.21506f, 0.00002f)) {
        fprintf(stderr,
                "calibrated one-revolution distance is wrong: %.5f\n",
                sample.distance_m);
        return 1;
    }
    assert(nearly_equal(sample.speed_mps, 2.1506f, 0.0010f));

    VehicleOdometry_Update(&odometry, 200U, 546, 546);
    VehicleOdometry_GetSample(&odometry, &sample);
    assert(nearly_equal(sample.distance_m, 0.32259f, 0.00003f));
    assert(nearly_equal(sample.speed_mps, 1.0753f, 0.0010f));

    /* Forward-only lap distance remains positive with mirrored encoder signs. */
    VehicleOdometry_Init(&odometry, 0U, 0, 0);
    VehicleOdometry_Update(&odometry, 1000U, -364, 364);
    VehicleOdometry_GetSample(&odometry, &sample);
    assert(nearly_equal(sample.distance_m, 0.21506f, 0.00002f));
    assert(nearly_equal(sample.speed_mps, 0.21506f, 0.00002f));

    /* A turn uses the mean of the inner and outer wheel travel. */
    VehicleOdometry_Init(&odometry, 0U, 0, 0);
    VehicleOdometry_Update(&odometry, 1000U, 182, 364);
    VehicleOdometry_GetSample(&odometry, &sample);
    assert(nearly_equal(sample.distance_m, 0.16130f, 0.00002f));
    assert(nearly_equal(sample.speed_mps, 0.16130f, 0.00002f));

    /*
     * Repeated 6.14 m hardware laps produced 5.82-5.84 m.  The midpoint
     * reading corresponds to about 10392 counts per wheel.
     */
    VehicleOdometry_Init(&odometry, 0U, 0, 0);
    VehicleOdometry_Update(&odometry, 10000U, 10392, 10392);
    VehicleOdometry_GetSample(&odometry, &sample);
    assert(nearly_equal(sample.distance_m, 6.14f, 0.001f));

    puts("vehicle_odometry_test: PASS");
    return 0;
}
