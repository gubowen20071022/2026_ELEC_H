#include "bsp_port_key.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

#if BSP_USE_KEY_INPUT

#if !defined(KEY_K1_PORT) || !defined(KEY_K1_PIN_7_PIN) || \
    !defined(KEY_K2_PORT) || !defined(KEY_K2_PIN_6_PIN) || \
    !defined(KEY_K3_PORT) || !defined(KEY_K3_PIN_8_PIN) || \
    !defined(KEY_K4_PORT) || !defined(KEY_K4_PIN_9_PIN)
#error "BSP_USE_KEY_INPUT requires SysConfig GPIO instances KEY_K1(PA2), KEY_K2(PB19), KEY_K3(PB20), KEY_K4(PA23)."
#endif

typedef struct {
    GPIO_Regs *port;
    uint32_t pin;
} bsp_key_pin_t;

static const bsp_key_pin_t g_key_pins[BSP_KEY_COUNT] = {
    {BSP_KEY_K1_PORT, BSP_KEY_K1_PIN},
    {BSP_KEY_K2_PORT, BSP_KEY_K2_PIN},
    {BSP_KEY_K3_PORT, BSP_KEY_K3_PIN},
    {BSP_KEY_K4_PORT, BSP_KEY_K4_PIN},
};

static volatile uint8_t g_key_event_mask = 0U;

void bsp_port_key_init(void)
{
    g_key_event_mask = 0U;
}

void bsp_port_key_enable_irq(void)
{
#if defined(GPIO_MULTIPLE_GPIOA_INT_IRQN)
    g_key_event_mask = 0U;
    DL_GPIO_clearInterruptStatus(BSP_KEY_K1_PORT, BSP_KEY_K1_PIN);
    NVIC_ClearPendingIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);
    NVIC_EnableIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);
#endif
}

void bsp_port_key_group1_irq_handler(uint32_t group_iidx)
{
#if defined(GPIO_MULTIPLE_GPIOA_INT_IIDX) && defined(KEY_K1_PIN_7_PIN)
    if (group_iidx != GPIO_MULTIPLE_GPIOA_INT_IIDX) {
        return;
    }

    uint32_t status = DL_GPIO_getEnabledInterruptStatus(BSP_KEY_K1_PORT,
                                                        BSP_KEY_K1_PIN);

    if ((status & BSP_KEY_K1_PIN) != 0U) {
        DL_GPIO_clearInterruptStatus(BSP_KEY_K1_PORT, BSP_KEY_K1_PIN);
        g_key_event_mask |= (uint8_t)(1U << 0U);
    }
#else
    (void)group_iidx;
#endif
}

bool bsp_port_key_is_pressed(uint8_t key_index)
{
    if (key_index >= BSP_KEY_COUNT) {
        return false;
    }

    bool raw_high = (DL_GPIO_readPins(g_key_pins[key_index].port,
                                      g_key_pins[key_index].pin) != 0U);

#if BSP_KEY_ACTIVE_HIGH
    return raw_high;
#else
    return !raw_high;
#endif
}

uint8_t bsp_port_key_read_mask(void)
{
    uint8_t mask = 0U;

    for (uint8_t i = 0U; i < BSP_KEY_COUNT; i++) {
        if (bsp_port_key_is_pressed(i)) {
            mask |= (uint8_t)(1U << i);
        }
    }

    return mask;
}

uint8_t bsp_port_key_take_event_mask(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint8_t mask = g_key_event_mask;
    g_key_event_mask = 0U;

    if (primask == 0U) {
        __enable_irq();
    }

    return mask;
}

#else

void bsp_port_key_init(void)
{
}

void bsp_port_key_enable_irq(void)
{
}

void bsp_port_key_group1_irq_handler(uint32_t group_iidx)
{
    (void)group_iidx;
}

bool bsp_port_key_is_pressed(uint8_t key_index)
{
    (void)key_index;
    return false;
}

uint8_t bsp_port_key_read_mask(void)
{
    return 0U;
}

uint8_t bsp_port_key_take_event_mask(void)
{
    return 0U;
}

#endif
