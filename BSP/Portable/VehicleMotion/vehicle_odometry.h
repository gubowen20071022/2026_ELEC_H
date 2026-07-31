#ifndef VEHICLE_ODOMETRY_H
#define VEHICLE_ODOMETRY_H

#include <stdbool.h>
#include <stdint.h>

#define VEHICLE_WHEEL_DIAMETER_M          0.065f
#define VEHICLE_ENCODER_PPR               13U
#define VEHICLE_MOTOR_GEAR_RATIO          28U
#define VEHICLE_ENCODER_COUNTING_FACTOR   1U
#define VEHICLE_COUNTS_PER_WHEEL_REV \
    (VEHICLE_ENCODER_PPR * VEHICLE_MOTOR_GEAR_RATIO * \
     VEHICLE_ENCODER_COUNTING_FACTOR)
#define VEHICLE_WHEEL_CIRCUMFERENCE_M     0.20420352f
/*
 * Repeated runs on the known 6.14 m course reported 5.82-5.84 m.
 * Calibrate the physical metres represented by every encoder count at the
 * odometry source, using the midpoint (5.83 m) of those repeatable readings.
 */
#define VEHICLE_ODOMETRY_CALIBRATION      (6.14f / 5.83f)
#define VEHICLE_DISTANCE_PER_COUNT_M \
    ((VEHICLE_WHEEL_CIRCUMFERENCE_M * VEHICLE_ODOMETRY_CALIBRATION) / \
     (float)VEHICLE_COUNTS_PER_WHEEL_REV)

typedef struct {
    float distance_m;
    float speed_mps;
    int32_t left_count;
    int32_t right_count;
    uint32_t timestamp_ms;
} VehicleOdometrySample;

typedef struct {
    VehicleOdometrySample sample;
    int32_t previous_left_count;
    int32_t previous_right_count;
    uint32_t previous_timestamp_ms;
    bool initialized;
} VehicleOdometry;

void VehicleOdometry_Init(VehicleOdometry *odometry,
                          uint32_t now_ms,
                          int32_t left_count,
                          int32_t right_count);
void VehicleOdometry_Update(VehicleOdometry *odometry,
                            uint32_t now_ms,
                            int32_t left_count,
                            int32_t right_count);
bool VehicleOdometry_GetSample(const VehicleOdometry *odometry,
                               VehicleOdometrySample *sample);

#endif
