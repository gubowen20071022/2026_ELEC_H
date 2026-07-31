#include "vehicle_odometry.h"

#include <stddef.h>

static int32_t count_delta(int32_t current, int32_t previous)
{
    return (int32_t)((uint32_t)current - (uint32_t)previous);
}

static uint32_t magnitude_u32(int32_t value)
{
    if (value >= 0) {
        return (uint32_t)value;
    }
    return (uint32_t)(-(value + 1)) + 1U;
}

void VehicleOdometry_Init(VehicleOdometry *odometry,
                          uint32_t now_ms,
                          int32_t left_count,
                          int32_t right_count)
{
    if (odometry == NULL) {
        return;
    }

    odometry->sample.distance_m = 0.0f;
    odometry->sample.speed_mps = 0.0f;
    odometry->sample.left_count = left_count;
    odometry->sample.right_count = right_count;
    odometry->sample.timestamp_ms = now_ms;
    odometry->previous_left_count = left_count;
    odometry->previous_right_count = right_count;
    odometry->previous_timestamp_ms = now_ms;
    odometry->initialized = true;
}

void VehicleOdometry_Update(VehicleOdometry *odometry,
                            uint32_t now_ms,
                            int32_t left_count,
                            int32_t right_count)
{
    int32_t left_delta;
    int32_t right_delta;
    uint32_t elapsed_ms;
    float left_travelled_m;
    float right_travelled_m;
    float travelled_m;

    if (odometry == NULL) {
        return;
    }
    if (!odometry->initialized) {
        VehicleOdometry_Init(odometry, now_ms, left_count, right_count);
        return;
    }

    elapsed_ms = (uint32_t)(now_ms - odometry->previous_timestamp_ms);
    if (elapsed_ms == 0U) {
        return;
    }

    left_delta = count_delta(left_count, odometry->previous_left_count);
    right_delta = count_delta(right_count, odometry->previous_right_count);
    left_travelled_m =
        (float)magnitude_u32(left_delta) * VEHICLE_DISTANCE_PER_COUNT_M;
    right_travelled_m =
        (float)magnitude_u32(right_delta) * VEHICLE_DISTANCE_PER_COUNT_M;
    travelled_m = (left_travelled_m + right_travelled_m) * 0.5f;

    odometry->sample.distance_m += travelled_m;
    odometry->sample.speed_mps =
        travelled_m * (1000.0f / (float)elapsed_ms);
    odometry->sample.left_count = left_count;
    odometry->sample.right_count = right_count;
    odometry->sample.timestamp_ms = now_ms;
    odometry->previous_left_count = left_count;
    odometry->previous_right_count = right_count;
    odometry->previous_timestamp_ms = now_ms;
}

bool VehicleOdometry_GetSample(const VehicleOdometry *odometry,
                               VehicleOdometrySample *sample)
{
    if ((odometry == NULL) || (sample == NULL) || !odometry->initialized) {
        return false;
    }

    *sample = odometry->sample;
    return true;
}
