#include "bsp_port_stepper_encoder.h"

#include <stddef.h>

#include "bsp_port_config.h"

#if BSP_USE_STEPPER_ENCODER_QEI

#if !defined(STEPPER_ENCODER_QEI_INST) || \
    !defined(GPIO_STEPPER_ENCODER_QEI_PHA_PIN) || \
    !defined(GPIO_STEPPER_ENCODER_QEI_PHB_PIN) || \
    !defined(CAPTURE_0_INST) || !defined(CAPTURE_0_INST_LOAD_VALUE) || \
    !defined(GPIO_CAPTURE_0_C1_PIN) || !defined(ENCODER_Z_Z_PIN)
#error "Stepper encoder requires QEI, CAPTURE_0, and ENCODER_Z SysConfig symbols."
#endif

bool bsp_port_stepper_encoder_init(uint16_t *initial_count)
{
    if (initial_count == NULL) {
        return false;
    }

    *initial_count = (uint16_t)DL_TimerG_getTimerCount(
        BSP_STEPPER_ENCODER_QEI_INST);

    DL_TimerG_stopCounter(BSP_STEPPER_ENCODER_PWM_INST);
    DL_TimerG_setTimerCount(BSP_STEPPER_ENCODER_PWM_INST,
                            BSP_STEPPER_ENCODER_PWM_LOAD);
    (void)DL_TimerG_getPendingInterrupt(BSP_STEPPER_ENCODER_PWM_INST);
    NVIC_SetPriority(BSP_STEPPER_ENCODER_PWM_IRQn,
                     BSP_STEPPER_ENCODER_PWM_IRQ_PRIORITY);
    NVIC_ClearPendingIRQ(BSP_STEPPER_ENCODER_PWM_IRQn);
    NVIC_EnableIRQ(BSP_STEPPER_ENCODER_PWM_IRQn);
    DL_TimerG_startCounter(BSP_STEPPER_ENCODER_PWM_INST);

    DL_GPIO_disableOutput(BSP_STEPPER_ENCODER_Z_PORT,
                          BSP_STEPPER_ENCODER_Z_PIN);
    DL_GPIO_initDigitalInputFeatures(
        BSP_STEPPER_ENCODER_Z_IOMUX,
        DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_PULL_DOWN,
        DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_setLowerPinsPolarity(
        BSP_STEPPER_ENCODER_Z_PORT, BSP_STEPPER_ENCODER_Z_EDGE);
    DL_GPIO_clearInterruptStatus(BSP_STEPPER_ENCODER_Z_PORT,
                                 BSP_STEPPER_ENCODER_Z_PIN);
    DL_GPIO_enableInterrupt(BSP_STEPPER_ENCODER_Z_PORT,
                            BSP_STEPPER_ENCODER_Z_PIN);
    NVIC_SetPriority(BSP_STEPPER_ENCODER_Z_IRQn,
                     BSP_STEPPER_ENCODER_Z_IRQ_PRIORITY);
    NVIC_ClearPendingIRQ(BSP_STEPPER_ENCODER_Z_IRQn);
    NVIC_EnableIRQ(BSP_STEPPER_ENCODER_Z_IRQn);
    return true;
}

uint16_t bsp_port_stepper_encoder_read_count(void)
{
    return (uint16_t)DL_TimerG_getTimerCount(
        BSP_STEPPER_ENCODER_QEI_INST);
}

int8_t bsp_port_stepper_encoder_read_direction_sign(void)
{
    return (DL_TimerG_getQEIDirection(BSP_STEPPER_ENCODER_QEI_INST) ==
            DL_TIMER_QEI_DIR_DOWN) ? -1 : 1;
}

bool bsp_port_stepper_encoder_take_pwm_event(
    BspStepperEncoderPwmEvent *event, uint32_t *capture_count)
{
    DL_TIMER_IIDX pending;

    if ((event == NULL) || (capture_count == NULL)) {
        return false;
    }

    pending = DL_TimerG_getPendingInterrupt(BSP_STEPPER_ENCODER_PWM_INST);
    if (pending == DL_TIMERG_IIDX_CC0_DN) {
        *event = BSP_STEPPER_ENCODER_PWM_EVENT_RISING;
        *capture_count = DL_TimerG_getCaptureCompareValue(
            BSP_STEPPER_ENCODER_PWM_INST, DL_TIMER_CC_0_INDEX);
        return true;
    }
    if (pending == DL_TIMERG_IIDX_CC1_DN) {
        *event = BSP_STEPPER_ENCODER_PWM_EVENT_FALLING;
        *capture_count = DL_TimerG_getCaptureCompareValue(
            BSP_STEPPER_ENCODER_PWM_INST, DL_TIMER_CC_1_INDEX);
        return true;
    }

    *event = BSP_STEPPER_ENCODER_PWM_EVENT_NONE;
    *capture_count = 0U;
    return false;
}

uint32_t bsp_port_stepper_encoder_read_pwm_high_capture(void)
{
    return DL_TimerG_getCaptureCompareValue(
        BSP_STEPPER_ENCODER_PWM_INST, DL_TIMER_CC_1_INDEX);
}

void bsp_port_stepper_encoder_reload_pwm_counter(void)
{
    DL_TimerG_setTimerCount(BSP_STEPPER_ENCODER_PWM_INST,
                            BSP_STEPPER_ENCODER_PWM_LOAD);
}

uint32_t bsp_port_stepper_encoder_get_pwm_load(void)
{
    return BSP_STEPPER_ENCODER_PWM_LOAD;
}

bool bsp_port_stepper_encoder_take_z_irq(void)
{
    uint32_t status = DL_GPIO_getEnabledInterruptStatus(
        BSP_STEPPER_ENCODER_Z_PORT, BSP_STEPPER_ENCODER_Z_PIN);

    if ((status & BSP_STEPPER_ENCODER_Z_PIN) == 0U) {
        return false;
    }
    DL_GPIO_clearInterruptStatus(BSP_STEPPER_ENCODER_Z_PORT,
                                 BSP_STEPPER_ENCODER_Z_PIN);
    return true;
}

uint32_t bsp_port_stepper_encoder_enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    return primask;
}

void bsp_port_stepper_encoder_exit_critical(uint32_t key)
{
    if (key == 0U) {
        __enable_irq();
    }
}

#else

bool bsp_port_stepper_encoder_init(uint16_t *initial_count)
{
    (void)initial_count;
    return false;
}

uint16_t bsp_port_stepper_encoder_read_count(void)
{
    return 0U;
}

int8_t bsp_port_stepper_encoder_read_direction_sign(void)
{
    return 1;
}

bool bsp_port_stepper_encoder_take_pwm_event(
    BspStepperEncoderPwmEvent *event, uint32_t *capture_count)
{
    (void)event;
    (void)capture_count;
    return false;
}

uint32_t bsp_port_stepper_encoder_read_pwm_high_capture(void)
{
    return 0U;
}

void bsp_port_stepper_encoder_reload_pwm_counter(void)
{
}

uint32_t bsp_port_stepper_encoder_get_pwm_load(void)
{
    return 0U;
}

bool bsp_port_stepper_encoder_take_z_irq(void)
{
    return false;
}

uint32_t bsp_port_stepper_encoder_enter_critical(void)
{
    return 0U;
}

void bsp_port_stepper_encoder_exit_critical(uint32_t key)
{
    (void)key;
}

#endif
