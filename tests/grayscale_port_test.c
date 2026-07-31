#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_gpio.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_test_grayscale_gpio;
uint32_t g_test_grayscale_level;

int main(void)
{
    g_test_grayscale_level = 0U;
    if (bsp_port_grayscale_read_out() != 0U) {
        fputs("black low level was not returned as logical 0\n", stderr);
        return 1;
    }

    g_test_grayscale_level = GrayS_PIN_3_PIN;
    if (bsp_port_grayscale_read_out() != 1U) {
        fputs("white high level was not returned as logical 1\n", stderr);
        return 1;
    }

    puts("grayscale_port_test: PASS");
    return 0;
}
