#include "mpu6050.h"

#include <stddef.h>

#include "bsp_port_delay.h"
#include "bsp_port_mpu6050.h"

#define MPU6050_REG_ACCEL_OUT     0x3BU
#define MPU6050_REG_TEMP_OUT      0x41U
#define MPU6050_REG_GYRO_OUT      0x43U
#define MPU6050_REG_PWR_MGMT_1    0x6BU
#define MPU6050_REG_WHO_AM_I      0x75U

int MPU6050_WriteReg(uint8_t address, uint8_t reg, uint8_t length,
                     const uint8_t *data)
{
    return bsp_port_mpu6050_write(address, reg, length, data);
}

int MPU6050_ReadData(uint8_t address, uint8_t reg, uint8_t length,
                     uint8_t *data)
{
    return bsp_port_mpu6050_read(address, reg, length, data);
}

int MPU6050_ReadID(uint8_t *device_id)
{
    if (device_id == NULL) {
        return -1;
    }
    return MPU6050_ReadData(MPU6050_I2C_ADDRESS, MPU6050_REG_WHO_AM_I,
                            1U, device_id);
}

int MPU6050_Init(void)
{
    uint8_t value = 0x80U;
    uint8_t id;

    bsp_port_mpu6050_bus_init();
    if (MPU6050_WriteReg(MPU6050_I2C_ADDRESS, MPU6050_REG_PWR_MGMT_1,
                         1U, &value) != 0) {
        return -1;
    }
    bsp_port_delay_ms(100U);
    value = 0x01U;
    if (MPU6050_WriteReg(MPU6050_I2C_ADDRESS, MPU6050_REG_PWR_MGMT_1,
                         1U, &value) != 0) {
        return -1;
    }
    if ((MPU6050_ReadID(&id) != 0) || (id != MPU6050_I2C_ADDRESS)) {
        return -1;
    }
    return 0;
}

static int read_vector(uint8_t reg, short vector[3])
{
    uint8_t data[6];
    uint8_t i;

    if (vector == NULL) {
        return -1;
    }
    if (MPU6050_ReadData(MPU6050_I2C_ADDRESS, reg, sizeof(data), data) != 0) {
        vector[0] = 0;
        vector[1] = 0;
        vector[2] = 0;
        return -1;
    }
    for (i = 0U; i < 3U; i++) {
        vector[i] = (short)(((uint16_t)data[i * 2U] << 8U) |
                            data[i * 2U + 1U]);
    }
    return 0;
}

int MPU6050_ReadGyro(short gyro[3])
{
    return read_vector(MPU6050_REG_GYRO_OUT, gyro);
}

int MPU6050_ReadAcc(short accel[3])
{
    return read_vector(MPU6050_REG_ACCEL_OUT, accel);
}

int MPU6050_ReadTemp(float *temperature_c)
{
    uint8_t data[2];
    short raw;

    if (temperature_c == NULL) {
        return -1;
    }
    if (MPU6050_ReadData(MPU6050_I2C_ADDRESS, MPU6050_REG_TEMP_OUT,
                         sizeof(data), data) != 0) {
        *temperature_c = 0.0f;
        return -1;
    }
    raw = (short)(((uint16_t)data[0] << 8U) | data[1]);
    *temperature_c = 36.53f + ((float)raw / 340.0f);
    return 0;
}
