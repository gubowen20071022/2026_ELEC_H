#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_wheel_encoder.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_test_gpio_a;
GPIO_Regs g_test_gpio_b;
TIMG_Regs g_test_encoder_sample_timer;
uint32_t g_test_gpio_a_level;
uint32_t g_test_gpio_b_level;
uint64_t g_test_input_iomux_mask;
uint32_t g_test_polarity_a;
uint32_t g_test_polarity_b;
uint32_t g_test_enabled_gpio_a;
uint32_t g_test_enabled_gpio_b;
uint32_t g_test_disabled_output_a;
uint32_t g_test_disabled_output_b;
uint32_t g_test_timer_pending_interrupt;
bool g_test_timer_started;
bool g_test_timer_irq_enabled;
uint32_t g_test_timer_irq_priority;

int main(void)
{
    uint8_t left_ab = 0U;
    uint8_t right_ab = 0U;

    if (!bsp_port_wheel_encoder_init()) {
        fputs("wheel encoder port init failed\n", stderr);
        return 1;
    }
    if ((g_test_input_iomux_mask &
         (UINT64_C(1) << IOMUX_PINCM45)) == 0U) {
        fputs("E1A PB19 input was not initialized\n", stderr);
        return 1;
    }
    if (g_test_polarity_b != DL_GPIO_PIN_19_EDGE_RISE) {
        fputs("E1A PB19 was not configured for rising edge only\n", stderr);
        return 1;
    }
    if (g_test_polarity_a != DL_GPIO_PIN_22_EDGE_RISE) {
        fputs("E2A PA22 was not configured for rising edge only\n", stderr);
        return 1;
    }
    if (g_test_enabled_gpio_b != DL_GPIO_PIN_19) {
        fputs("PB20 B phase must not enable an interrupt\n", stderr);
        return 1;
    }
    if (g_test_enabled_gpio_a != DL_GPIO_PIN_22) {
        fputs("PA21 B phase must not enable an interrupt\n", stderr);
        return 1;
    }
    if (g_test_disabled_output_b !=
        (DL_GPIO_PIN_19 | DL_GPIO_PIN_20)) {
        fputs("both GPIOB encoder pins must have output disabled\n", stderr);
        return 1;
    }
    if (g_test_disabled_output_a !=
        (DL_GPIO_PIN_21 | DL_GPIO_PIN_22)) {
        fputs("both GPIOA encoder pins must have output disabled\n", stderr);
        return 1;
    }

    g_test_gpio_b_level = DL_GPIO_PIN_19;
    bsp_port_wheel_encoder_read_levels(&left_ab, &right_ab);
    if (left_ab != 0x02U) {
        fputs("left encoder A level was not read from PB19\n", stderr);
        return 1;
    }

    puts("wheel_encoder_port_test: PASS");
    return 0;
}
