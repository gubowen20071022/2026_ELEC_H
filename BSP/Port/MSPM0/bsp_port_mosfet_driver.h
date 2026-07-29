/**
 * @file bsp_port_mosfet_driver.h
 * @brief MSPM0 GPIO adaptation for the high-power MOSFET driver module.
 */

#ifndef BSP_PORT_MOSFET_DRIVER_H
#define BSP_PORT_MOSFET_DRIVER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Clear the output latch before enabling PB2 as an output. */
void bsp_port_mosfet_driver_init_safe_off(void);

/** Drive the physical IO/PWM control signal high or low. */
void bsp_port_mosfet_driver_write(bool high);

#ifdef __cplusplus
}
#endif

#endif /* BSP_PORT_MOSFET_DRIVER_H */
