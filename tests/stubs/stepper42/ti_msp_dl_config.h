#ifndef TEST_STEPPER42_TI_MSP_DL_CONFIG_H
#define TEST_STEPPER42_TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct {
    uint8_t id;
} GPIO_Regs;

typedef struct {
    uint8_t id;
} GPTIMER_Regs;

typedef int32_t IRQn_Type;

typedef enum {
    DL_TIMER_IIDX_ZERO = 0,
    DL_TIMER_IIDX_CC0_UP = 1
} DL_TIMER_IIDX;

extern GPIO_Regs g_test_gpio_a;
extern GPIO_Regs g_test_gpio_b;
extern GPTIMER_Regs g_test_timerg6;

#define GPIOA (&g_test_gpio_a)
#define GPIOB (&g_test_gpio_b)
#define TIMG6 (&g_test_timerg6)

#define DL_GPIO_PIN_7  (1UL << 7U)
#define DL_GPIO_PIN_28 (1UL << 28U)

#define DL_TIMER_CC_0_INDEX                0U
#define DL_TIMER_INTERRUPT_CC0_UP_EVENT    (1UL << 0U)

#define STEPPER42_ENABLE_PORT              GPIOA
#define STEPPER42_ENABLE_ENA_PIN           DL_GPIO_PIN_28
#define STEPPER42_DIR_PORT                 GPIOB
#define STEPPER42_DIR_DIR_PIN              DL_GPIO_PIN_7
#define STEPPER_PULSE_INST                 TIMG6
#define STEPPER_PULSE_INST_INT_IRQN        ((IRQn_Type)6)
#define STEPPER_PULSE_INST_IRQHandler      TIMG6_IRQHandler
#define GPIO_STEPPER_PULSE_C0_IDX          DL_TIMER_CC_0_INDEX

void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins);
void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins);
void DL_TimerG_setLoadValue(GPTIMER_Regs *timer, uint32_t value);
void DL_TimerG_setCaptureCompareValue(
    GPTIMER_Regs *timer,
    uint32_t value,
    uint32_t cc_index);
void DL_TimerG_setTimerCount(GPTIMER_Regs *timer, uint32_t value);
void DL_TimerG_startCounter(GPTIMER_Regs *timer);
void DL_TimerG_stopCounter(GPTIMER_Regs *timer);
void DL_TimerG_enableInterrupt(GPTIMER_Regs *timer, uint32_t mask);
void DL_TimerG_enableShadowFeatures(GPTIMER_Regs *timer);
void DL_Timer_disableShadowFeatures(GPTIMER_Regs *timer);
DL_TIMER_IIDX DL_TimerG_getPendingInterrupt(GPTIMER_Regs *timer);
void NVIC_ClearPendingIRQ(IRQn_Type irqn);
void NVIC_SetPriority(IRQn_Type irqn, uint32_t priority);
void NVIC_EnableIRQ(IRQn_Type irqn);

#endif /* TEST_STEPPER42_TI_MSP_DL_CONFIG_H */
