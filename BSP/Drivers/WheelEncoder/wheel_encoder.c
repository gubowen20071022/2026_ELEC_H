#include "wheel_encoder.h"

#include "../../Port/MSPM0/bsp_port_wheel_encoder.h"

static volatile int32_t g_left_count;
static volatile int32_t g_right_count;
static bool g_initialized;

static int32_t direction_delta(uint8_t ab)
{
    return ((ab & 0x01U) != 0U) ? -1 : 1;
}

bool WheelEncoder_Init(void)
{
    g_initialized = false;
    g_left_count = 0;
    g_right_count = 0;
    if (!bsp_port_wheel_encoder_init()) {
        return false;
    }

    g_initialized = true;
    return true;
}

void WheelEncoder_Reset(void)
{
    uint32_t critical_key;

    if (!g_initialized) {
        return;
    }

    critical_key = bsp_port_wheel_encoder_enter_critical();
    g_left_count = 0;
    g_right_count = 0;
    bsp_port_wheel_encoder_exit_critical(critical_key);
}

void WheelEncoder_GetCounts(int32_t *left_count, int32_t *right_count)
{
    uint32_t critical_key = bsp_port_wheel_encoder_enter_critical();

    if (left_count != 0) {
        *left_count = g_left_count;
    }
    if (right_count != 0) {
        *right_count = g_right_count;
    }

    bsp_port_wheel_encoder_exit_critical(critical_key);
}

void WheelEncoder_IRQHandler(void)
{
    uint8_t irq_sources;
    uint8_t left_ab;
    uint8_t right_ab;

    if (!g_initialized) {
        (void)bsp_port_wheel_encoder_take_irq_sources();
        return;
    }

    irq_sources = bsp_port_wheel_encoder_take_irq_sources();
    if (irq_sources == 0U) {
        return;
    }

    bsp_port_wheel_encoder_read_levels(
        ((irq_sources & WHEEL_ENCODER_IRQ_LEFT) != 0U) ? &left_ab : 0,
        ((irq_sources & WHEEL_ENCODER_IRQ_RIGHT) != 0U) ? &right_ab : 0);
    if ((irq_sources & WHEEL_ENCODER_IRQ_LEFT) != 0U) {
        g_left_count += direction_delta(left_ab);
    }
    if ((irq_sources & WHEEL_ENCODER_IRQ_RIGHT) != 0U) {
        g_right_count += direction_delta(right_ab);
    }
}
