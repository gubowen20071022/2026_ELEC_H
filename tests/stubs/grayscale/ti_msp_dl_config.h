#ifndef TEST_GRAYSCALE_TI_MSP_DL_CONFIG_H
#define TEST_GRAYSCALE_TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct {
    uint32_t unused;
} GPIO_Regs;

extern GPIO_Regs g_test_grayscale_gpio;
extern uint32_t g_test_grayscale_level;

#define GPIOA (&g_test_grayscale_gpio)
#define GrayS_PORT GPIOA
#define GrayS_PIN_0_PIN (1U << 0)
#define GrayS_PIN_1_PIN (1U << 1)
#define GrayS_PIN_2_PIN (1U << 2)
#define GrayS_PIN_3_PIN (1U << 3)

static inline void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins)
{
    (void)port;
    (void)pins;
}

static inline void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins)
{
    (void)port;
    (void)pins;
}

static inline uint32_t DL_GPIO_readPins(GPIO_Regs *port, uint32_t pins)
{
    (void)port;
    (void)pins;
    return g_test_grayscale_level;
}

#endif
