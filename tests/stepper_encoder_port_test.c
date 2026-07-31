#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_stepper_encoder.h"
#include "ti_msp_dl_config.h"

GPTIMER_Regs g_test_timerg8 = { 8U };
GPTIMER_Regs g_test_timerg7 = { 7U };
GPIO_Regs g_test_gpio_a = { 1U };
static uint32_t g_qei_count;
static uint32_t g_pwm_count;
static uint32_t g_capture[2];
static uint32_t g_gpio_status;
static DL_TIMER_IIDX g_pending;
static DL_TIMER_QEI_DIRECTION g_direction;
static bool g_pwm_running;
static bool g_irq_disabled;

uint32_t DL_TimerG_getTimerCount(GPTIMER_Regs *timer)
{
    return (timer == TIMG8) ? g_qei_count : g_pwm_count;
}
void DL_TimerG_stopCounter(GPTIMER_Regs *timer)
{
    assert(timer == TIMG7);
    g_pwm_running = false;
}
void DL_TimerG_startCounter(GPTIMER_Regs *timer)
{
    assert(timer == TIMG7);
    g_pwm_running = true;
}
void DL_TimerG_setTimerCount(GPTIMER_Regs *timer, uint32_t value)
{
    assert(timer == TIMG7);
    g_pwm_count = value;
}
DL_TIMER_IIDX DL_TimerG_getPendingInterrupt(GPTIMER_Regs *timer)
{
    DL_TIMER_IIDX pending;

    assert(timer == TIMG7);
    pending = g_pending;
    g_pending = DL_TIMER_IIDX_ZERO;
    return pending;
}
uint32_t DL_TimerG_getCaptureCompareValue(
    GPTIMER_Regs *timer, uint32_t index)
{
    assert(timer == TIMG7);
    assert(index < 2U);
    return g_capture[index];
}
DL_TIMER_QEI_DIRECTION DL_TimerG_getQEIDirection(GPTIMER_Regs *timer)
{
    assert(timer == TIMG8);
    return g_direction;
}

void DL_GPIO_disableOutput(GPIO_Regs *port, uint32_t pin)
{
    assert(port == GPIOA);
    assert(pin == ENCODER_Z_Z_PIN);
}
void DL_GPIO_initDigitalInputFeatures(uint32_t iomux, uint32_t inversion,
    uint32_t resistor, uint32_t hysteresis, uint32_t wakeup)
{
    assert(iomux == ENCODER_Z_Z_IOMUX);
    assert(inversion == DL_GPIO_INVERSION_DISABLE);
    assert(resistor == DL_GPIO_RESISTOR_PULL_DOWN);
    assert(hysteresis == DL_GPIO_HYSTERESIS_ENABLE);
    assert(wakeup == DL_GPIO_WAKEUP_DISABLE);
}
void DL_GPIO_setLowerPinsPolarity(GPIO_Regs *port, uint32_t edge)
{
    assert(port == GPIOA);
    assert(edge == DL_GPIO_PIN_8_EDGE_RISE);
}
void DL_GPIO_clearInterruptStatus(GPIO_Regs *port, uint32_t pin)
{
    assert(port == GPIOA);
    g_gpio_status &= ~pin;
}
void DL_GPIO_enableInterrupt(GPIO_Regs *port, uint32_t pin)
{
    assert(port == GPIOA);
    assert(pin == ENCODER_Z_Z_PIN);
}
uint32_t DL_GPIO_getEnabledInterruptStatus(GPIO_Regs *port, uint32_t pin)
{
    assert(port == GPIOA);
    return g_gpio_status & pin;
}

void NVIC_SetPriority(IRQn_Type irqn, uint32_t priority)
{
    assert(((irqn == CAPTURE_0_INST_INT_IRQN) && (priority == 3U)) ||
           ((irqn == GPIO_MULTIPLE_GPIOA_INT_IRQN) && (priority == 1U)));
}
void NVIC_ClearPendingIRQ(IRQn_Type irqn) { (void)irqn; }
void NVIC_EnableIRQ(IRQn_Type irqn) { (void)irqn; }
uint32_t __get_PRIMASK(void) { return g_irq_disabled ? 1U : 0U; }
void __disable_irq(void) { g_irq_disabled = true; }
void __enable_irq(void) { g_irq_disabled = false; }

int main(void)
{
    BspStepperEncoderPwmEvent event;
    uint32_t capture;
    uint16_t initial;

    assert(!bsp_port_stepper_encoder_init(NULL));
    g_qei_count = 0x12345U;
    assert(bsp_port_stepper_encoder_init(&initial));
    assert(initial == 0x2345U);
    assert(g_pwm_running);
    assert(g_pwm_count == CAPTURE_0_INST_LOAD_VALUE);
    assert(bsp_port_stepper_encoder_read_count() == 0x2345U);

    g_direction = DL_TIMER_QEI_DIR_DOWN;
    assert(bsp_port_stepper_encoder_read_direction_sign() == -1);
    g_pending = DL_TIMER_IIDX_CC0_DN;
    g_capture[0] = 48000U;
    assert(bsp_port_stepper_encoder_take_pwm_event(&event, &capture));
    assert(event == BSP_STEPPER_ENCODER_PWM_EVENT_RISING);
    assert(capture == 48000U);
    g_pending = DL_TIMER_IIDX_CC1_DN;
    g_capture[1] = 49000U;
    assert(bsp_port_stepper_encoder_take_pwm_event(&event, &capture));
    assert(event == BSP_STEPPER_ENCODER_PWM_EVENT_FALLING);
    assert(capture == 49000U);
    assert(bsp_port_stepper_encoder_read_pwm_high_capture() == 49000U);

    g_gpio_status = ENCODER_Z_Z_PIN;
    assert(bsp_port_stepper_encoder_take_z_irq());
    assert(!bsp_port_stepper_encoder_take_z_irq());
    assert(bsp_port_stepper_encoder_get_pwm_load() == 49999U);

    assert(bsp_port_stepper_encoder_enter_critical() == 0U);
    assert(g_irq_disabled);
    bsp_port_stepper_encoder_exit_critical(0U);
    assert(!g_irq_disabled);
    puts("stepper_encoder_port_test: PASS");
    return 0;
}
