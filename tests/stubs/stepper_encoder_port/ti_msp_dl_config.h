#ifndef TEST_TI_MSP_DL_CONFIG_H
#define TEST_TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct { uint32_t id; } GPTIMER_Regs;
typedef struct { uint32_t id; } GPIO_Regs;
typedef int IRQn_Type;
typedef enum {
    DL_TIMER_IIDX_ZERO = 0,
    DL_TIMER_IIDX_CC0_DN = 1,
    DL_TIMER_IIDX_CC1_DN = 2
} DL_TIMER_IIDX;
typedef enum {
    DL_TIMER_QEI_DIR_UP = 0,
    DL_TIMER_QEI_DIR_DOWN = 1
} DL_TIMER_QEI_DIRECTION;

extern GPTIMER_Regs g_test_timerg8;
extern GPTIMER_Regs g_test_timerg7;
extern GPIO_Regs g_test_gpio_a;

#define TIMG8 (&g_test_timerg8)
#define TIMG7 (&g_test_timerg7)
#define GPIOA (&g_test_gpio_a)

#define STEPPER_ENCODER_QEI_INST TIMG8
#define GPIO_STEPPER_ENCODER_QEI_PHA_PIN (1U << 1)
#define GPIO_STEPPER_ENCODER_QEI_PHB_PIN (1U << 0)
#define CAPTURE_0_INST TIMG7
#define CAPTURE_0_INST_LOAD_VALUE 49999U
#define CAPTURE_0_INST_INT_IRQN 7
#define GPIO_CAPTURE_0_C1_PIN (1U << 31)
#define ENCODER_Z_PORT GPIOA
#define ENCODER_Z_Z_PIN (1U << 8)
#define ENCODER_Z_Z_IOMUX 19U
#define GPIO_MULTIPLE_GPIOA_INT_IRQN 1

#define DL_TIMERG_IIDX_CC0_DN DL_TIMER_IIDX_CC0_DN
#define DL_TIMERG_IIDX_CC1_DN DL_TIMER_IIDX_CC1_DN
#define DL_TIMER_CC_0_INDEX 0U
#define DL_TIMER_CC_1_INDEX 1U
#define DL_GPIO_PIN_8_EDGE_RISE (1U << 8)
#define DL_GPIO_INVERSION_DISABLE 0U
#define DL_GPIO_RESISTOR_PULL_DOWN 1U
#define DL_GPIO_HYSTERESIS_ENABLE 1U
#define DL_GPIO_WAKEUP_DISABLE 0U

uint32_t DL_TimerG_getTimerCount(GPTIMER_Regs *timer);
void DL_TimerG_stopCounter(GPTIMER_Regs *timer);
void DL_TimerG_startCounter(GPTIMER_Regs *timer);
void DL_TimerG_setTimerCount(GPTIMER_Regs *timer, uint32_t value);
DL_TIMER_IIDX DL_TimerG_getPendingInterrupt(GPTIMER_Regs *timer);
uint32_t DL_TimerG_getCaptureCompareValue(
    GPTIMER_Regs *timer, uint32_t index);
DL_TIMER_QEI_DIRECTION DL_TimerG_getQEIDirection(GPTIMER_Regs *timer);

void DL_GPIO_disableOutput(GPIO_Regs *port, uint32_t pin);
void DL_GPIO_initDigitalInputFeatures(uint32_t iomux, uint32_t inversion,
    uint32_t resistor, uint32_t hysteresis, uint32_t wakeup);
void DL_GPIO_setLowerPinsPolarity(GPIO_Regs *port, uint32_t edge);
void DL_GPIO_clearInterruptStatus(GPIO_Regs *port, uint32_t pin);
void DL_GPIO_enableInterrupt(GPIO_Regs *port, uint32_t pin);
uint32_t DL_GPIO_getEnabledInterruptStatus(GPIO_Regs *port, uint32_t pin);

void NVIC_SetPriority(IRQn_Type irqn, uint32_t priority);
void NVIC_ClearPendingIRQ(IRQn_Type irqn);
void NVIC_EnableIRQ(IRQn_Type irqn);
uint32_t __get_PRIMASK(void);
void __disable_irq(void);
void __enable_irq(void);

#endif /* TEST_TI_MSP_DL_CONFIG_H */
