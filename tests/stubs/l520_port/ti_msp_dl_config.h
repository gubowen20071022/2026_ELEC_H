#ifndef TEST_L520_PORT_TI_MSP_DL_CONFIG_H
#define TEST_L520_PORT_TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct {
    uint32_t unused;
} GPIO_Regs;

typedef struct {
    uint32_t unused;
} GPTIMER_Regs;

extern GPIO_Regs g_test_gpio_a;
extern GPIO_Regs g_test_gpio_b;
extern GPTIMER_Regs g_test_timer;
extern uint32_t g_test_output_iomux;
extern uint32_t g_test_output_enabled_a;
extern uint32_t g_test_output_enabled_b;
extern uint32_t g_test_gpio_level_a;
extern uint32_t g_test_gpio_level_b;
extern uint16_t g_test_compare[2];

#define GPIOA (&g_test_gpio_a)
#define GPIOB (&g_test_gpio_b)

#define DL_GPIO_PIN_7  (1U << 7)
#define DL_GPIO_PIN_8  (1U << 8)
#define DL_GPIO_PIN_18 (1U << 18)
#define DL_GPIO_PIN_24 (1U << 24)
#define DL_GPIO_PIN_27 (1U << 27)
#define IOMUX_PINCM19  19U
#define IOMUX_PINCM44  44U

#define TB6612_PWM_INST (&g_test_timer)
#define GPIO_TB6612_PWM_C0_IDX 0U
#define GPIO_TB6612_PWM_C1_IDX 1U
#define TB6612_DIR_PORT GPIOA
#define TB6612_DIR_AIN1_PIN DL_GPIO_PIN_7
#define TB6612_DIR_AIN2_PIN DL_GPIO_PIN_18
#define TB6612_DIR_BIN1_PIN DL_GPIO_PIN_24
#define TB6612_DIR_BIN2_PIN DL_GPIO_PIN_27
#define TB6612_STBY_PORT GPIOB
#define TB6612_STBY_PIN_4_PIN DL_GPIO_PIN_18
#define TB6612_STBY_PIN_4_IOMUX IOMUX_PINCM44

static inline void DL_GPIO_initDigitalOutput(uint32_t iomux)
{
    g_test_output_iomux = iomux;
}

static inline void DL_GPIO_enableOutput(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_test_output_enabled_a |= pins;
    } else if (port == GPIOB) {
        g_test_output_enabled_b |= pins;
    }
}

static inline void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_test_gpio_level_a |= pins;
    } else if (port == GPIOB) {
        g_test_gpio_level_b |= pins;
    }
}

static inline void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins)
{
    if (port == GPIOA) {
        g_test_gpio_level_a &= ~pins;
    } else if (port == GPIOB) {
        g_test_gpio_level_b &= ~pins;
    }
}

static inline void DL_TimerA_startCounter(GPTIMER_Regs *timer)
{
    (void)timer;
}

static inline void DL_TimerA_setCaptureCompareValue(
    GPTIMER_Regs *timer, uint16_t value, uint32_t channel)
{
    (void)timer;
    g_test_compare[channel] = value;
}

#endif
