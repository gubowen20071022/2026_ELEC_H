/**
 * @file bsp_port_servo.c
 * @brief Servo hardware abstraction layer implementation for MSPM0G3507
 * @version 1.0
 * @date 2026-06-20
 */

#include "bsp_port_servo.h"

/**
 * @brief Timer frequency after clock division and prescaling
 *
 * BUSCLK: 32 MHz
 * Clock Divider: 8 (CLOCK_DIVIDE_8)
 * Prescaler: 200 (199 + 1)
 * Timer Frequency: 32 MHz / 8 / 200 = 20 kHz
 * Timer Period: 400 counts = 20 ms (50 Hz PWM)
 */
#define TIMER_FREQ_HZ           20000   /**< 20 kHz after division/prescaling */
#define TIMER_PERIOD_COUNTS     400     /**< 400 counts = 20 ms period */

/**
 * @brief Initialize servo hardware
 */
void bsp_port_servo_init(void)
{
    /* TIMA0 initialization is handled by SYSCFG_DL_init() */
    /* Set both servos to center positions by default */
    bsp_port_servo_set_pulse_us(BSP_SERVO_CHANNEL_0, BSP_SERVO1_CENTER_ANGLE *
        (BSP_SERVO_MAX_PULSE_US - BSP_SERVO_MIN_PULSE_US) / BSP_SERVO1_MAX_ANGLE + BSP_SERVO_MIN_PULSE_US);

    bsp_port_servo_set_pulse_us(BSP_SERVO_CHANNEL_1, BSP_SERVO2_CENTER_ANGLE *
        (BSP_SERVO_MAX_PULSE_US - BSP_SERVO_MIN_PULSE_US) / BSP_SERVO2_MAX_ANGLE + BSP_SERVO_MIN_PULSE_US);
}

/**
 * @brief Set servo PWM pulse width
 */
void bsp_port_servo_set_pulse_us(uint8_t channel, uint16_t pulse_us)
{
    /* Validate pulse width range */
    if (pulse_us < BSP_SERVO_MIN_PULSE_US) {
        pulse_us = BSP_SERVO_MIN_PULSE_US;
    }
    if (pulse_us > BSP_SERVO_MAX_PULSE_US) {
        pulse_us = BSP_SERVO_MAX_PULSE_US;
    }

    /* Convert microseconds to timer counts
     * Timer runs at 20 kHz (50 us per count)
     * Counts = pulse_us / 50
     */
    uint32_t compare_value = (uint32_t)pulse_us * TIMER_FREQ_HZ / 1000000;

    /* Set capture/compare value for the specified channel */
    if (channel == BSP_SERVO_CHANNEL_0) {
        DL_TimerG_setCaptureCompareValue(BSP_SERVO_TIMER_INST,
                                         compare_value,
                                         BSP_SERVO_CH0_INDEX);
    } else if (channel == BSP_SERVO_CHANNEL_1) {
        DL_TimerG_setCaptureCompareValue(BSP_SERVO_TIMER_INST,
                                         compare_value,
                                         BSP_SERVO_CH1_INDEX);
    }
}

/**
 * @brief Start servo PWM timer
 */
void bsp_port_servo_start(void)
{
    DL_TimerG_startCounter(BSP_SERVO_TIMER_INST);
}

/**
 * @brief Stop servo PWM timer
 */
void bsp_port_servo_stop(void)
{
    DL_TimerG_stopCounter(BSP_SERVO_TIMER_INST);
}
