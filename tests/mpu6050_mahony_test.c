#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "BSP/Portable/MPU6050Mahony/mpu6050_mahony.h"
#include "BSP/Portable/MPU6050Mahony/mpu6050_mahony_config.h"

static uint32_t g_now_ms;
static int g_init_result;
static int g_write_fail_after;
static int g_read_fail_after;
static unsigned int g_write_count;
static unsigned int g_read_count;
static int16_t g_accel[3];
static int16_t g_gyro[3];
static bool g_alternate_gyro;

static void encode_i16(uint8_t *output, int16_t value)
{
    output[0] = (uint8_t)((uint16_t)value >> 8U);
    output[1] = (uint8_t)value;
}

static void reset_mocks(void)
{
    g_now_ms = 0U;
    g_init_result = 0;
    g_write_fail_after = -1;
    g_read_fail_after = -1;
    g_write_count = 0U;
    g_read_count = 0U;
    g_alternate_gyro = false;
    g_accel[0] = 0;
    g_accel[1] = 0;
    g_accel[2] = 16384;
    g_gyro[0] = 66;
    g_gyro[1] = -33;
    g_gyro[2] = 16;
}

int MPU6050_Init(void)
{
    return g_init_result;
}

int MPU6050_WriteReg(uint8_t address, uint8_t reg, uint8_t length,
                     const uint8_t *data)
{
    (void)address;
    (void)reg;
    (void)length;
    (void)data;
    if ((g_write_fail_after >= 0) &&
        ((int)g_write_count >= g_write_fail_after)) {
        g_write_count++;
        return -1;
    }
    g_write_count++;
    return 0;
}

int MPU6050_ReadData(uint8_t address, uint8_t reg, uint8_t length,
                     uint8_t *data)
{
    int16_t gyro_z = g_gyro[2];

    (void)address;
    (void)reg;
    assert(length == 14U);
    assert(data != NULL);
    if ((g_read_fail_after >= 0) &&
        ((int)g_read_count >= g_read_fail_after)) {
        g_read_count++;
        return -1;
    }
    memset(data, 0, length);
    encode_i16(&data[0], g_accel[0]);
    encode_i16(&data[2], g_accel[1]);
    encode_i16(&data[4], g_accel[2]);
    encode_i16(&data[8], g_gyro[0]);
    encode_i16(&data[10], g_gyro[1]);
    if (g_alternate_gyro) {
        gyro_z = ((g_read_count & 1U) == 0U) ? -300 : 300;
    }
    encode_i16(&data[12], gyro_z);
    g_read_count++;
    return 0;
}

void bsp_port_delay_ms(uint32_t ms)
{
    g_now_ms += ms;
}

uint32_t bsp_port_time_ms(void)
{
    return g_now_ms;
}

static bool near(float actual, float expected, float tolerance)
{
    return fabsf(actual - expected) <= tolerance;
}

static void test_sensor_and_calibration_errors(void)
{
    reset_mocks();
    g_init_result = -1;
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_SENSOR_ERROR);
    assert(!MPU6050Mahony_IsReady());

    reset_mocks();
    g_write_fail_after = 2;
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_SENSOR_ERROR);

    reset_mocks();
    g_read_fail_after = 0;
    assert(MPU6050Mahony_Init() ==
           MPU6050_MAHONY_STATUS_CALIBRATION_IO_ERROR);

    reset_mocks();
    g_accel[2] = 30000;
    assert(MPU6050Mahony_Init() ==
           MPU6050_MAHONY_STATUS_CALIBRATION_MOTION);

    reset_mocks();
    g_gyro[2] = 1000;
    assert(MPU6050Mahony_Init() ==
           MPU6050_MAHONY_STATUS_CALIBRATION_MOTION);

    reset_mocks();
    g_alternate_gyro = true;
    assert(MPU6050Mahony_Init() ==
           MPU6050_MAHONY_STATUS_CALIBRATION_MOTION);
}

static void test_stationary_initialization_and_period(void)
{
    MPU6050MahonySample sample;
    unsigned int reads_after_init;

    reset_mocks();
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_OK);
    assert(MPU6050Mahony_IsReady());
    assert(g_write_count == 7U);
    assert(g_read_count == MPU6050_MAHONY_CALIBRATION_SAMPLES);
    assert(MPU6050Mahony_GetLatest(&sample));
    assert(near(sample.roll_deg, 0.0f, 0.05f));
    assert(near(sample.pitch_deg, 0.0f, 0.05f));
    assert(near(sample.yaw_deg, 0.0f, 0.05f));
    assert(near(sample.q_w * sample.q_w + sample.q_x * sample.q_x +
                sample.q_y * sample.q_y + sample.q_z * sample.q_z,
                1.0f, 0.0001f));

    reads_after_init = g_read_count;
    MPU6050Mahony_Task();
    assert(g_read_count == reads_after_init);
    g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS - 1U;
    MPU6050Mahony_Task();
    assert(g_read_count == reads_after_init);
    g_now_ms++;
    MPU6050Mahony_Task();
    assert(g_read_count == reads_after_init + 1U);
}

static void test_tilted_gravity_initialization(void)
{
    MPU6050MahonySample sample;

    reset_mocks();
    g_accel[1] = 16384;
    g_accel[2] = 0;
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_OK);
    assert(MPU6050Mahony_GetLatest(&sample));
    assert(near(sample.roll_deg, 90.0f, 0.1f));
    assert(near(sample.pitch_deg, 0.0f, 0.1f));
    assert(near(sample.yaw_deg, 0.0f, 0.1f));
}

static void test_yaw_integration_wrap_and_invalid_accel(void)
{
    MPU6050MahonySample sample;
    unsigned int i;

    reset_mocks();
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_OK);
    g_gyro[2] = (int16_t)(16 + 90.0f *
                          MPU6050_MAHONY_GYRO_LSB_PER_DPS);
    for (i = 0U; i < 100U; i++) {
        g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS;
        MPU6050Mahony_Task();
    }
    assert(MPU6050Mahony_GetLatest(&sample));
    assert(near(sample.yaw_deg, 90.0f, 1.0f));

    for (i = 0U; i < 120U; i++) {
        g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS;
        MPU6050Mahony_Task();
    }
    assert(MPU6050Mahony_GetLatest(&sample));
    assert(near(sample.yaw_deg, -162.0f, 1.5f));

    g_accel[0] = 0;
    g_accel[1] = 0;
    g_accel[2] = 0;
    g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS;
    MPU6050Mahony_Task();
    assert(MPU6050Mahony_GetLatest(&sample));
    assert(isfinite(sample.q_w));
    assert(isfinite(sample.yaw_deg));
}

static void test_runtime_failures_and_recovery(void)
{
    MPU6050MahonySample before;
    MPU6050MahonySample after;
    uint32_t errors;

    reset_mocks();
    assert(MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_OK);
    assert(MPU6050Mahony_GetLatest(&before));

    g_read_fail_after = (int)g_read_count;
    g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS;
    MPU6050Mahony_Task();
    assert(MPU6050Mahony_GetErrorCount() == 1U);
    assert(MPU6050Mahony_GetLatest(&after));
    assert(after.timestamp_ms == before.timestamp_ms);

    g_read_fail_after = -1;
    g_now_ms += MPU6050_MAHONY_MAX_UPDATE_MS + 1U;
    MPU6050Mahony_Task();
    errors = MPU6050Mahony_GetErrorCount();
    assert(errors == 2U);
    assert(MPU6050Mahony_GetLatest(&after));
    assert(after.timestamp_ms == before.timestamp_ms);

    g_now_ms += MPU6050_MAHONY_TASK_PERIOD_MS;
    MPU6050Mahony_Task();
    assert(MPU6050Mahony_GetLatest(&after));
    assert(after.timestamp_ms == g_now_ms);
    assert(MPU6050Mahony_GetErrorCount() == errors);
}

int main(void)
{
    MPU6050MahonySample sample;

    assert(!MPU6050Mahony_GetLatest(NULL));
    test_sensor_and_calibration_errors();
    test_stationary_initialization_and_period();
    test_tilted_gravity_initialization();
    test_yaw_integration_wrap_and_invalid_accel();
    test_runtime_failures_and_recovery();
    assert(MPU6050Mahony_GetLatest(&sample));
    return 0;
}
