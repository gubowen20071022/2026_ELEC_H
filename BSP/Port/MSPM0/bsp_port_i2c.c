#include "bsp_port_i2c.h"

#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

#define BSP_I2C_TIMEOUT_COUNT 100000U
#define BSP_I2C_MAX_PAYLOAD   31U

static int wait_until_idle(void)
{
    uint32_t timeout = BSP_I2C_TIMEOUT_COUNT;

    while ((DL_I2C_getControllerStatus(BSP_OLED_I2C_INST) &
            DL_I2C_CONTROLLER_STATUS_IDLE) == 0U) {
        if (--timeout == 0U) {
            return -1;
        }
    }
    return 0;
}

static int wait_while_busy(void)
{
    uint32_t timeout = BSP_I2C_TIMEOUT_COUNT;

    while ((DL_I2C_getControllerStatus(BSP_OLED_I2C_INST) &
            DL_I2C_CONTROLLER_STATUS_BUSY_BUS) != 0U) {
        if (--timeout == 0U) {
            return -1;
        }
    }
    return 0;
}

static int write_packet(uint8_t device_address,
                        const uint8_t *packet,
                        uint8_t length)
{
    if ((packet == 0) || (length == 0U) || (wait_until_idle() != 0)) {
        return -1;
    }

    DL_I2C_fillControllerTXFIFO(BSP_OLED_I2C_INST, packet, length);
    DL_I2C_startControllerTransfer(
        BSP_OLED_I2C_INST, device_address,
        DL_I2C_CONTROLLER_DIRECTION_TX, length);
    if (wait_while_busy() != 0) {
        return -1;
    }
    if ((DL_I2C_getControllerStatus(BSP_OLED_I2C_INST) &
         DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
        return -1;
    }
    return 0;
}

int bsp_port_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    uint8_t packet[2] = {reg_addr, data};
    return write_packet(dev_addr, packet, 2U);
}

int bsp_port_i2c_write_multi(uint8_t dev_addr, uint8_t reg_addr,
                             const uint8_t *data, uint8_t len)
{
    uint8_t packet[BSP_I2C_MAX_PAYLOAD + 1U];

    if ((data == 0) || (len == 0U) || (len > BSP_I2C_MAX_PAYLOAD)) {
        return -1;
    }

    packet[0] = reg_addr;
    for (uint8_t index = 0U; index < len; index++) {
        packet[index + 1U] = data[index];
    }
    return write_packet(dev_addr, packet, (uint8_t)(len + 1U));
}
