#ifndef TEST_KEY_TI_MSP_DL_CONFIG_H
#define TEST_KEY_TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct {
    uint32_t unused;
} GPIO_Regs;

extern GPIO_Regs g_test_gpio_a;
extern uint32_t g_test_key_raw_level;
extern uint32_t g_test_key_resistor;

#define GPIOA (&g_test_gpio_a)
#define KEY_K1_PORT GPIOA
#define KEY_K1_PIN_7_PIN (1U << 2)
#define KEY_K1_PIN_7_IOMUX 7U

#define DL_GPIO_INVERSION_DISABLE 0U
#define DL_GPIO_RESISTOR_PULL_UP  1U
#define DL_GPIO_HYSTERESIS_ENABLE 1U
#define DL_GPIO_WAKEUP_DISABLE    0U

static inline void DL_GPIO_initDigitalInputFeatures(
    uint32_t iomux,
    uint32_t inversion,
    uint32_t resistor,
    uint32_t hysteresis,
    uint32_t wakeup)
{
    (void)iomux;
    (void)inversion;
    (void)hysteresis;
    (void)wakeup;
    g_test_key_resistor = resistor;
}

static inline void DL_GPIO_disableInterrupt(GPIO_Regs *port, uint32_t pin)
{
    (void)port;
    (void)pin;
}

static inline void DL_GPIO_clearInterruptStatus(GPIO_Regs *port, uint32_t pin)
{
    (void)port;
    (void)pin;
}

static inline uint32_t DL_GPIO_readPins(GPIO_Regs *port, uint32_t pin)
{
    (void)port;
    (void)pin;
    return g_test_key_raw_level;
}

#endif
