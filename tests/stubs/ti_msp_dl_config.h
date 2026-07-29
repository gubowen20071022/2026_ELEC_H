#ifndef TI_MSP_DL_CONFIG_H
#define TI_MSP_DL_CONFIG_H

#include <stdint.h>

typedef struct GPIO_Regs {
    uint32_t unused;
} GPIO_Regs;

extern GPIO_Regs g_stub_gpio_port;

#define I2C_PORT       (&g_stub_gpio_port)
#define I2C_SDA_PIN    (1U << 0)
#define I2C_SCL_PIN    (1U << 1)
#define I2C_SDA_IOMUX  10U
#define I2C_SCL_IOMUX  11U

void DL_GPIO_initDigitalOutput(uint32_t iomux);
void DL_GPIO_initDigitalInput(uint32_t iomux);
void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins);
void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins);
void DL_GPIO_enableOutput(GPIO_Regs *port, uint32_t pins);
void DL_GPIO_disableOutput(GPIO_Regs *port, uint32_t pins);
uint32_t DL_GPIO_readPins(GPIO_Regs *port, uint32_t pins);

#endif
