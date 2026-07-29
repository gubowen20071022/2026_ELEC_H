#ifndef IMU_I2C_DRIVER_H
#define IMU_I2C_DRIVER_H

#include <stdint.h>

#define IMU_FUNC_VERSION        0x01U
#define IMU_FUNC_RAW_ACCEL      0x04U
#define IMU_FUNC_RAW_GYRO       0x0AU
#define IMU_FUNC_RAW_MAG        0x10U
#define IMU_FUNC_QUAT           0x16U
#define IMU_FUNC_EULER          0x26U
#define IMU_FUNC_BARO           0x32U
#define IMU_FUNC_CALIB_IMU      0x70U
#define IMU_FUNC_CALIB_MAG      0x71U
#define IMU_FUNC_CALIB_BARO     0x72U
#define IMU_FUNC_CALIB_TEMP     0x73U
#define IMU_FUNC_REQUEST_DATA   0x80U
#define IMU_FUNC_RETURN_STATE   0x81U
#define IMU_FUNC_RESET_FLASH    0xA0U
#define IMU_FUNC_REBOOT_DEVICE  0xA1U

typedef struct {
    float accel[3];
    float gyro[3];
    float mag[3];
    float quat[4];
    float euler[3];
    float baro[4];
    char version[8];
} imu_measurement_t;

int IMU_ReadBytes(uint8_t dev_addr, uint8_t reg_addr,
                  uint8_t *buf, uint16_t len);
int IMU_WriteBytes(uint8_t dev_addr, uint8_t reg_addr,
                   const uint8_t *buf, uint16_t len);

int IMU_I2C_SendCommand(uint8_t function, uint16_t value);
int IMU_I2C_ReadAccelerometer(float out[3]);
int IMU_I2C_ReadGyroscope(float out[3]);
int IMU_I2C_ReadMagnetometer(float out[3]);
int IMU_I2C_ReadQuaternion(float out[4]);
int IMU_I2C_ReadEuler(float out[3]);
int IMU_I2C_ReadBarometer(float out[4]);
int IMU_I2C_ReadVersion();
int IMU_I2C_ReadAll(imu_measurement_t *out);

int IMU_I2C_CalibrationImu(void);
int IMU_I2C_CalibrationMag(void);
int IMU_I2C_CalibrationTemp(float now_temperature);

#endif
