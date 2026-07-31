#include "bsp_port_stepper42.h"

#include "bsp_port_config.h"
#include "bsp_port_delay.h"
#include "BSP/Drivers/Stepper42/stepper42.h"

#if BSP_USE_STEPPER42

#if !defined(STEPPER42_ENABLE_PORT) || !defined(STEPPER42_ENABLE_ENA_PIN) || \
    !defined(STEPPER42_DIR_PORT) || !defined(STEPPER42_DIR_DIR_PIN) || \
    !defined(STEPPER_PULSE_INST) || \
    !defined(STEPPER_PULSE_INST_INT_IRQN) || \
    !defined(GPIO_STEPPER_PULSE_C0_IDX)
#error "BSP_USE_STEPPER42 requires STEPPER42_ENABLE, STEPPER42_DIR, and STEPPER_PULSE symbols."
#endif

static bool period_is_valid(uint32_t period_us)
{
    return period_us > STEPPER42_PULSE_HIGH_US;
}

BspStepper42PortStatus bsp_port_stepper42_init_safe(void)
{
#if BSP_STEPPER42_ENABLE_ACTIVE_LOW
    DL_GPIO_setPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
#else
    DL_GPIO_clearPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
#endif
    DL_GPIO_clearPins(BSP_STEPPER42_DIR_PORT, BSP_STEPPER42_DIR_PIN);

    DL_TimerG_stopCounter(BSP_STEPPER42_PWM_INST);
    DL_Timer_disableShadowFeatures(BSP_STEPPER42_PWM_INST);
    DL_TimerG_setLoadValue(
        BSP_STEPPER42_PWM_INST,
        STEPPER42_PULSE_HIGH_US + STEPPER42_DEFAULT_INTERVAL_US - 1U);
    DL_TimerG_setCaptureCompareValue(
        BSP_STEPPER42_PWM_INST,
        STEPPER42_PULSE_HIGH_US,
        BSP_STEPPER42_PWM_CC_INDEX);
    DL_TimerG_enableShadowFeatures(BSP_STEPPER42_PWM_INST);
    DL_TimerG_enableInterrupt(
        BSP_STEPPER42_PWM_INST,
        DL_TIMER_INTERRUPT_CC0_UP_EVENT);
    (void)DL_TimerG_getPendingInterrupt(BSP_STEPPER42_PWM_INST);
    NVIC_ClearPendingIRQ(BSP_STEPPER42_PWM_IRQn);
    NVIC_SetPriority(
        BSP_STEPPER42_PWM_IRQn,
        BSP_STEPPER42_IRQ_PRIORITY);
    NVIC_EnableIRQ(BSP_STEPPER42_PWM_IRQn);
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_set_enabled(bool enabled)
{
#if BSP_STEPPER42_ENABLE_ACTIVE_LOW
    if (enabled) {
        DL_GPIO_clearPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
    } else {
        DL_GPIO_setPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
    }
#else
    if (enabled) {
        DL_GPIO_setPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
    } else {
        DL_GPIO_clearPins(BSP_STEPPER42_ENABLE_PORT, BSP_STEPPER42_ENA_PIN);
    }
#endif
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_set_direction(bool reverse)
{
    if (reverse) {
        DL_GPIO_setPins(BSP_STEPPER42_DIR_PORT, BSP_STEPPER42_DIR_PIN);
    } else {
        DL_GPIO_clearPins(BSP_STEPPER42_DIR_PORT, BSP_STEPPER42_DIR_PIN);
    }
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_start_pulses(uint32_t period_us)
{
    if (!period_is_valid(period_us)) {
        return BSP_STEPPER42_PORT_STATUS_ERROR;
    }

    DL_TimerG_stopCounter(BSP_STEPPER42_PWM_INST);
    DL_Timer_disableShadowFeatures(BSP_STEPPER42_PWM_INST);
    DL_TimerG_setLoadValue(BSP_STEPPER42_PWM_INST, period_us - 1U);
    /* Edge-aligned-up PWM is high from counter zero until this compare. */
    DL_TimerG_setCaptureCompareValue(
        BSP_STEPPER42_PWM_INST,
        STEPPER42_PULSE_HIGH_US,
        BSP_STEPPER42_PWM_CC_INDEX);
    DL_TimerG_setTimerCount(BSP_STEPPER42_PWM_INST, 0U);
    DL_TimerG_enableShadowFeatures(BSP_STEPPER42_PWM_INST);
    (void)DL_TimerG_getPendingInterrupt(BSP_STEPPER42_PWM_INST);
    NVIC_ClearPendingIRQ(BSP_STEPPER42_PWM_IRQn);
    DL_TimerG_startCounter(BSP_STEPPER42_PWM_INST);
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_update_period(uint32_t period_us)
{
    if (!period_is_valid(period_us)) {
        return BSP_STEPPER42_PORT_STATUS_ERROR;
    }

    DL_TimerG_setLoadValue(BSP_STEPPER42_PWM_INST, period_us - 1U);
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_stop_pulses(void)
{
    DL_TimerG_stopCounter(BSP_STEPPER42_PWM_INST);
    return BSP_STEPPER42_PORT_STATUS_OK;
}

bool bsp_port_stepper42_take_pulse_irq(void)
{
    return DL_TimerG_getPendingInterrupt(BSP_STEPPER42_PWM_INST) ==
        DL_TIMER_IIDX_CC0_UP;
}

void bsp_port_stepper42_delay_us(uint32_t delay_us)
{
    bsp_port_delay_us(delay_us);
}

#else

BspStepper42PortStatus bsp_port_stepper42_init_safe(void)
{
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

BspStepper42PortStatus bsp_port_stepper42_set_enabled(bool enabled)
{
    (void)enabled;
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

BspStepper42PortStatus bsp_port_stepper42_set_direction(bool reverse)
{
    (void)reverse;
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

BspStepper42PortStatus bsp_port_stepper42_start_pulses(uint32_t period_us)
{
    (void)period_us;
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

BspStepper42PortStatus bsp_port_stepper42_update_period(uint32_t period_us)
{
    (void)period_us;
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

BspStepper42PortStatus bsp_port_stepper42_stop_pulses(void)
{
    return BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
}

bool bsp_port_stepper42_take_pulse_irq(void)
{
    return false;
}

void bsp_port_stepper42_delay_us(uint32_t delay_us)
{
    (void)delay_us;
}

#endif
