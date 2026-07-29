/**
 * @file bsp_port_tm1650.c
 * @brief MSPM0 GPIO software two-wire port for TM1650.
 */

#include "bsp_port_tm1650.h"

#include <stdbool.h>

#include "bsp_port_config.h"
#include "bsp_port_delay.h"

#if BSP_USE_TM1650

#if !defined(TM1650_GPIO_PORT) || \
    !defined(TM1650_GPIO_I2C1_SCL0_PIN) || \
    !defined(TM1650_GPIO_I2C1_SDA0_PIN) || \
    !defined(TM1650_GPIO_I2C1_SCL0_IOMUX) || \
    !defined(TM1650_GPIO_I2C1_SDA0_IOMUX)
#error "BSP_USE_TM1650 requires the generated TM1650_GPIO SCL/SDA symbols."
#endif

#define TM1650_RECOVERY_CLOCKS 9U

static bool g_tm1650_bus_busy;

static void tm1650_delay(void)
{
    bsp_port_delay_us(BSP_TM1650_I2C_HALF_PERIOD_US);
}

static void tm1650_scl_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_TM1650_SCL_IOMUX);
    DL_GPIO_clearPins(BSP_TM1650_GPIO_PORT, BSP_TM1650_SCL_PIN);
    DL_GPIO_enableOutput(BSP_TM1650_GPIO_PORT, BSP_TM1650_SCL_PIN);
}

static void tm1650_scl_release(void)
{
    DL_GPIO_disableOutput(BSP_TM1650_GPIO_PORT, BSP_TM1650_SCL_PIN);
    DL_GPIO_initDigitalInput(BSP_TM1650_SCL_IOMUX);
}

static void tm1650_sda_low(void)
{
    DL_GPIO_initDigitalOutput(BSP_TM1650_SDA_IOMUX);
    DL_GPIO_clearPins(BSP_TM1650_GPIO_PORT, BSP_TM1650_SDA_PIN);
    DL_GPIO_enableOutput(BSP_TM1650_GPIO_PORT, BSP_TM1650_SDA_PIN);
}

static void tm1650_sda_release(void)
{
    DL_GPIO_disableOutput(BSP_TM1650_GPIO_PORT, BSP_TM1650_SDA_PIN);
    DL_GPIO_initDigitalInput(BSP_TM1650_SDA_IOMUX);
}

static bool tm1650_scl_is_high(void)
{
    return (DL_GPIO_readPins(BSP_TM1650_GPIO_PORT,
                             BSP_TM1650_SCL_PIN) != 0U);
}

static bool tm1650_sda_is_high(void)
{
    return (DL_GPIO_readPins(BSP_TM1650_GPIO_PORT,
                             BSP_TM1650_SDA_PIN) != 0U);
}

static bool tm1650_stop(void)
{
    tm1650_sda_low();
    tm1650_delay();
    tm1650_scl_release();
    tm1650_delay();
    if (!tm1650_scl_is_high()) {
        tm1650_sda_release();
        return false;
    }
    tm1650_sda_release();
    tm1650_delay();
    return true;
}

static BspTm1650PortStatus tm1650_recover_bus(void)
{
    uint8_t pulse;

    tm1650_sda_release();
    tm1650_scl_release();
    tm1650_delay();
    if (!tm1650_scl_is_high()) {
        return BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }
    if (tm1650_sda_is_high()) {
        return BSP_TM1650_PORT_STATUS_OK;
    }

    for (pulse = 0U; pulse < TM1650_RECOVERY_CLOCKS; pulse++) {
        tm1650_scl_low();
        tm1650_delay();
        tm1650_scl_release();
        tm1650_delay();
        if (!tm1650_scl_is_high()) {
            return BSP_TM1650_PORT_STATUS_BUS_STUCK;
        }
    }

    if (!tm1650_stop() || !tm1650_sda_is_high()) {
        return BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }
    return BSP_TM1650_PORT_STATUS_OK;
}

static BspTm1650PortStatus tm1650_start(void)
{
    tm1650_sda_release();
    tm1650_scl_release();
    tm1650_delay();
    if (!tm1650_scl_is_high() || !tm1650_sda_is_high()) {
        return BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }

    tm1650_sda_low();
    tm1650_delay();
    tm1650_scl_low();
    tm1650_delay();
    return BSP_TM1650_PORT_STATUS_OK;
}

static BspTm1650PortStatus tm1650_write_bit(bool high)
{
    if (high) {
        tm1650_sda_release();
    } else {
        tm1650_sda_low();
    }
    tm1650_delay();
    tm1650_scl_release();
    tm1650_delay();
    if (!tm1650_scl_is_high()) {
        tm1650_scl_low();
        return BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }
    tm1650_scl_low();
    tm1650_delay();
    return BSP_TM1650_PORT_STATUS_OK;
}

static BspTm1650PortStatus tm1650_write_byte(uint8_t value, bool *ack)
{
    BspTm1650PortStatus status;
    uint8_t bit;

    for (bit = 0U; bit < 8U; bit++) {
        status = tm1650_write_bit((value & 0x80U) != 0U);
        if (status != BSP_TM1650_PORT_STATUS_OK) {
            return status;
        }
        value <<= 1U;
    }

    tm1650_sda_release();
    tm1650_delay();
    tm1650_scl_release();
    tm1650_delay();
    if (!tm1650_scl_is_high()) {
        tm1650_scl_low();
        return BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }
    *ack = !tm1650_sda_is_high();
    tm1650_scl_low();
    tm1650_delay();
    return BSP_TM1650_PORT_STATUS_OK;
}

BspTm1650PortStatus bsp_port_tm1650_init(void)
{
    BspTm1650PortStatus status;

    if (g_tm1650_bus_busy) {
        return BSP_TM1650_PORT_STATUS_BUSY;
    }
    g_tm1650_bus_busy = true;

    /* Release first because SysConfig currently generates both pins high. */
    DL_GPIO_disableOutput(BSP_TM1650_GPIO_PORT,
                          BSP_TM1650_SCL_PIN | BSP_TM1650_SDA_PIN);
    DL_GPIO_clearPins(BSP_TM1650_GPIO_PORT,
                      BSP_TM1650_SCL_PIN | BSP_TM1650_SDA_PIN);
    tm1650_scl_release();
    tm1650_sda_release();
    status = tm1650_recover_bus();
    g_tm1650_bus_busy = false;
    return status;
}

BspTm1650PortStatus bsp_port_tm1650_write(uint8_t address_byte,
                                         uint8_t data)
{
    BspTm1650PortStatus status;
    bool ack;

    if (g_tm1650_bus_busy) {
        return BSP_TM1650_PORT_STATUS_BUSY;
    }
    g_tm1650_bus_busy = true;

    status = tm1650_start();
    if (status == BSP_TM1650_PORT_STATUS_OK) {
        status = tm1650_write_byte(address_byte, &ack);
        if ((status == BSP_TM1650_PORT_STATUS_OK) && !ack) {
            status = BSP_TM1650_PORT_STATUS_ADDRESS_NACK;
        }
    }
    if (status == BSP_TM1650_PORT_STATUS_OK) {
        status = tm1650_write_byte(data, &ack);
        if ((status == BSP_TM1650_PORT_STATUS_OK) && !ack) {
            status = BSP_TM1650_PORT_STATUS_DATA_NACK;
        }
    }
    if (!tm1650_stop()) {
        status = BSP_TM1650_PORT_STATUS_BUS_STUCK;
    }

    g_tm1650_bus_busy = false;
    return status;
}

#else

BspTm1650PortStatus bsp_port_tm1650_init(void)
{
    return BSP_TM1650_PORT_STATUS_NOT_CONFIGURED;
}

BspTm1650PortStatus bsp_port_tm1650_write(uint8_t address_byte,
                                         uint8_t data)
{
    (void)address_byte;
    (void)data;
    return BSP_TM1650_PORT_STATUS_NOT_CONFIGURED;
}

#endif
