#include "mpu6050_mahony.h"

#include <math.h>
#include <stddef.h>

#include "mpu6050_mahony_config.h"
#include "../MPU6050/mpu6050.h"
#include "bsp_port_delay.h"
#include "bsp_port_time.h"

typedef struct {
    int16_t accel[3];
    int16_t temperature;
    int16_t gyro[3];
} MPU6050MahonyRawSample;

static const int8_t g_sensor_to_body[3][3] =
    MPU6050_MAHONY_SENSOR_TO_BODY_MATRIX;

static MPU6050MahonySample g_sample;
static float g_gyro_bias_dps[3];
static float g_integral_feedback[3];
static uint32_t g_last_task_ms;
static uint32_t g_last_update_ms;
static uint32_t g_error_count;
static bool g_initialized;
static bool g_ready;

static float mahony_absf(float value)
{
    return (value < 0.0f) ? -value : value;
}

static float mahony_clampf(float value, float minimum, float maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

static int16_t mahony_decode_i16(const uint8_t *data)
{
    return (int16_t)(((uint16_t)data[0] << 8U) | data[1]);
}

static void mahony_clear_state(void)
{
    uint8_t i;

    g_sample.q_w = 1.0f;
    g_sample.q_x = 0.0f;
    g_sample.q_y = 0.0f;
    g_sample.q_z = 0.0f;
    g_sample.roll_deg = 0.0f;
    g_sample.pitch_deg = 0.0f;
    g_sample.yaw_deg = 0.0f;
    g_sample.timestamp_ms = 0U;
    for (i = 0U; i < 3U; i++) {
        g_gyro_bias_dps[i] = 0.0f;
        g_integral_feedback[i] = 0.0f;
    }
    g_last_task_ms = 0U;
    g_last_update_ms = 0U;
    g_error_count = 0U;
    g_initialized = false;
    g_ready = false;
}

static bool mahony_axis_map_is_valid(void)
{
    uint8_t row;
    uint8_t column;

    for (row = 0U; row < 3U; row++) {
        uint8_t nonzero_count = 0U;

        for (column = 0U; column < 3U; column++) {
            int8_t value = g_sensor_to_body[row][column];

            if ((value != 0) && (value != 1) && (value != -1)) {
                return false;
            }
            if (value != 0) {
                nonzero_count++;
            }
        }
        if (nonzero_count != 1U) {
            return false;
        }
    }
    for (column = 0U; column < 3U; column++) {
        uint8_t nonzero_count = 0U;

        for (row = 0U; row < 3U; row++) {
            if (g_sensor_to_body[row][column] != 0) {
                nonzero_count++;
            }
        }
        if (nonzero_count != 1U) {
            return false;
        }
    }
    return true;
}

static void mahony_map_vector_i16(const int16_t sensor[3], float body[3])
{
    uint8_t row;
    uint8_t column;

    for (row = 0U; row < 3U; row++) {
        body[row] = 0.0f;
        for (column = 0U; column < 3U; column++) {
            body[row] += (float)g_sensor_to_body[row][column] *
                         (float)sensor[column];
        }
    }
}

static int mahony_write_config(uint8_t reg, uint8_t value)
{
    return MPU6050_WriteReg(MPU6050_I2C_ADDRESS, reg, 1U, &value);
}

static int mahony_configure_sensor(void)
{
    if (mahony_write_config(MPU6050_MAHONY_REG_USER_CTRL,
                            MPU6050_MAHONY_USER_CTRL_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_FIFO_EN,
                            MPU6050_MAHONY_FIFO_EN_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_INT_ENABLE,
                            MPU6050_MAHONY_INT_ENABLE_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_CONFIG,
                            MPU6050_MAHONY_DLPF_CONFIG_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_GYRO_CONFIG,
                            MPU6050_MAHONY_GYRO_CONFIG_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_ACCEL_CONFIG,
                            MPU6050_MAHONY_ACCEL_CONFIG_VALUE) != 0) {
        return -1;
    }
    if (mahony_write_config(MPU6050_MAHONY_REG_SMPLRT_DIV,
                            MPU6050_MAHONY_SMPLRT_DIV_VALUE) != 0) {
        return -1;
    }
    bsp_port_delay_ms(MPU6050_MAHONY_CONFIG_SETTLE_MS);
    return 0;
}

static int mahony_read_raw(MPU6050MahonyRawSample *sample)
{
    uint8_t data[14];
    uint8_t axis;

    if (sample == NULL) {
        return -1;
    }
    if (MPU6050_ReadData(MPU6050_I2C_ADDRESS,
                         MPU6050_MAHONY_REG_ACCEL_XOUT_H,
                         sizeof(data), data) != 0) {
        return -1;
    }
    for (axis = 0U; axis < 3U; axis++) {
        sample->accel[axis] = mahony_decode_i16(&data[axis * 2U]);
        sample->gyro[axis] = mahony_decode_i16(&data[8U + axis * 2U]);
    }
    sample->temperature = mahony_decode_i16(&data[6]);
    return 0;
}

static bool mahony_normalize_quaternion(void)
{
    float norm_squared = g_sample.q_w * g_sample.q_w +
                         g_sample.q_x * g_sample.q_x +
                         g_sample.q_y * g_sample.q_y +
                         g_sample.q_z * g_sample.q_z;
    float reciprocal_norm;

    if (norm_squared <= MPU6050_MAHONY_VECTOR_EPSILON) {
        return false;
    }
    reciprocal_norm = 1.0f / sqrtf(norm_squared);
    g_sample.q_w *= reciprocal_norm;
    g_sample.q_x *= reciprocal_norm;
    g_sample.q_y *= reciprocal_norm;
    g_sample.q_z *= reciprocal_norm;
    return true;
}

static void mahony_update_euler(void)
{
    float sin_pitch = 2.0f *
        (g_sample.q_w * g_sample.q_y - g_sample.q_z * g_sample.q_x);

    sin_pitch = mahony_clampf(sin_pitch, -1.0f, 1.0f);
    g_sample.roll_deg = atan2f(
        2.0f * (g_sample.q_w * g_sample.q_x +
                g_sample.q_y * g_sample.q_z),
        1.0f - 2.0f * (g_sample.q_x * g_sample.q_x +
                       g_sample.q_y * g_sample.q_y)) *
        MPU6050_MAHONY_RAD_TO_DEG;
    g_sample.pitch_deg = asinf(sin_pitch) * MPU6050_MAHONY_RAD_TO_DEG;
    g_sample.yaw_deg = atan2f(
        2.0f * (g_sample.q_w * g_sample.q_z +
                g_sample.q_x * g_sample.q_y),
        1.0f - 2.0f * (g_sample.q_y * g_sample.q_y +
                       g_sample.q_z * g_sample.q_z)) *
        MPU6050_MAHONY_RAD_TO_DEG;

    if (g_sample.yaw_deg > 180.0f) {
        g_sample.yaw_deg -= 360.0f;
    } else if (g_sample.yaw_deg < -180.0f) {
        g_sample.yaw_deg += 360.0f;
    }
}

static bool mahony_initialize_from_gravity(const float accel_sum[3])
{
    float norm_squared = accel_sum[0] * accel_sum[0] +
                         accel_sum[1] * accel_sum[1] +
                         accel_sum[2] * accel_sum[2];
    float reciprocal_norm;
    float ax;
    float ay;
    float az;
    float roll;
    float pitch;
    float half_roll;
    float half_pitch;

    if (norm_squared <= MPU6050_MAHONY_VECTOR_EPSILON) {
        return false;
    }
    reciprocal_norm = 1.0f / sqrtf(norm_squared);
    ax = accel_sum[0] * reciprocal_norm;
    ay = accel_sum[1] * reciprocal_norm;
    az = accel_sum[2] * reciprocal_norm;
    roll = atan2f(ay, az);
    pitch = atan2f(-ax, sqrtf(ay * ay + az * az));
    half_roll = 0.5f * roll;
    half_pitch = 0.5f * pitch;

    g_sample.q_w = cosf(half_roll) * cosf(half_pitch);
    g_sample.q_x = sinf(half_roll) * cosf(half_pitch);
    g_sample.q_y = cosf(half_roll) * sinf(half_pitch);
    g_sample.q_z = -sinf(half_roll) * sinf(half_pitch);
    if (!mahony_normalize_quaternion()) {
        return false;
    }
    mahony_update_euler();
    return true;
}

static MPU6050MahonyStatus mahony_calibrate(void)
{
    MPU6050MahonyRawSample raw;
    float accel_body[3];
    float gyro_body[3];
    float accel_sum[3] = { 0.0f, 0.0f, 0.0f };
    float gyro_sum[3] = { 0.0f, 0.0f, 0.0f };
    float gyro_min[3] = { 32767.0f, 32767.0f, 32767.0f };
    float gyro_max[3] = { -32768.0f, -32768.0f, -32768.0f };
    bool motion_detected = false;
    uint16_t sample_index;
    uint8_t axis;

    for (sample_index = 0U;
         sample_index < MPU6050_MAHONY_CALIBRATION_SAMPLES;
         sample_index++) {
        float accel_norm_g;

        if (mahony_read_raw(&raw) != 0) {
            return MPU6050_MAHONY_STATUS_CALIBRATION_IO_ERROR;
        }
        mahony_map_vector_i16(raw.accel, accel_body);
        mahony_map_vector_i16(raw.gyro, gyro_body);
        accel_norm_g = sqrtf(accel_body[0] * accel_body[0] +
                             accel_body[1] * accel_body[1] +
                             accel_body[2] * accel_body[2]) /
                       MPU6050_MAHONY_ACCEL_LSB_PER_G;
        if ((accel_norm_g < MPU6050_MAHONY_CAL_ACCEL_MIN_G) ||
            (accel_norm_g > MPU6050_MAHONY_CAL_ACCEL_MAX_G)) {
            motion_detected = true;
        }
        for (axis = 0U; axis < 3U; axis++) {
            float gyro_dps = gyro_body[axis] /
                             MPU6050_MAHONY_GYRO_LSB_PER_DPS;

            accel_sum[axis] += accel_body[axis];
            gyro_sum[axis] += gyro_dps;
            if (gyro_dps < gyro_min[axis]) {
                gyro_min[axis] = gyro_dps;
            }
            if (gyro_dps > gyro_max[axis]) {
                gyro_max[axis] = gyro_dps;
            }
        }
        if ((sample_index + 1U) < MPU6050_MAHONY_CALIBRATION_SAMPLES) {
            bsp_port_delay_ms(MPU6050_MAHONY_CALIBRATION_INTERVAL_MS);
        }
    }

    for (axis = 0U; axis < 3U; axis++) {
        g_gyro_bias_dps[axis] = gyro_sum[axis] /
            (float)MPU6050_MAHONY_CALIBRATION_SAMPLES;
        if ((mahony_absf(g_gyro_bias_dps[axis]) >
             MPU6050_MAHONY_CAL_GYRO_MEAN_MAX_DPS) ||
            ((gyro_max[axis] - gyro_min[axis]) >
             MPU6050_MAHONY_CAL_GYRO_RANGE_MAX_DPS)) {
            motion_detected = true;
        }
    }
    if (motion_detected) {
        return MPU6050_MAHONY_STATUS_CALIBRATION_MOTION;
    }
    if (!mahony_initialize_from_gravity(accel_sum)) {
        return MPU6050_MAHONY_STATUS_CALIBRATION_MOTION;
    }
    return MPU6050_MAHONY_STATUS_OK;
}

static bool mahony_update_filter(float gyro_x, float gyro_y, float gyro_z,
                                 float accel_x, float accel_y, float accel_z,
                                 float dt_seconds)
{
    float accel_norm_squared = accel_x * accel_x + accel_y * accel_y +
                               accel_z * accel_z;
    float accel_norm_g = sqrtf(accel_norm_squared);
    float q_w = g_sample.q_w;
    float q_x = g_sample.q_x;
    float q_y = g_sample.q_y;
    float q_z = g_sample.q_z;
    float half_dt = 0.5f * dt_seconds;

    if ((accel_norm_g >= MPU6050_MAHONY_FEEDBACK_ACCEL_MIN_G) &&
        (accel_norm_g <= MPU6050_MAHONY_FEEDBACK_ACCEL_MAX_G) &&
        (accel_norm_squared > MPU6050_MAHONY_VECTOR_EPSILON)) {
        float reciprocal_norm = 1.0f / accel_norm_g;
        float gravity_x;
        float gravity_y;
        float gravity_z;
        float error_x;
        float error_y;
        float error_z;

        accel_x *= reciprocal_norm;
        accel_y *= reciprocal_norm;
        accel_z *= reciprocal_norm;
        gravity_x = 2.0f * (q_x * q_z - q_w * q_y);
        gravity_y = 2.0f * (q_w * q_x + q_y * q_z);
        gravity_z = q_w * q_w - q_x * q_x -
                    q_y * q_y + q_z * q_z;
        error_x = accel_y * gravity_z - accel_z * gravity_y;
        error_y = accel_z * gravity_x - accel_x * gravity_z;
        error_z = accel_x * gravity_y - accel_y * gravity_x;

        if (MPU6050_MAHONY_KI > 0.0f) {
            g_integral_feedback[0] += MPU6050_MAHONY_KI * error_x *
                                      dt_seconds;
            g_integral_feedback[1] += MPU6050_MAHONY_KI * error_y *
                                      dt_seconds;
            g_integral_feedback[2] += MPU6050_MAHONY_KI * error_z *
                                      dt_seconds;
        } else {
            g_integral_feedback[0] = 0.0f;
            g_integral_feedback[1] = 0.0f;
            g_integral_feedback[2] = 0.0f;
        }
        gyro_x += MPU6050_MAHONY_KP * error_x + g_integral_feedback[0];
        gyro_y += MPU6050_MAHONY_KP * error_y + g_integral_feedback[1];
        gyro_z += MPU6050_MAHONY_KP * error_z + g_integral_feedback[2];
    }

    g_sample.q_w += (-q_x * gyro_x - q_y * gyro_y - q_z * gyro_z) *
                    half_dt;
    g_sample.q_x += ( q_w * gyro_x + q_y * gyro_z - q_z * gyro_y) *
                    half_dt;
    g_sample.q_y += ( q_w * gyro_y - q_x * gyro_z + q_z * gyro_x) *
                    half_dt;
    g_sample.q_z += ( q_w * gyro_z + q_x * gyro_y - q_y * gyro_x) *
                    half_dt;
    return mahony_normalize_quaternion();
}

MPU6050MahonyStatus MPU6050Mahony_Init(void)
{
    MPU6050MahonyStatus status;
    uint32_t now;

    mahony_clear_state();
    if (!mahony_axis_map_is_valid()) {
        return MPU6050_MAHONY_STATUS_CONFIG_ERROR;
    }
    if (MPU6050_Init() != 0) {
        return MPU6050_MAHONY_STATUS_SENSOR_ERROR;
    }
    if (mahony_configure_sensor() != 0) {
        return MPU6050_MAHONY_STATUS_SENSOR_ERROR;
    }
    status = mahony_calibrate();
    if (status != MPU6050_MAHONY_STATUS_OK) {
        return status;
    }

    now = bsp_port_time_ms();
    g_sample.timestamp_ms = now;
    g_last_task_ms = now;
    g_last_update_ms = now;
    g_initialized = true;
    g_ready = true;
    return MPU6050_MAHONY_STATUS_OK;
}

void MPU6050Mahony_Task(void)
{
    MPU6050MahonyRawSample raw;
    float accel_body[3];
    float gyro_body[3];
    float accel_g[3];
    float gyro_rad_s[3];
    uint32_t now;
    uint32_t elapsed_ms;
    uint8_t axis;

    if (!g_initialized) {
        return;
    }
    now = bsp_port_time_ms();
    if ((uint32_t)(now - g_last_task_ms) <
        MPU6050_MAHONY_TASK_PERIOD_MS) {
        return;
    }
    g_last_task_ms = now;
    if (mahony_read_raw(&raw) != 0) {
        g_error_count++;
        return;
    }

    elapsed_ms = (uint32_t)(now - g_last_update_ms);
    if ((elapsed_ms == 0U) ||
        (elapsed_ms > MPU6050_MAHONY_MAX_UPDATE_MS)) {
        g_last_update_ms = now;
        g_error_count++;
        return;
    }

    mahony_map_vector_i16(raw.accel, accel_body);
    mahony_map_vector_i16(raw.gyro, gyro_body);
    for (axis = 0U; axis < 3U; axis++) {
        accel_g[axis] = accel_body[axis] /
                        MPU6050_MAHONY_ACCEL_LSB_PER_G;
        gyro_rad_s[axis] =
            ((gyro_body[axis] / MPU6050_MAHONY_GYRO_LSB_PER_DPS) -
             g_gyro_bias_dps[axis]) * MPU6050_MAHONY_DEG_TO_RAD;
    }
    if (!mahony_update_filter(gyro_rad_s[0], gyro_rad_s[1],
                              gyro_rad_s[2], accel_g[0], accel_g[1],
                              accel_g[2], (float)elapsed_ms / 1000.0f)) {
        g_error_count++;
        return;
    }

    mahony_update_euler();
    g_last_update_ms = now;
    g_sample.timestamp_ms = now;
    g_ready = true;
}

bool MPU6050Mahony_IsReady(void)
{
    return g_ready;
}

bool MPU6050Mahony_GetLatest(MPU6050MahonySample *sample)
{
    if ((sample == NULL) || !g_ready) {
        return false;
    }
    *sample = g_sample;
    return true;
}

uint32_t MPU6050Mahony_GetErrorCount(void)
{
    return g_error_count;
}
