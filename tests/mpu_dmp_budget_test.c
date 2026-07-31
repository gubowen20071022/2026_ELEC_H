#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/MPU6050/inv_mpu.h"
#include "BSP/Drivers/MPU6050/inv_mpu_dmp_motion_driver.h"
#include "BSP/Drivers/MPU6050/mpu6050.h"
#include "BSP/Port/MSPM0/bsp_port_delay.h"
#include "BSP/Port/MSPM0/bsp_port_time.h"

static unsigned int g_fifo_calls;

int MPU6050_WriteReg(uint8_t address,
                     uint8_t reg,
                     uint8_t length,
                     const uint8_t *data)
{
    (void)address;
    (void)reg;
    (void)length;
    (void)data;
    return 0;
}

int MPU6050_ReadData(uint8_t address,
                     uint8_t reg,
                     uint8_t length,
                     uint8_t *data)
{
    (void)address;
    (void)reg;
    (void)length;
    (void)data;
    return 0;
}

void bsp_port_delay_ms(uint32_t ms)
{
    (void)ms;
}

uint32_t bsp_port_time_ms(void)
{
    return 0U;
}

int dmp_load_motion_driver_firmware(void)
{
    return 0;
}

int dmp_set_fifo_rate(unsigned short rate)
{
    (void)rate;
    return 0;
}

int dmp_enable_feature(unsigned short mask)
{
    (void)mask;
    return 0;
}

int dmp_set_orientation(unsigned short orient)
{
    (void)orient;
    return 0;
}

int dmp_set_gyro_bias(long *bias)
{
    (void)bias;
    return 0;
}

int dmp_set_accel_bias(long *bias)
{
    (void)bias;
    return 0;
}

int dmp_read_fifo(short *gyro,
                  short *accel,
                  long *quat,
                  unsigned long *timestamp,
                  short *sensors,
                  unsigned char *more)
{
    (void)gyro;
    (void)accel;
    quat[0] = 1073741824L;
    quat[1] = 0L;
    quat[2] = 0L;
    quat[3] = 0L;
    *timestamp = 0UL;
    *sensors = INV_WXYZ_QUAT;
    *more = 1U;
    g_fifo_calls++;
    return 0;
}

int main(void)
{
    float pitch;
    float roll;
    float yaw;

    if (mpu_dmp_get_data(&pitch, &roll, &yaw) != 0U) {
        fputs("mpu_dmp_get_data rejected a valid quaternion\n", stderr);
        return 1;
    }
    if (g_fifo_calls != 2U) {
        fprintf(stderr,
                "DMP read monopolized the main loop: %u FIFO frames\n",
                g_fifo_calls);
        return 1;
    }

    puts("mpu_dmp_budget_test: PASS");
    return 0;
}
