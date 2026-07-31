#include "bsp_port_key.h"

#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

#if BSP_USE_KEY_INPUT

#if !defined(KEY_K1_PORT) || !defined(KEY_K1_PIN_7_PIN) || \
    !defined(KEY_K1_PIN_7_IOMUX)
#error "BSP_USE_KEY_INPUT requires SysConfig GPIO KEY_K1."
#endif

void bsp_port_key_init(void)
{
    DL_GPIO_initDigitalInputFeatures(
        BSP_KEY_K1_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_HYSTERESIS_ENABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_disableInterrupt(BSP_KEY_K1_PORT, BSP_KEY_K1_PIN);
    DL_GPIO_clearInterruptStatus(BSP_KEY_K1_PORT, BSP_KEY_K1_PIN);
}

bool bsp_port_key_is_pressed(unsigned int key_index)
{
    bool raw_high;

    if (key_index != 0U) {
        return false;
    }
    raw_high =
        (DL_GPIO_readPins(BSP_KEY_K1_PORT, BSP_KEY_K1_PIN) != 0U);
#if BSP_KEY_ACTIVE_HIGH
    return raw_high;
#else
    return !raw_high;
#endif
}

#else

void bsp_port_key_init(void) {}

bool bsp_port_key_is_pressed(unsigned int key_index)
{
    (void)key_index;
    return false;
}

#endif
