#ifndef MPU6050_MAHONY_H
#define MPU6050_MAHONY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MPU6050_MAHONY_STATUS_OK = 0,
    MPU6050_MAHONY_STATUS_SENSOR_ERROR = -1,
    MPU6050_MAHONY_STATUS_CONFIG_ERROR = -2,
    MPU6050_MAHONY_STATUS_CALIBRATION_IO_ERROR = -3,
    MPU6050_MAHONY_STATUS_CALIBRATION_MOTION = -4
} MPU6050MahonyStatus;

typedef struct {
    float q_w;
    float q_x;
    float q_y;
    float q_z;
    float roll_deg;
    float pitch_deg;
    float yaw_deg;
    uint32_t timestamp_ms;
} MPU6050MahonySample;

/*
 * This module configures the MPU6050 for raw six-axis sampling. It must not be
 * initialized or run at the same time as the existing InvenSense DMP path.
 * The application must initialize bsp_port_time before calling Init.
 */
MPU6050MahonyStatus MPU6050Mahony_Init(void);
void MPU6050Mahony_Task(void);
bool MPU6050Mahony_IsReady(void);
bool MPU6050Mahony_GetLatest(MPU6050MahonySample *sample);
uint32_t MPU6050Mahony_GetErrorCount(void);

#endif
