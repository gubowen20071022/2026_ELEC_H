#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_encoder_sample_timer.h"
#include "ti_msp_dl_config.h"

TIMG_Regs g_test_encoder_sample_timer;
uint32_t g_test_timer_pending_interrupt;
bool g_test_timer_started;
bool g_test_timer_irq_enabled;
uint32_t g_test_timer_irq_priority;

int main(void)
{
    assert(bsp_port_encoder_sample_timer_init());
    assert(g_test_timer_started);
    assert(g_test_timer_irq_enabled);
    assert(g_test_timer_irq_priority == 2U);
    assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);

    g_test_timer_pending_interrupt = DL_TIMER_IIDX_ZERO;
    bsp_port_encoder_sample_timer_irq_handler();
    bsp_port_encoder_sample_timer_irq_handler();
    assert(bsp_port_encoder_sample_timer_take_ticks() == 2U);
    assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);

    bsp_port_encoder_sample_timer_irq_handler();
    bsp_port_encoder_sample_timer_reset();
    assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);

    g_test_timer_pending_interrupt = DL_TIMER_IIDX_NONE;
    bsp_port_encoder_sample_timer_irq_handler();
    assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);

    puts("encoder_sample_timer_port_test: PASS");
    return 0;
}
