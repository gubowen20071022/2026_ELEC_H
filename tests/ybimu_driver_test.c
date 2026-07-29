#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Drivers/YbImu/imu_i2c_driver.h"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

static uint8_t g_read_regs[128];
static size_t g_read_count;
static size_t g_read_fail_call;
static int g_read_status;
static uint8_t g_write_reg;
static uint8_t g_write_data[8];
static uint8_t g_write_length;
static int g_write_status;
static uint8_t g_calibration_states[128];
static size_t g_calibration_state_count;
static size_t g_calibration_state_index;
static uint32_t g_delayed_ms;
static char g_printed[256];

static void encode_i16_le(uint8_t *output, int16_t value)
{
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)((uint16_t)value >> 8U);
}

static void encode_float_le(uint8_t *output, float value)
{
    memcpy(output, &value, sizeof(value));
}

static void reset_fake_port(void)
{
    memset(g_read_regs, 0, sizeof(g_read_regs));
    g_read_count = 0U;
    g_read_fail_call = SIZE_MAX;
    g_read_status = 0;
    g_write_reg = 0U;
    memset(g_write_data, 0, sizeof(g_write_data));
    g_write_length = 0U;
    g_write_status = 0;
    memset(g_calibration_states, 0, sizeof(g_calibration_states));
    g_calibration_state_count = 0U;
    g_calibration_state_index = 0U;
    g_delayed_ms = 0U;
    g_printed[0] = '\0';
}

static void fill_measurement_response(uint8_t reg, uint8_t *data,
                                      uint8_t length)
{
    memset(data, 0, length);
    switch (reg) {
        case IMU_FUNC_RAW_ACCEL:
            assert(length == 6U);
            encode_i16_le(&data[0], INT16_MAX);
            encode_i16_le(&data[2], -INT16_MAX);
            encode_i16_le(&data[4], 0);
            break;

        case IMU_FUNC_RAW_GYRO:
            assert(length == 6U);
            encode_i16_le(&data[0], 16384);
            encode_i16_le(&data[2], -16384);
            encode_i16_le(&data[4], 0);
            break;

        case IMU_FUNC_RAW_MAG:
            assert(length == 6U);
            encode_i16_le(&data[0], INT16_MAX);
            encode_i16_le(&data[2], -INT16_MAX);
            encode_i16_le(&data[4], 0);
            break;

        case IMU_FUNC_QUAT:
            assert(length == 16U);
            encode_float_le(&data[0], 1.0f);
            encode_float_le(&data[4], -2.0f);
            encode_float_le(&data[8], 0.5f);
            encode_float_le(&data[12], -0.25f);
            break;

        case IMU_FUNC_EULER:
            assert(length == 12U);
            encode_float_le(&data[0], 1.57079632679f);
            encode_float_le(&data[4], -1.57079632679f);
            encode_float_le(&data[8], 0.0f);
            break;

        case IMU_FUNC_BARO:
            assert(length == 16U);
            encode_float_le(&data[0], 10.0f);
            encode_float_le(&data[4], 20.0f);
            encode_float_le(&data[8], 30.0f);
            encode_float_le(&data[12], 40.0f);
            break;

        case IMU_FUNC_VERSION:
            assert(length == 3U);
            data[0] = 1U;
            data[1] = 2U;
            data[2] = 3U;
            break;

        default:
            assert(reg >= IMU_FUNC_CALIB_IMU);
            assert(length == 1U);
            if (g_calibration_state_index < g_calibration_state_count) {
                data[0] = g_calibration_states[g_calibration_state_index++];
            } else {
                data[0] = 0U;
            }
            break;
    }
}

int bsp_port_ybimu_read(uint8_t address, uint8_t reg, uint8_t length,
                        uint8_t *data)
{
    assert(address == 0x23U);
    assert(g_read_count < ARRAY_SIZE(g_read_regs));
    g_read_regs[g_read_count] = reg;
    if (g_read_count++ == g_read_fail_call) {
        return (g_read_status != 0) ? g_read_status : 1;
    }
    fill_measurement_response(reg, data, length);
    return 0;
}

int bsp_port_ybimu_write(uint8_t address, uint8_t reg, uint8_t length,
                         const uint8_t *data)
{
    assert(address == 0x23U);
    g_write_reg = reg;
    g_write_length = length;
    assert(length <= sizeof(g_write_data));
    if (length > 0U) {
        memcpy(g_write_data, data, length);
    }
    return g_write_status;
}

void bsp_port_ybimu_delay_ms(uint32_t delay_ms)
{
    g_delayed_ms += delay_ms;
}

int printf(const char *format, ...)
{
    int result;
    va_list args;

    va_start(args, format);
    result = vsnprintf(g_printed, sizeof(g_printed), format, args);
    va_end(args);
    return result;
}

static int near(float actual, float expected, float tolerance)
{
    return fabsf(actual - expected) <= tolerance;
}

static void test_raw_api_and_command_encoding(void)
{
    uint8_t data[3] = {0x11U, 0x22U, 0x33U};

    reset_fake_port();
    g_read_fail_call = 0U;
    g_read_status = 3;
    assert(IMU_ReadBytes(0x23U, IMU_FUNC_VERSION, data, 1U) == 3);

    reset_fake_port();
    assert(IMU_WriteBytes(0x23U, 0x55U, data, 258U) == 0);
    assert(g_write_reg == 0x55U);
    assert(g_write_length == 2U);
    assert(g_write_data[0] == 0x11U);
    assert(g_write_data[1] == 0x22U);

    reset_fake_port();
    assert(IMU_I2C_SendCommand(0x80U, 0x1234U) == 0);
    assert(g_write_reg == 0x80U);
    assert(g_write_length == 2U);
    assert(g_write_data[0] == 0x34U);
    assert(g_write_data[1] == 0x12U);
}

static void test_measurement_conversion_and_null_output(void)
{
    float values[4];

    reset_fake_port();
    assert(IMU_I2C_ReadAccelerometer(values) == 0);
    assert(near(values[0], 16.0f, 0.0001f));
    assert(near(values[1], -16.0f, 0.0001f));
    assert(near(values[2], 0.0f, 0.0001f));

    assert(IMU_I2C_ReadGyroscope(values) == 0);
    assert(near(values[0], 17.4538f, 0.001f));
    assert(near(values[1], -17.4538f, 0.001f));

    assert(IMU_I2C_ReadMagnetometer(values) == 0);
    assert(near(values[0], 800.0f, 0.001f));
    assert(near(values[1], -800.0f, 0.001f));

    assert(IMU_I2C_ReadQuaternion(values) == 0);
    assert(values[0] == 1.0f);
    assert(values[1] == -2.0f);
    assert(values[2] == 0.5f);
    assert(values[3] == -0.25f);

    assert(IMU_I2C_ReadEuler(values) == 0);
    assert(near(values[0], 90.0f, 0.001f));
    assert(near(values[1], -90.0f, 0.001f));

    assert(IMU_I2C_ReadBarometer(values) == 0);
    assert(values[0] == 10.0f);
    assert(values[1] == 20.0f);
    assert(values[2] == 30.0f);
    assert(values[3] == 40.0f);

    assert(IMU_I2C_ReadAccelerometer(NULL) == 0);
    assert(g_read_regs[g_read_count - 1U] == IMU_FUNC_RAW_ACCEL);

    g_read_fail_call = g_read_count;
    g_read_status = 2;
    assert(IMU_I2C_ReadGyroscope(values) == -1);
}

static void test_read_all_order_and_partial_update(void)
{
    static const uint8_t expected_order[] = {
        IMU_FUNC_RAW_ACCEL, IMU_FUNC_RAW_GYRO, IMU_FUNC_RAW_MAG,
        IMU_FUNC_QUAT, IMU_FUNC_EULER, IMU_FUNC_BARO
    };
    imu_measurement_t sample;
    size_t index;
    size_t component;

    reset_fake_port();
    memset(&sample, 0, sizeof(sample));
    assert(IMU_I2C_ReadAll(&sample) == 0);
    assert(g_read_count == ARRAY_SIZE(expected_order));
    for (index = 0U; index < ARRAY_SIZE(expected_order); index++) {
        assert(g_read_regs[index] == expected_order[index]);
    }
    assert(sample.accel[0] == 16.0f);
    assert(sample.baro[3] == 40.0f);

    reset_fake_port();
    for (component = 0U; component < 3U; component++) {
        sample.accel[component] = -99.0f;
        sample.gyro[component] = -99.0f;
        sample.mag[component] = -99.0f;
        sample.euler[component] = -99.0f;
    }
    for (component = 0U; component < 4U; component++) {
        sample.quat[component] = -99.0f;
        sample.baro[component] = -99.0f;
    }
    memset(sample.version, 0, sizeof(sample.version));
    g_read_fail_call = 2U;
    g_read_status = 7;
    assert(IMU_I2C_ReadAll(&sample) == -1);
    assert(g_read_count == 3U);
    assert(sample.accel[0] == 16.0f);
    assert(sample.gyro[0] != -99.0f);
    assert(sample.mag[0] == -99.0f);
    assert(sample.quat[0] == -99.0f);
    assert(IMU_I2C_ReadAll(NULL) == -1);
}

static void test_version_print_only(void)
{
    reset_fake_port();
    assert(IMU_I2C_ReadVersion() == 0);
    assert(strcmp(g_printed, "Version:1.2.3\r\n") == 0);
    assert(g_read_count == 1U);
    assert(g_read_regs[0] == IMU_FUNC_VERSION);
}

static void test_calibration_flows(void)
{
    reset_fake_port();
    g_calibration_states[0] = 0U;
    g_calibration_states[1] = 0U;
    g_calibration_states[2] = 1U;
    g_calibration_state_count = 3U;
    assert(IMU_I2C_CalibrationImu() == 0);
    assert(g_write_reg == IMU_FUNC_CALIB_IMU);
    assert(g_write_length == 1U);
    assert(g_write_data[0] == 1U);
    assert(g_delayed_ms == 200U);

    reset_fake_port();
    g_calibration_state_count = ARRAY_SIZE(g_calibration_states);
    assert(IMU_I2C_CalibrationImu() == -1);
    assert(g_read_count == 71U);
    assert(g_delayed_ms == 7000U);

    reset_fake_port();
    g_calibration_states[0] = 0U;
    g_calibration_states[1] = 1U;
    g_calibration_state_count = 2U;
    assert(IMU_I2C_CalibrationMag() == 0);
    assert(g_write_reg == IMU_FUNC_CALIB_MAG);
    assert(g_delayed_ms == 100U);

    reset_fake_port();
    g_calibration_states[0] = 1U;
    g_calibration_state_count = 1U;
    assert(IMU_I2C_CalibrationTemp(-50.0f) == 0);
    assert(g_write_reg == IMU_FUNC_CALIB_TEMP);
    assert(g_write_length == 2U);
    assert(g_write_data[0] == 0x78U);
    assert(g_write_data[1] == 0xECU);

    reset_fake_port();
    assert(IMU_I2C_CalibrationTemp(-50.01f) == -1);
    assert(g_write_length == 0U);
    assert(IMU_I2C_CalibrationTemp(50.01f) == -1);
    assert(g_write_length == 0U);

    reset_fake_port();
    g_write_status = 1;
    assert(IMU_I2C_CalibrationImu() == -2);

    reset_fake_port();
    g_read_fail_call = 0U;
    g_read_status = 1;
    assert(IMU_I2C_CalibrationImu() == -2);
}

int main(void)
{
    test_raw_api_and_command_encoding();
    test_measurement_conversion_and_null_output();
    test_read_all_order_and_partial_update();
    test_version_print_only();
    test_calibration_flows();
    return 0;
}
