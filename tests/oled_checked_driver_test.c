#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/OLED_SSD1306/OLED.h"

static uint32_t g_write_count;
static uint32_t g_fail_on_write;
static uint32_t g_delay_cycles;

void delay_cycles(uint32_t cycles)
{
    g_delay_cycles = cycles;
}

int bsp_port_i2c_write_byte(uint8_t dev_addr, uint8_t control,
                            uint8_t data)
{
    (void)data;
    assert(dev_addr == 0x3CU);
    assert((control == 0x00U) || (control == 0x40U));

    g_write_count++;
    return ((g_fail_on_write != 0U) &&
            (g_write_count == g_fail_on_write)) ? -1 : 0;
}

static void reset_bus(uint32_t fail_on_write)
{
    g_write_count = 0U;
    g_fail_on_write = fail_on_write;
    g_delay_cycles = 0U;
}

int main(void)
{
    static const unsigned char text[] = "A";
    static const unsigned char invalid_text[] = {127U, 0U};

    reset_bus(0U);
    assert(OLED_InitChecked());
    assert(g_delay_cycles == 16000000U);
    assert(g_write_count == 28U);

    reset_bus(4U);
    assert(!OLED_InitChecked());
    assert(g_write_count == 4U);

    reset_bus(5U);
    assert(!OLED_ClearChecked());
    assert(g_write_count == 5U);

    reset_bus(0U);
    assert(OLED_ShowStrChecked(0U, 0U, text, 1U));
    assert(g_write_count == 9U);

    reset_bus(5U);
    assert(!OLED_ShowStrChecked(0U, 0U, text, 1U));
    assert(g_write_count == 5U);

    reset_bus(0U);
    assert(!OLED_ShowStrChecked(0U, 0U, invalid_text, 1U));
    assert(g_write_count == 0U);

    puts("oled_checked_driver_test: PASS");
    return 0;
}
