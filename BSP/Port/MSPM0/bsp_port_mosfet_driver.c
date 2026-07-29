/**
 * @file bsp_port_mosfet_driver.c
 * @brief MSPM0 GPIO adaptation for the high-power MOSFET driver module.
 */

#include "bsp_port_mosfet_driver.h"

#include "bsp_port_config.h"

#if BSP_USE_MOSFET_DRIVER
#if !defined(MOSFET_DRIVER_PORT) || !defined(MOSFET_DRIVER_PIN_10_PIN)
#error "MOSFET driver requires the generated MOSFET_DRIVER/PIN_10 GPIO symbols."
#endif

void bsp_port_mosfet_driver_init_safe_off(void)
{
    /*
     * SYSCFG_DL_init() owns pinmux configuration. Reassert low before output
     * enable so repeated driver initialization also returns to a safe state.
     */
    DL_GPIO_clearPins(BSP_MOSFET_DRIVER_PORT, BSP_MOSFET_DRIVER_PIN);
    DL_GPIO_enableOutput(BSP_MOSFET_DRIVER_PORT, BSP_MOSFET_DRIVER_PIN);
}

void bsp_port_mosfet_driver_write(bool high)
{
    if (high) {
        DL_GPIO_setPins(BSP_MOSFET_DRIVER_PORT, BSP_MOSFET_DRIVER_PIN);
    } else {
        DL_GPIO_clearPins(BSP_MOSFET_DRIVER_PORT, BSP_MOSFET_DRIVER_PIN);
    }
}
#else
void bsp_port_mosfet_driver_init_safe_off(void)
{
    /* Disabled until PB2 is assigned explicitly for this module. */
}

void bsp_port_mosfet_driver_write(bool high)
{
    (void)high;
}
#endif
