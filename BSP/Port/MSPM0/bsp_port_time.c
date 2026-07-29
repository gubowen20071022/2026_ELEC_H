#include "bsp_port_time.h"

#include "ti_msp_dl_config.h"

static volatile uint32_t g_bsp_time_ms;

void bsp_port_time_init(void)
{
    g_bsp_time_ms = 0U;
    DL_SYSTICK_disable();
    DL_SYSTICK_init(CPUCLK_FREQ / 1000U);
    NVIC_SetPriority(SysTick_IRQn, 3U);
    DL_SYSTICK_enableInterrupt();
    DL_SYSTICK_enable();
}

uint32_t bsp_port_time_ms(void)
{
    return g_bsp_time_ms;
}

void bsp_port_time_systick_irq_handler(void)
{
    g_bsp_time_ms++;
}
