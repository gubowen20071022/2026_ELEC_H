#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "BSP/Drivers/MosfetDriver/mosfet_driver.h"

static unsigned int g_port_init_count;
static unsigned int g_port_write_count;
static bool g_physical_high;

void bsp_port_mosfet_driver_init_safe_off(void)
{
    g_port_init_count++;
    g_physical_high = false;
}

void bsp_port_mosfet_driver_write(bool high)
{
    g_port_write_count++;
    g_physical_high = high;
}

int main(void)
{
    assert(!MosfetDriver_IsInitialized());
    assert(!MosfetDriver_IsOn());

    /* An accidental pre-init on request must not touch the output. */
    assert(!MosfetDriver_On());
    assert(g_port_write_count == 0U);

    /* Off is always accepted as a fail-safe command. */
    assert(MosfetDriver_Off());
    assert(!g_physical_high);
    assert(g_port_write_count == 1U);

    assert(MosfetDriver_Init());
    assert(g_port_init_count == 1U);
    assert(MosfetDriver_IsInitialized());
    assert(!MosfetDriver_IsOn());
    assert(!g_physical_high);

    assert(MosfetDriver_On());
    assert(MosfetDriver_IsOn());
    assert(g_physical_high);

    assert(MosfetDriver_Toggle());
    assert(!MosfetDriver_IsOn());
    assert(!g_physical_high);

    assert(MosfetDriver_SetEnabled(true));
    assert(MosfetDriver_IsOn());
    assert(g_physical_high);

    assert(MosfetDriver_Off());
    assert(!MosfetDriver_IsOn());
    assert(!g_physical_high);

    /* Reinitialization must return a previously-on output to off. */
    assert(MosfetDriver_On());
    assert(MosfetDriver_Init());
    assert(g_port_init_count == 2U);
    assert(!MosfetDriver_IsOn());
    assert(!g_physical_high);

    puts("mosfet_driver_test: PASS");
    return 0;
}
