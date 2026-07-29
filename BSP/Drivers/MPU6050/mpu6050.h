#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>

#define MPU6050_I2C_ADDRESS 0x68U

int MPU6050_WriteReg(uint8_t address, uint8_t reg, uint8_t length,
                     const uint8_t *data);
int MPU6050_ReadData(uint8_t address, uint8_t reg, uint8_t length,
                     uint8_t *data);
int MPU6050_Init(void);
int MPU6050_ReadGyro(short gyro[3]);
int MPU6050_ReadAcc(short accel[3]);
int MPU6050_ReadTemp(float *temperature_c);
int MPU6050_ReadID(uint8_t *device_id);

#endif
