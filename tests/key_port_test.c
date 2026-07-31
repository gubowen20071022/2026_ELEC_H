#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_key.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_test_gpio_a;
uint32_t g_test_key_raw_level;
uint32_t g_test_key_resistor;

int main(void)
{
    bsp_port_key_init();
    if (g_test_key_resistor != DL_GPIO_RESISTOR_PULL_UP) {
        fputs("K1 pull-up was not configured\n", stderr);
        return 1;
    }

    g_test_key_raw_level = KEY_K1_PIN_7_PIN;
    if (bsp_port_key_is_pressed(0U)) {
        fputs("released high level was treated as pressed\n", stderr);
        return 1;
    }

    g_test_key_raw_level = 0U;
    if (!bsp_port_key_is_pressed(0U)) {
        fputs("pressed low level was treated as released\n", stderr);
        return 1;
    }

    puts("key_port_test: PASS");
    return 0;
}
