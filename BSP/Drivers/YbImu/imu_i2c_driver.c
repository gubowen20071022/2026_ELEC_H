#include "imu_i2c_driver.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../../Port/MSPM0/bsp_port_ybimu.h"

#define IMU_I2C_ADDRESS 0x23U

static int16_t to_int16(const uint8_t *bytes)
{
    uint16_t value = ((uint16_t)bytes[1] << 8U) | bytes[0];
    return (int16_t)value;
}

static float to_float(const uint8_t *bytes)
{
    float value;

    memcpy(&value, bytes, sizeof(value));
    return value;
}

int IMU_ReadBytes(uint8_t dev_addr, uint8_t reg_addr,
                  uint8_t *buf, uint16_t len)
{
    return bsp_port_ybimu_read(dev_addr, reg_addr, (uint8_t)len, buf);
}

int IMU_WriteBytes(uint8_t dev_addr, uint8_t reg_addr,
                   const uint8_t *buf, uint16_t len)
{
    return bsp_port_ybimu_write(dev_addr, reg_addr, (uint8_t)len, buf);
}

static int read_register(uint8_t reg, uint8_t *data, uint16_t length)
{
    return IMU_ReadBytes(IMU_I2C_ADDRESS, reg, data, length);
}

static int write_register(uint8_t reg, const uint8_t *data, uint16_t length)
{
    return IMU_WriteBytes(IMU_I2C_ADDRESS, reg, data, length);
}

static int wait_calibration(uint8_t function, uint32_t timeout_ms)
{
    uint32_t elapsed_ms = 0U;

    for (;;) {
        uint8_t state = 0U;

        if (read_register(function, &state, 1U) != 0) {
            return -2;
        }
        if (state != 0U) {
            return state;
        }
        if ((timeout_ms != 0U) && (elapsed_ms >= timeout_ms)) {
            return -1;
        }
        bsp_port_ybimu_delay_ms(100U);
        elapsed_ms += 100U;
    }
}

int IMU_I2C_SendCommand(uint8_t function, uint16_t value)
{
    uint8_t data[2];

    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
    return write_register(function, data, sizeof(data));
}

int IMU_I2C_CalibrationImu(void)
{
    uint8_t data = 1U;
    int state;

    if (write_register(IMU_FUNC_CALIB_IMU, &data, 1U) != 0) {
        printf("[IMU-I2C] Calibration imu send failed\r\n");
        return -2;
    }
    state = wait_calibration(IMU_FUNC_CALIB_IMU, 7000U);
    if (state == 1) {
        printf("[IMU-I2C] Calibration imu success\r\n");
        return 0;
    }
    if (state == -1) {
        printf("[IMU-I2C] Calibration imu timeout\r\n");
        return -1;
    }
    if (state == -2) {
        printf("[IMU-I2C] Calibration imu read failed\r\n");
        return -2;
    }
    printf("[IMU-I2C] Calibration imu failed (code=%d)\r\n", state);
    return -state;
}

int IMU_I2C_CalibrationMag(void)
{
    uint8_t data = 1U;
    int state;

    if (write_register(IMU_FUNC_CALIB_MAG, &data, 1U) != 0) {
        printf("[IMU-I2C] Calibration mag send failed\r\n");
        return -2;
    }
    state = wait_calibration(IMU_FUNC_CALIB_MAG, 0U);
    if (state == 1) {
        printf("[IMU-I2C] Calibration mag success\r\n");
        return 0;
    }
    if (state == -1) {
        printf("[IMU-I2C] Calibration mag timeout\r\n");
        return -1;
    }
    if (state == -2) {
        printf("[IMU-I2C] Calibration mag read failed\r\n");
        return -2;
    }
    printf("[IMU-I2C] Calibration mag failed (code=%d)\r\n", state);
    return -state;
}

int IMU_I2C_CalibrationTemp(float now_temperature)
{
    int16_t raw;
    uint8_t data[2];
    int state;

    if ((now_temperature > 50.0f) || (now_temperature < -50.0f)) {
        return -1;
    }
    raw = (int16_t)(now_temperature * 100.0f);
    data[0] = (uint8_t)raw;
    data[1] = (uint8_t)((uint16_t)raw >> 8U);
    if (write_register(IMU_FUNC_CALIB_TEMP, data, sizeof(data)) != 0) {
        printf("[IMU-I2C] Calibration temp send failed\r\n");
        return -2;
    }
    state = wait_calibration(IMU_FUNC_CALIB_TEMP, 2000U);
    if (state == 1) {
        printf("[IMU-I2C] Calibration temp success\r\n");
        return 0;
    }
    if (state == -1) {
        printf("[IMU-I2C] Calibration temp timeout\r\n");
        return -1;
    }
    if (state == -2) {
        printf("[IMU-I2C] Calibration temp read failed\r\n");
        return -2;
    }
    printf("[IMU-I2C] Calibration temp failed (code=%d)\r\n", state);
    return -state;
}

int IMU_I2C_ReadAccelerometer(float out[3])
{
    uint8_t data[6];
    float ratio;

    if (read_register(IMU_FUNC_RAW_ACCEL, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        ratio = 16.0f / 32767.0f;
        out[0] = (float)to_int16(&data[0]) * ratio;
        out[1] = (float)to_int16(&data[2]) * ratio;
        out[2] = (float)to_int16(&data[4]) * ratio;
    }
    return 0;
}

int IMU_I2C_ReadGyroscope(float out[3])
{
    uint8_t data[6];
    float ratio;

    if (read_register(IMU_FUNC_RAW_GYRO, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        ratio = (2000.0f / 32767.0f) * (3.1415926f / 180.0f);
        out[0] = (float)to_int16(&data[0]) * ratio;
        out[1] = (float)to_int16(&data[2]) * ratio;
        out[2] = (float)to_int16(&data[4]) * ratio;
    }
    return 0;
}

int IMU_I2C_ReadMagnetometer(float out[3])
{
    uint8_t data[6];
    float ratio;

    if (read_register(IMU_FUNC_RAW_MAG, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        ratio = 800.0f / 32767.0f;
        out[0] = (float)to_int16(&data[0]) * ratio;
        out[1] = (float)to_int16(&data[2]) * ratio;
        out[2] = (float)to_int16(&data[4]) * ratio;
    }
    return 0;
}

int IMU_I2C_ReadQuaternion(float out[4])
{
    uint8_t data[16];

    if (read_register(IMU_FUNC_QUAT, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        out[0] = to_float(&data[0]);
        out[1] = to_float(&data[4]);
        out[2] = to_float(&data[8]);
        out[3] = to_float(&data[12]);
    }
    return 0;
}

int IMU_I2C_ReadEuler(float out[3])
{
    static const float radians_to_degrees = 57.2957795f;
    uint8_t data[12];

    if (read_register(IMU_FUNC_EULER, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        out[0] = to_float(&data[0]) * radians_to_degrees;
        out[1] = to_float(&data[4]) * radians_to_degrees;
        out[2] = to_float(&data[8]) * radians_to_degrees;
    }
    return 0;
}

int IMU_I2C_ReadBarometer(float out[4])
{
    uint8_t data[16];

    if (read_register(IMU_FUNC_BARO, data, sizeof(data)) != 0) {
        return -1;
    }
    if (out != NULL) {
        out[0] = to_float(&data[0]);
        out[1] = to_float(&data[4]);
        out[2] = to_float(&data[8]);
        out[3] = to_float(&data[12]);
    }
    return 0;
}

int IMU_I2C_ReadVersion()
{
    uint8_t data[3];

    if (read_register(IMU_FUNC_VERSION, data, sizeof(data)) != 0) {
        return -1;
    }
    printf("Version:%u.%u.%u\r\n", data[0], data[1], data[2]);
    return 0;
}

int IMU_I2C_ReadAll(imu_measurement_t *out)
{
    if (out == NULL) {
        return -1;
    }
    if (IMU_I2C_ReadAccelerometer(out->accel) != 0) {
        return -1;
    }
    if (IMU_I2C_ReadGyroscope(out->gyro) != 0) {
        return -1;
    }
    if (IMU_I2C_ReadMagnetometer(out->mag) != 0) {
        return -1;
    }
    if (IMU_I2C_ReadQuaternion(out->quat) != 0) {
        return -1;
    }
    if (IMU_I2C_ReadEuler(out->euler) != 0) {
        return -1;
    }
    if (IMU_I2C_ReadBarometer(out->baro) != 0) {
        return -1;
    }
    return 0;
}
