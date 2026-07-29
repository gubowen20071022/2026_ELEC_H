#ifndef BSP_PORT_MPU6050_H
#define BSP_PORT_MPU6050_H

#include <stdint.h>

void bsp_port_mpu6050_bus_init(void);
int bsp_port_mpu6050_write(uint8_t address, uint8_t reg,
                           uint8_t length, const uint8_t *data);
int bsp_port_mpu6050_read(uint8_t address, uint8_t reg,
                          uint8_t length, uint8_t *data);

#endif
