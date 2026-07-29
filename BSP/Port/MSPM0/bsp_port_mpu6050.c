#include "bsp_port_mpu6050.h"

#include <stdbool.h>
#include <stddef.h>

#include "bsp_port_config.h"
#include "bsp_port_delay.h"

static void sda_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_MPU6050_SDA_IOMUX);
    DL_GPIO_clearPins(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SDA_PIN);
    DL_GPIO_enableOutput(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SDA_PIN);
}

static void sda_release(void)
{
    DL_GPIO_disableOutput(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SDA_PIN);
    DL_GPIO_initDigitalInput(BSP_MPU6050_SDA_IOMUX);
}

static void scl_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_MPU6050_SCL_IOMUX);
    DL_GPIO_clearPins(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SCL_PIN);
    DL_GPIO_enableOutput(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SCL_PIN);
}

static void scl_release(void)
{
    DL_GPIO_disableOutput(BSP_MPU6050_GPIO_PORT, BSP_MPU6050_SCL_PIN);
    DL_GPIO_initDigitalInput(BSP_MPU6050_SCL_IOMUX);
}

static bool sda_is_high(void)
{
    return (DL_GPIO_readPins(BSP_MPU6050_GPIO_PORT,
                             BSP_MPU6050_SDA_PIN) != 0U);
}

static void bus_start(void)
{
    sda_release();
    scl_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    sda_low();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    scl_low();
}

static void bus_stop(void)
{
    sda_low();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    scl_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    sda_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
}

static void write_bit(bool high)
{
    if (high) {
        sda_release();
    } else {
        sda_low();
    }
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    scl_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    scl_low();
}

static bool read_bit(void)
{
    bool high;

    sda_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    scl_release();
    bsp_port_delay_us(BSP_MPU6050_I2C_HALF_PERIOD_US);
    high = sda_is_high();
    scl_low();
    return high;
}

static bool write_byte(uint8_t value)
{
    uint8_t bit;

    for (bit = 0U; bit < 8U; bit++) {
        write_bit((value & 0x80U) != 0U);
        value <<= 1U;
    }
    return !read_bit();
}

static uint8_t read_byte(bool nack)
{
    uint8_t bit;
    uint8_t value = 0U;

    for (bit = 0U; bit < 8U; bit++) {
        value = (uint8_t)((value << 1U) | (read_bit() ? 1U : 0U));
    }
    write_bit(nack);
    return value;
}

void bsp_port_mpu6050_bus_init(void)
{
    sda_release();
    scl_release();
}

int bsp_port_mpu6050_write(uint8_t address, uint8_t reg,
                           uint8_t length, const uint8_t *data)
{
    uint8_t i;

    if ((length != 0U) && (data == NULL)) {
        return -1;
    }

    bus_start();
    if (!write_byte((uint8_t)(address << 1U)) || !write_byte(reg)) {
        bus_stop();
        return -1;
    }
    for (i = 0U; i < length; i++) {
        if (!write_byte(data[i])) {
            bus_stop();
            return -1;
        }
    }
    bus_stop();
    return 0;
}

int bsp_port_mpu6050_read(uint8_t address, uint8_t reg,
                          uint8_t length, uint8_t *data)
{
    uint8_t i;

    if ((length == 0U) || (data == NULL)) {
        return -1;
    }

    bus_start();
    if (!write_byte((uint8_t)(address << 1U)) || !write_byte(reg)) {
        bus_stop();
        return -1;
    }
    bus_start();
    if (!write_byte((uint8_t)((address << 1U) | 1U))) {
        bus_stop();
        return -1;
    }
    for (i = 0U; i < length; i++) {
        data[i] = read_byte(i == (uint8_t)(length - 1U));
    }
    bus_stop();
    return 0;
}
