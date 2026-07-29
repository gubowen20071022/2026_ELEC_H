/**
 * @file bsp_port_buzzer.c
 * @brief MSPM0 PWM buzzer hardware adaptation implementation.
 */

#include "bsp_port_buzzer.h"

#if BSP_USE_BUZZER_PWM

#if !defined(BUZZER_INST) || !defined(GPIO_BUZZER_C1_IDX)
#error "BSP_USE_BUZZER_PWM requires generated BUZZER PWM channel 1 symbols."
#endif

void bsp_port_buzzer_init(void)
{
    /* SysConfig initializes the PWM timer and pinmux in SYSCFG_DL_init(). */
}

void bsp_port_buzzer_start(void)
{
    DL_TimerG_startCounter(BSP_BUZZER_TIMER_INST);
}

void bsp_port_buzzer_stop(void)
{
    DL_TimerG_stopCounter(BSP_BUZZER_TIMER_INST);
}

void bsp_port_buzzer_set_compare(uint16_t compare)
{
    DL_TimerG_setCaptureCompareValue(BSP_BUZZER_TIMER_INST,
                                     compare,
                                     BSP_BUZZER_CC_INDEX);
}

#else

void bsp_port_buzzer_init(void)
{
}

void bsp_port_buzzer_start(void)
{
}

void bsp_port_buzzer_stop(void)
{
}

void bsp_port_buzzer_set_compare(uint16_t compare)
{
    (void)compare;
}

#endif
