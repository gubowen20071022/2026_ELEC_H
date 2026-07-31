#include "bsp_port_encoder_sample_timer.h"

#include <limits.h>

#include "ti_msp_dl_config.h"

static volatile uint32_t g_pending_ticks;

static uint32_t enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    return primask;
}

static void exit_critical(uint32_t primask)
{
    if (primask == 0U) {
        __enable_irq();
    }
}

bool bsp_port_encoder_sample_timer_init(void)
{
    g_pending_ticks = 0U;
    NVIC_SetPriority(ENCODER_SAMPLE_TIMER_INST_INT_IRQN, 2U);
    NVIC_ClearPendingIRQ(ENCODER_SAMPLE_TIMER_INST_INT_IRQN);
    NVIC_EnableIRQ(ENCODER_SAMPLE_TIMER_INST_INT_IRQN);
    DL_TimerG_startCounter(ENCODER_SAMPLE_TIMER_INST);
    return true;
}

void bsp_port_encoder_sample_timer_reset(void)
{
    uint32_t primask = enter_critical();

    g_pending_ticks = 0U;
    exit_critical(primask);
}

uint32_t bsp_port_encoder_sample_timer_take_ticks(void)
{
    uint32_t ticks;
    uint32_t primask = enter_critical();

    ticks = g_pending_ticks;
    g_pending_ticks = 0U;
    exit_critical(primask);
    return ticks;
}

void bsp_port_encoder_sample_timer_irq_handler(void)
{
    if (DL_TimerG_getPendingInterrupt(ENCODER_SAMPLE_TIMER_INST) ==
        DL_TIMER_IIDX_ZERO) {
        if (g_pending_ticks != UINT32_MAX) {
            g_pending_ticks++;
        }
    }
}
