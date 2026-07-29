/**
 * @file mosfet_driver.c
 * @brief Safe on/off policy for a high-power MOSFET driver module.
 */

#include "mosfet_driver.h"

#include "mosfet_driver_config.h"
#include "../../Port/MSPM0/bsp_port_mosfet_driver.h"

static bool g_mosfet_driver_initialized = false;
static bool g_mosfet_driver_on = false;

bool MosfetDriver_Init(void)
{
    bsp_port_mosfet_driver_init_safe_off();
    g_mosfet_driver_on = false;
    g_mosfet_driver_initialized = true;
    return true;
}

bool MosfetDriver_SetEnabled(bool enabled)
{
    if (enabled && !g_mosfet_driver_initialized) {
        return false;
    }

    bsp_port_mosfet_driver_write(enabled);
    g_mosfet_driver_on = enabled;
    return true;
}

bool MosfetDriver_On(void)
{
    return MosfetDriver_SetEnabled(true);
}

bool MosfetDriver_Off(void)
{
    return MosfetDriver_SetEnabled(false);
}

bool MosfetDriver_Toggle(void)
{
    if (!g_mosfet_driver_initialized) {
        return false;
    }

    return MosfetDriver_SetEnabled(!g_mosfet_driver_on);
}

bool MosfetDriver_IsOn(void)
{
    return g_mosfet_driver_on;
}

bool MosfetDriver_IsInitialized(void)
{
    return g_mosfet_driver_initialized;
}
