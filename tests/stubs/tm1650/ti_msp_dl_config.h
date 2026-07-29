#ifndef TI_MSP_DL_CONFIG_H
#define TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct {
    uint32_t unused;
} GPIO_Regs;

extern GPIO_Regs g_tm1650_test_gpio_b;

#define GPIOB                                      (&g_tm1650_test_gpio_b)
#define DL_GPIO_PIN_0                              (1UL << 0)
#define DL_GPIO_PIN_1                              (1UL << 1)
#define TM1650_GPIO_PORT                           GPIOB
#define TM1650_GPIO_I2C1_SDA0_PIN                  DL_GPIO_PIN_0
#define TM1650_GPIO_I2C1_SCL0_PIN                  DL_GPIO_PIN_1
#define TM1650_GPIO_I2C1_SDA0_IOMUX                12U
#define TM1650_GPIO_I2C1_SCL0_IOMUX                13U

void DL_GPIO_initDigitalOutput(uint32_t pincm_index);
void DL_GPIO_initDigitalInput(uint32_t pincm_index);
void DL_GPIO_clearPins(GPIO_Regs *gpio, uint32_t pins);
void DL_GPIO_enableOutput(GPIO_Regs *gpio, uint32_t pins);
void DL_GPIO_disableOutput(GPIO_Regs *gpio, uint32_t pins);
uint32_t DL_GPIO_readPins(GPIO_Regs *gpio, uint32_t pins);

#endif /* TI_MSP_DL_CONFIG_H */
