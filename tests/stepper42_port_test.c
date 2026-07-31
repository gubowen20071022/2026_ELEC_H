#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Port/MSPM0/bsp_port_stepper42.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_test_gpio_a = { 0U };
GPIO_Regs g_test_gpio_b = { 1U };
GPTIMER_Regs g_test_timerg6 = { 6U };

static uint32_t g_gpio_a_state;
static uint32_t g_gpio_b_state;
static uint32_t g_load_value;
static uint32_t g_compare_value;
static uint32_t g_timer_count;
static uint32_t g_interrupt_mask;
static DL_TIMER_IIDX g_pending_interrupt;
static bool g_timer_running;
static bool g_shadow_enabled;
static bool g_nvic_pending_cleared;
static bool g_nvic_enabled;
static uint32_t g_nvic_priority;

void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_gpio_a_state |= pins;
    } else {
        assert(port == GPIOB);
        g_gpio_b_state |= pins;
    }
}

void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_gpio_a_state &= ~pins;
    } else {
        assert(port == GPIOB);
        g_gpio_b_state &= ~pins;
    }
}

void DL_TimerG_setLoadValue(GPTIMER_Regs *timer, uint32_t value)
{
    assert(timer == TIMG6);
    g_load_value = value;
}

void DL_TimerG_setCaptureCompareValue(
    GPTIMER_Regs *timer,
    uint32_t value,
    uint32_t cc_index)
{
    assert(timer == TIMG6);
    assert(cc_index == DL_TIMER_CC_0_INDEX);
    g_compare_value = value;
}

void DL_TimerG_setTimerCount(GPTIMER_Regs *timer, uint32_t value)
{
    assert(timer == TIMG6);
    g_timer_count = value;
}

void DL_TimerG_startCounter(GPTIMER_Regs *timer)
{
    assert(timer == TIMG6);
    g_timer_running = true;
}

void DL_TimerG_stopCounter(GPTIMER_Regs *timer)
{
    assert(timer == TIMG6);
    g_timer_running = false;
}

void DL_TimerG_enableInterrupt(GPTIMER_Regs *timer, uint32_t mask)
{
    assert(timer == TIMG6);
    g_interrupt_mask |= mask;
}

void DL_TimerG_enableShadowFeatures(GPTIMER_Regs *timer)
{
    assert(timer == TIMG6);
    g_shadow_enabled = true;
}

void DL_Timer_disableShadowFeatures(GPTIMER_Regs *timer)
{
    assert(timer == TIMG6);
    g_shadow_enabled = false;
}

DL_TIMER_IIDX DL_TimerG_getPendingInterrupt(GPTIMER_Regs *timer)
{
    DL_TIMER_IIDX pending;

    assert(timer == TIMG6);
    pending = g_pending_interrupt;
    g_pending_interrupt = DL_TIMER_IIDX_ZERO;
    return pending;
}

void NVIC_ClearPendingIRQ(IRQn_Type irqn)
{
    assert(irqn == STEPPER_PULSE_INST_INT_IRQN);
    g_nvic_pending_cleared = true;
}

void NVIC_EnableIRQ(IRQn_Type irqn)
{
    assert(irqn == STEPPER_PULSE_INST_INT_IRQN);
    g_nvic_enabled = true;
}

void NVIC_SetPriority(IRQn_Type irqn, uint32_t priority)
{
    assert(irqn == STEPPER_PULSE_INST_INT_IRQN);
    g_nvic_priority = priority;
}

void bsp_port_delay_us(uint32_t delay_us)
{
    (void)delay_us;
}

static void reset_fake_hardware(void)
{
    g_gpio_a_state = 0U;
    g_gpio_b_state = 0xFFFFFFFFU;
    g_load_value = 0U;
    g_compare_value = 0U;
    g_timer_count = UINT32_MAX;
    g_interrupt_mask = 0U;
    g_pending_interrupt = DL_TIMER_IIDX_ZERO;
    g_timer_running = true;
    g_shadow_enabled = false;
    g_nvic_pending_cleared = false;
    g_nvic_enabled = false;
    g_nvic_priority = UINT32_MAX;
}

static void test_safe_init_and_control_lines(void)
{
    reset_fake_hardware();
    assert(bsp_port_stepper42_init_safe() ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert((g_gpio_a_state & DL_GPIO_PIN_28) != 0U);
    assert((g_gpio_b_state & DL_GPIO_PIN_7) == 0U);
    assert(!g_timer_running);
    assert(g_load_value == 1009U);
    assert(g_compare_value == STEPPER42_PULSE_HIGH_US);
    assert((g_interrupt_mask & DL_TIMER_INTERRUPT_CC0_UP_EVENT) != 0U);
    assert(g_shadow_enabled);
    assert(g_nvic_pending_cleared);
    assert(g_nvic_enabled);
    assert(g_nvic_priority == 2U);

    assert(bsp_port_stepper42_set_enabled(true) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert((g_gpio_a_state & DL_GPIO_PIN_28) == 0U);
    assert(bsp_port_stepper42_set_enabled(false) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert((g_gpio_a_state & DL_GPIO_PIN_28) != 0U);

    assert(bsp_port_stepper42_set_direction(true) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert((g_gpio_b_state & DL_GPIO_PIN_7) != 0U);
    assert(bsp_port_stepper42_set_direction(false) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert((g_gpio_b_state & DL_GPIO_PIN_7) == 0U);
}

static void test_pwm_start_update_stop_and_irq(void)
{
    reset_fake_hardware();
    g_pending_interrupt = DL_TIMER_IIDX_CC0_UP;
    assert(bsp_port_stepper42_start_pulses(810U) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert(g_timer_running);
    assert(g_load_value == 809U);
    assert(g_compare_value == STEPPER42_PULSE_HIGH_US);
    assert(g_timer_count == 0U);
    assert(g_pending_interrupt == DL_TIMER_IIDX_ZERO);

    assert(bsp_port_stepper42_update_period(1600U) ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert(g_load_value == 1599U);
    assert(bsp_port_stepper42_update_period(STEPPER42_PULSE_HIGH_US) ==
           BSP_STEPPER42_PORT_STATUS_ERROR);

    g_pending_interrupt = DL_TIMER_IIDX_CC0_UP;
    assert(bsp_port_stepper42_take_pulse_irq());
    assert(!bsp_port_stepper42_take_pulse_irq());
    assert(bsp_port_stepper42_stop_pulses() ==
           BSP_STEPPER42_PORT_STATUS_OK);
    assert(!g_timer_running);
}

int main(void)
{
    test_safe_init_and_control_lines();
    test_pwm_start_update_stop_and_irq();
    puts("stepper42_port_test: PASS");
    return 0;
}
