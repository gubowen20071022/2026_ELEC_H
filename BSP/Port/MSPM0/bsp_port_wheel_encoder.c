#include "bsp_port_wheel_encoder.h"

#include "../../Drivers/WheelEncoder/wheel_encoder.h"
#include "ti_msp_dl_config.h"

#define WHEEL_E1A_PORT  GPIOB
#define WHEEL_E1A_PIN   DL_GPIO_PIN_19
#define WHEEL_E1A_IOMUX IOMUX_PINCM45

#define WHEEL_E1B_PORT  GPIOA
#define WHEEL_E1B_PIN   DL_GPIO_PIN_21
#define WHEEL_E1B_IOMUX IOMUX_PINCM46

#define WHEEL_E2A_PORT  GPIOA
#define WHEEL_E2A_PIN   DL_GPIO_PIN_22
#define WHEEL_E2A_IOMUX IOMUX_PINCM47

#define WHEEL_E2B_PORT  GPIOB
#define WHEEL_E2B_PIN   DL_GPIO_PIN_20
#define WHEEL_E2B_IOMUX IOMUX_PINCM48

static uint8_t read_ab(GPIO_Regs *a_port,
                       uint32_t a_pin,
                       GPIO_Regs *b_port,
                       uint32_t b_pin)
{
    uint8_t ab = 0U;

    if (DL_GPIO_readPins(a_port, a_pin) != 0U) {
        ab |= 0x02U;
    }
    if (DL_GPIO_readPins(b_port, b_pin) != 0U) {
        ab |= 0x01U;
    }
    return ab;
}

bool bsp_port_wheel_encoder_init(void)
{
    DL_GPIO_disableOutput(GPIOA, WHEEL_E1B_PIN | WHEEL_E2A_PIN);
    DL_GPIO_disableOutput(GPIOB, WHEEL_E1A_PIN | WHEEL_E2B_PIN);

    DL_GPIO_initDigitalInputFeatures(
        WHEEL_E1A_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_NONE, DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalInputFeatures(
        WHEEL_E1B_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_NONE, DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalInputFeatures(
        WHEEL_E2A_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_NONE, DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalInputFeatures(
        WHEEL_E2B_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_NONE, DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);

    DL_GPIO_setUpperPinsPolarity(
        GPIOA, DL_GPIO_PIN_22_EDGE_RISE);
    DL_GPIO_setUpperPinsPolarity(
        GPIOB, DL_GPIO_PIN_19_EDGE_RISE);

    DL_GPIO_clearInterruptStatus(GPIOA, WHEEL_E2A_PIN);
    DL_GPIO_clearInterruptStatus(GPIOB, WHEEL_E1A_PIN);
    DL_GPIO_enableInterrupt(GPIOA, WHEEL_E2A_PIN);
    DL_GPIO_enableInterrupt(GPIOB, WHEEL_E1A_PIN);

    NVIC_SetPriority(GPIOA_INT_IRQn, 1U);
    NVIC_SetPriority(GPIOB_INT_IRQn, 1U);
    NVIC_ClearPendingIRQ(GPIOA_INT_IRQn);
    NVIC_ClearPendingIRQ(GPIOB_INT_IRQn);
    NVIC_EnableIRQ(GPIOA_INT_IRQn);
    NVIC_EnableIRQ(GPIOB_INT_IRQn);
    return true;
}

void bsp_port_wheel_encoder_read_levels(uint8_t *left_ab, uint8_t *right_ab)
{
    if (left_ab != 0) {
        *left_ab = read_ab(WHEEL_E1A_PORT, WHEEL_E1A_PIN,
                           WHEEL_E1B_PORT, WHEEL_E1B_PIN);
    }
    if (right_ab != 0) {
        *right_ab = read_ab(WHEEL_E2A_PORT, WHEEL_E2A_PIN,
                            WHEEL_E2B_PORT, WHEEL_E2B_PIN);
    }
}

uint8_t bsp_port_wheel_encoder_take_irq_sources(void)
{
    uint8_t sources = 0U;
    uint32_t gpio_a_status =
        DL_GPIO_getEnabledInterruptStatus(GPIOA, WHEEL_E2A_PIN);
    uint32_t gpio_b_status =
        DL_GPIO_getEnabledInterruptStatus(GPIOB, WHEEL_E1A_PIN);

    if ((gpio_b_status & WHEEL_E1A_PIN) != 0U) {
        sources |= WHEEL_ENCODER_IRQ_LEFT;
    }
    if ((gpio_a_status & WHEEL_E2A_PIN) != 0U) {
        sources |= WHEEL_ENCODER_IRQ_RIGHT;
    }

    DL_GPIO_clearInterruptStatus(GPIOA, gpio_a_status);
    DL_GPIO_clearInterruptStatus(GPIOB, gpio_b_status);
    return sources;
}

uint32_t bsp_port_wheel_encoder_enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

void bsp_port_wheel_encoder_exit_critical(uint32_t key)
{
    if (key == 0U) {
        __enable_irq();
    }
}
