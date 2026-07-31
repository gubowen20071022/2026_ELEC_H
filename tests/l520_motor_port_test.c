#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_l520_motor.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_test_gpio_a;
GPIO_Regs g_test_gpio_b;
GPTIMER_Regs g_test_timer;
uint32_t g_test_output_iomux;
uint32_t g_test_output_enabled_a;
uint32_t g_test_output_enabled_b;
uint32_t g_test_gpio_level_a;
uint32_t g_test_gpio_level_b;
uint16_t g_test_compare[2];

int main(void)
{
    bsp_port_l520_motor_init_safe();
    if ((g_test_output_iomux != TB6612_STBY_PIN_4_IOMUX) ||
        ((g_test_output_enabled_b & TB6612_STBY_PIN_4_PIN) == 0U)) {
        fputs("PB18 STBY output was not initialized\n", stderr);
        return 1;
    }
    if ((g_test_gpio_level_b & TB6612_STBY_PIN_4_PIN) != 0U) {
        fputs("STBY was not low after safe initialization\n", stderr);
        return 1;
    }

    bsp_port_l520_motor_set_driver_enabled(true);
    if ((g_test_gpio_level_b & TB6612_STBY_PIN_4_PIN) == 0U) {
        fputs("STBY did not go high when motors were armed\n", stderr);
        return 1;
    }

    bsp_port_l520_motor_set_driver_enabled(false);
    if ((g_test_gpio_level_b & TB6612_STBY_PIN_4_PIN) != 0U) {
        fputs("STBY did not go low when motors were disarmed\n", stderr);
        return 1;
    }

    puts("l520_motor_port_test: PASS");
    return 0;
}
