/**
 * @file bsp_port_tm1650.h
 * @brief TM1650 two-wire bus port contract.
 */

#ifndef BSP_PORT_TM1650_H
#define BSP_PORT_TM1650_H

#include <stdint.h>

typedef enum {
    BSP_TM1650_PORT_STATUS_OK = 0,
    BSP_TM1650_PORT_STATUS_NOT_CONFIGURED,
    BSP_TM1650_PORT_STATUS_BUS_STUCK,
    BSP_TM1650_PORT_STATUS_ADDRESS_NACK,
    BSP_TM1650_PORT_STATUS_DATA_NACK,
    BSP_TM1650_PORT_STATUS_BUSY,
    BSP_TM1650_PORT_STATUS_ERROR
} BspTm1650PortStatus;

BspTm1650PortStatus bsp_port_tm1650_init(void);

/** Write address and data bytes, checking the slave ACK after each byte. */
BspTm1650PortStatus bsp_port_tm1650_write(uint8_t address_byte,
                                         uint8_t data);

#endif /* BSP_PORT_TM1650_H */
