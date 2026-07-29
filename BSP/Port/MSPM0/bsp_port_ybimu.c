#include "bsp_port_ybimu.h"

#include <stdbool.h>

#include "bsp_port_config.h"
#include "bsp_port_delay.h"

static void sda_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_YBIMU_SDA_IOMUX);
    DL_GPIO_clearPins(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SDA_PIN);
    DL_GPIO_enableOutput(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SDA_PIN);
}

static void sda_release(void)
{
    DL_GPIO_disableOutput(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SDA_PIN);
    DL_GPIO_initDigitalInput(BSP_YBIMU_SDA_IOMUX);
}

static void scl_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_YBIMU_SCL_IOMUX);
    DL_GPIO_clearPins(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SCL_PIN);
    DL_GPIO_enableOutput(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SCL_PIN);
}

static void scl_release(void)
{
    DL_GPIO_disableOutput(BSP_YBIMU_GPIO_PORT, BSP_YBIMU_SCL_PIN);
    DL_GPIO_initDigitalInput(BSP_YBIMU_SCL_IOMUX);
}

static bool sda_is_high(void)
{
    return (DL_GPIO_readPins(BSP_YBIMU_GPIO_PORT,
                             BSP_YBIMU_SDA_PIN) != 0U);
}

static void bus_start(void)
{
    sda_release();
    scl_release();
    bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
    sda_low();
    bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
    scl_low();
}

static void bus_stop(void)
{
    scl_low();
    sda_low();
    scl_release();
    bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
    sda_release();
    bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
}

static void write_bit(bool high)
{
    if (high) {
        sda_release();
    } else {
        sda_low();
    }
    bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
    scl_release();
    bsp_port_delay_us(BSP_YBIMU_CLOCK_DELAY_US);
    scl_low();
    bsp_port_delay_us(BSP_YBIMU_CLOCK_DELAY_US);
}

static bool wait_ack(void)
{
    uint8_t polls = BSP_YBIMU_ACK_POLL_COUNT;

    sda_release();
    scl_release();
    while ((polls > 0U) && sda_is_high()) {
        polls--;
        bsp_port_delay_us(BSP_YBIMU_EDGE_DELAY_US);
    }
    scl_low();
    return (polls != 0U);
}

static void write_byte(uint8_t value)
{
    uint8_t bit;

    for (bit = 0U; bit < 8U; bit++) {
        write_bit((value & 0x80U) != 0U);
        value <<= 1U;
    }
}

static uint8_t read_byte(void)
{
    uint8_t bit;
    uint8_t value = 0U;

    sda_release();
    for (bit = 0U; bit < 8U; bit++) {
        scl_low();
        bsp_port_delay_us(BSP_YBIMU_CLOCK_DELAY_US);
        scl_release();
        bsp_port_delay_us(BSP_YBIMU_CLOCK_DELAY_US);
        value = (uint8_t)((value << 1U) | (sda_is_high() ? 1U : 0U));
        bsp_port_delay_us(BSP_YBIMU_CLOCK_DELAY_US);
    }
    scl_low();
    return value;
}

static int send_byte_and_wait_ack(uint8_t value)
{
    write_byte(value);
    return wait_ack() ? 0 : -1;
}

int bsp_port_ybimu_write(uint8_t address, uint8_t reg,
                         uint8_t length, const uint8_t *data)
{
    uint16_t index;

    bus_start();
    if (send_byte_and_wait_ack((uint8_t)(address << 1U)) != 0) {
        bus_stop();
        return 1;
    }
    if (send_byte_and_wait_ack(reg) != 0) {
        bus_stop();
        return 2;
    }
    for (index = 0U; index < length; index++) {
        if (send_byte_and_wait_ack(data[index]) != 0) {
            bus_stop();
            return (int)(3U + index);
        }
    }
    bus_stop();
    return 0;
}

int bsp_port_ybimu_read(uint8_t address, uint8_t reg,
                        uint8_t length, uint8_t *data)
{
    uint8_t index;

    bus_start();
    if (send_byte_and_wait_ack((uint8_t)(address << 1U)) != 0) {
        bus_stop();
        return 1;
    }
    if (send_byte_and_wait_ack(reg) != 0) {
        bus_stop();
        return 2;
    }
    bus_start();
    if (send_byte_and_wait_ack((uint8_t)((address << 1U) | 1U)) != 0) {
        bus_stop();
        return 3;
    }
    for (index = 0U; index < (uint8_t)(length - 1U); index++) {
        data[index] = read_byte();
        write_bit(false);
    }
    data[index] = read_byte();
    write_bit(true);
    bus_stop();
    return 0;
}

void bsp_port_ybimu_delay_ms(uint32_t delay_ms)
{
    bsp_port_delay_ms(delay_ms);
}
