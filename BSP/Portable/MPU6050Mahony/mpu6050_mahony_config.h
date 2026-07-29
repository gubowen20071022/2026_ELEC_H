#ifndef MPU6050_MAHONY_CONFIG_H
#define MPU6050_MAHONY_CONFIG_H

/* MPU6050 register map used by the standalone Mahony path. */
#define MPU6050_MAHONY_REG_SMPLRT_DIV       0x19U
#define MPU6050_MAHONY_REG_CONFIG           0x1AU
#define MPU6050_MAHONY_REG_GYRO_CONFIG      0x1BU
#define MPU6050_MAHONY_REG_ACCEL_CONFIG     0x1CU
#define MPU6050_MAHONY_REG_FIFO_EN          0x23U
#define MPU6050_MAHONY_REG_INT_ENABLE       0x38U
#define MPU6050_MAHONY_REG_ACCEL_XOUT_H     0x3BU
#define MPU6050_MAHONY_REG_USER_CTRL        0x6AU

/* 1 kHz internal rate / (1 + 9) = 100 Hz. */
#define MPU6050_MAHONY_SMPLRT_DIV_VALUE     9U
#define MPU6050_MAHONY_DLPF_CONFIG_VALUE    3U
#define MPU6050_MAHONY_GYRO_CONFIG_VALUE    0x08U /* +/-500 deg/s */
#define MPU6050_MAHONY_ACCEL_CONFIG_VALUE   0x00U /* +/-2 g */
#define MPU6050_MAHONY_FIFO_EN_VALUE        0x00U
#define MPU6050_MAHONY_INT_ENABLE_VALUE     0x00U
#define MPU6050_MAHONY_USER_CTRL_VALUE      0x00U

#define MPU6050_MAHONY_ACCEL_LSB_PER_G      16384.0f
#define MPU6050_MAHONY_GYRO_LSB_PER_DPS     65.5f

/* Cooperative task timing. */
#define MPU6050_MAHONY_TASK_PERIOD_MS       10U
#define MPU6050_MAHONY_MAX_UPDATE_MS        50U

/* Mahony feedback: gyro += Kp * error + integral(error * Ki). */
#define MPU6050_MAHONY_KP                   1.0f
#define MPU6050_MAHONY_KI                   0.0f

/* Startup calibration: the chassis must remain stationary for about 2 s. */
#define MPU6050_MAHONY_CALIBRATION_SAMPLES          200U
#define MPU6050_MAHONY_CALIBRATION_INTERVAL_MS      10U
#define MPU6050_MAHONY_CAL_ACCEL_MIN_G              0.85f
#define MPU6050_MAHONY_CAL_ACCEL_MAX_G              1.15f
#define MPU6050_MAHONY_CAL_GYRO_MEAN_MAX_DPS        5.0f
#define MPU6050_MAHONY_CAL_GYRO_RANGE_MAX_DPS       3.0f

/* Runtime acceleration outside this range is not used as a gravity vector. */
#define MPU6050_MAHONY_FEEDBACK_ACCEL_MIN_G         0.75f
#define MPU6050_MAHONY_FEEDBACK_ACCEL_MAX_G         1.25f

#define MPU6050_MAHONY_CONFIG_SETTLE_MS             10U
#define MPU6050_MAHONY_VECTOR_EPSILON                1.0e-12f
#define MPU6050_MAHONY_DEG_TO_RAD                    0.017453292519943295f
#define MPU6050_MAHONY_RAD_TO_DEG                    57.29577951308232f

/*
 * Sensor-to-body signed permutation matrix. Rows are body X/Y/Z and columns
 * are sensor X/Y/Z. Each row and column must contain exactly one +1 or -1.
 */
#define MPU6050_MAHONY_SENSOR_TO_BODY_MATRIX \
    { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }

#endif
