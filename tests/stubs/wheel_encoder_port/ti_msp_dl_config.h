#ifndef TEST_WHEEL_ENCODER_PORT_TI_MSP_DL_CONFIG_H
#define TEST_WHEEL_ENCODER_PORT_TI_MSP_DL_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t unused;
} GPIO_Regs;

typedef struct {
    uint32_t unused;
} TIMG_Regs;

extern GPIO_Regs g_test_gpio_a;
extern GPIO_Regs g_test_gpio_b;
extern TIMG_Regs g_test_encoder_sample_timer;
extern uint32_t g_test_gpio_a_level;
extern uint32_t g_test_gpio_b_level;
extern uint64_t g_test_input_iomux_mask;
extern uint32_t g_test_polarity_a;
extern uint32_t g_test_polarity_b;
extern uint32_t g_test_enabled_gpio_a;
extern uint32_t g_test_enabled_gpio_b;
extern uint32_t g_test_disabled_output_a;
extern uint32_t g_test_disabled_output_b;
extern uint32_t g_test_timer_pending_interrupt;
extern bool g_test_timer_started;
extern bool g_test_timer_irq_enabled;
extern uint32_t g_test_timer_irq_priority;

#define GPIOA (&g_test_gpio_a)
#define GPIOB (&g_test_gpio_b)
#define ENCODER_SAMPLE_TIMER_INST (&g_test_encoder_sample_timer)
#define ENCODER_SAMPLE_TIMER_INST_INT_IRQN 2

#define DL_TIMER_IIDX_NONE 0U
#define DL_TIMER_IIDX_ZERO 1U

#define DL_GPIO_PIN_18 (1U << 18)
#define DL_GPIO_PIN_19 (1U << 19)
#define DL_GPIO_PIN_20 (1U << 20)
#define DL_GPIO_PIN_21 (1U << 21)
#define DL_GPIO_PIN_22 (1U << 22)

#define DL_GPIO_PIN_19_EDGE_RISE      (1U << 3)
#define DL_GPIO_PIN_22_EDGE_RISE      (1U << 6)
#define DL_GPIO_PIN_19_EDGE_RISE_FALL (1U << 11)
#define DL_GPIO_PIN_20_EDGE_RISE_FALL (1U << 12)
#define DL_GPIO_PIN_21_EDGE_RISE_FALL (1U << 13)
#define DL_GPIO_PIN_22_EDGE_RISE_FALL (1U << 14)

#define IOMUX_PINCM44 44U
#define IOMUX_PINCM45 45U
#define IOMUX_PINCM46 46U
#define IOMUX_PINCM47 47U
#define IOMUX_PINCM48 48U

#define DL_GPIO_INVERSION_DISABLE 0U
#define DL_GPIO_RESISTOR_NONE 0U
#define DL_GPIO_HYSTERESIS_ENABLE 0U
#define DL_GPIO_WAKEUP_DISABLE 0U

#define GPIOA_INT_IRQn 0
#define GPIOB_INT_IRQn 1

static inline void DL_GPIO_disableOutput(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_test_disabled_output_a |= pins;
    } else {
        g_test_disabled_output_b |= pins;
    }
}

static inline void DL_GPIO_initDigitalInputFeatures(
    uint32_t iomux, uint32_t inversion, uint32_t resistor,
    uint32_t hysteresis, uint32_t wakeup)
{
    (void)inversion;
    (void)resistor;
    (void)hysteresis;
    (void)wakeup;
    g_test_input_iomux_mask |= (UINT64_C(1) << iomux);
}

static inline uint32_t DL_GPIO_readPins(GPIO_Regs *port, uint32_t pins)
{
    return ((port == GPIOA) ? g_test_gpio_a_level : g_test_gpio_b_level) &
           pins;
}

static inline void DL_GPIO_setUpperPinsPolarity(GPIO_Regs *port,
                                                 uint32_t pins)
{
    if (port == GPIOA) {
        g_test_polarity_a = pins;
    } else {
        g_test_polarity_b = pins;
    }
}

static inline void DL_GPIO_clearInterruptStatus(GPIO_Regs *port,
                                                uint32_t pins)
{
    (void)port;
    (void)pins;
}

static inline void DL_GPIO_enableInterrupt(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_test_enabled_gpio_a |= pins;
    } else {
        g_test_enabled_gpio_b |= pins;
    }
}

static inline uint32_t DL_GPIO_getEnabledInterruptStatus(GPIO_Regs *port,
                                                         uint32_t pins)
{
    (void)port;
    (void)pins;
    return 0U;
}

static inline void NVIC_SetPriority(int irqn, uint32_t priority)
{
    if (irqn == ENCODER_SAMPLE_TIMER_INST_INT_IRQN) {
        g_test_timer_irq_priority = priority;
    }
}

static inline void NVIC_ClearPendingIRQ(int irqn)
{
    (void)irqn;
}

static inline void NVIC_EnableIRQ(int irqn)
{
    if (irqn == ENCODER_SAMPLE_TIMER_INST_INT_IRQN) {
        g_test_timer_irq_enabled = true;
    }
}

static inline void DL_TimerG_startCounter(TIMG_Regs *timer)
{
    if (timer == ENCODER_SAMPLE_TIMER_INST) {
        g_test_timer_started = true;
    }
}

static inline uint32_t DL_TimerG_getPendingInterrupt(TIMG_Regs *timer)
{
    (void)timer;
    return g_test_timer_pending_interrupt;
}

static inline uint32_t __get_PRIMASK(void)
{
    return 0U;
}

static inline void __disable_irq(void) {}
static inline void __enable_irq(void) {}

#endif
