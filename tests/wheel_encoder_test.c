#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "../BSP/Drivers/WheelEncoder/wheel_encoder.h"

static uint8_t g_left_ab;
static uint8_t g_right_ab;
static uint8_t g_irq_sources;
static unsigned int g_left_level_reads;
static unsigned int g_right_level_reads;

bool bsp_port_wheel_encoder_init(void)
{
    return true;
}

void bsp_port_wheel_encoder_read_levels(uint8_t *left_ab, uint8_t *right_ab)
{
    if (left_ab != NULL) {
        *left_ab = g_left_ab;
        g_left_level_reads++;
    }
    if (right_ab != NULL) {
        *right_ab = g_right_ab;
        g_right_level_reads++;
    }
}

uint8_t bsp_port_wheel_encoder_take_irq_sources(void)
{
    uint8_t sources = g_irq_sources;
    g_irq_sources = 0U;
    return sources;
}

uint32_t bsp_port_wheel_encoder_enter_critical(void)
{
    return 0U;
}

void bsp_port_wheel_encoder_exit_critical(uint32_t key)
{
    (void)key;
}

static void pulse_left_a_rising(uint8_t ab)
{
    g_left_ab = ab;
    g_irq_sources = WHEEL_ENCODER_IRQ_LEFT;
    WheelEncoder_IRQHandler();
}

static void pulse_right_a_rising(uint8_t ab)
{
    g_right_ab = ab;
    g_irq_sources = WHEEL_ENCODER_IRQ_RIGHT;
    WheelEncoder_IRQHandler();
}

int main(void)
{
    int32_t left;
    int32_t right;

    g_left_ab = 1U;
    g_right_ab = 0U;
    g_irq_sources = 0U;
    g_left_level_reads = 0U;
    g_right_level_reads = 0U;
    assert(WheelEncoder_Init());

    /*
     * Only A rising edges reach the driver. A falling edge happens between
     * these calls but deliberately produces no software notification.
     * Therefore every IRQ must count from the current B level alone.
     */
    pulse_left_a_rising(3U);
    pulse_left_a_rising(3U);
    pulse_right_a_rising(2U);
    pulse_right_a_rising(2U);
    WheelEncoder_GetCounts(&left, &right);
    assert(left == -2);
    assert(right == 2);
    if ((g_left_level_reads != 2U) || (g_right_level_reads != 2U)) {
        fprintf(stderr,
                "encoder IRQ read unused wheel levels: left=%u right=%u\n",
                g_left_level_reads,
                g_right_level_reads);
        return 1;
    }

    WheelEncoder_Reset();
    WheelEncoder_GetCounts(&left, &right);
    assert(left == 0);
    assert(right == 0);

    /* A high/B low is the opposite direction and must increment. */
    pulse_left_a_rising(2U);
    WheelEncoder_GetCounts(&left, &right);
    assert(left == 1);

    puts("wheel_encoder_test: PASS");
    return 0;
}
