/**
 * @file bsp_port_servo.h
 * @brief Servo hardware abstraction layer for MSPM0G3507
 * @version 1.0
 * @date 2026-06-20
 *
 * Hardware-specific servo control interface using TIMA0 PWM.
 * Provides hardware abstraction for dual servo control (180° and 270° servos).
 */

#ifndef BSP_PORT_SERVO_H
#define BSP_PORT_SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "ti_msp_dl_config.h"
#include "bsp_port_config.h"

/**
 * @brief Servo channel definitions
 */
#define BSP_SERVO_CHANNEL_0     0   /**< Channel 0: 180° servo */
#define BSP_SERVO_CHANNEL_1     1   /**< Channel 1: 270° servo */

/**
 * @brief Initialize servo hardware
 *
 * Configures TIMA0 for dual-channel PWM output at 50Hz.
 * Sets both servos to their center positions initially.
 *
 * @note This function is typically called by SYSCFG_DL_init()
 */
void bsp_port_servo_init(void);

/**
 * @brief Set servo PWM pulse width
 *
 * @param channel Servo channel (0 or 1)
 * @param pulse_us Pulse width in microseconds (500-2500)
 *
 * @note Pulse width is converted to timer compare value internally
 */
void bsp_port_servo_set_pulse_us(uint8_t channel, uint16_t pulse_us);

/**
 * @brief Start servo PWM timer
 *
 * Enables TIMA0 counter to begin generating PWM signals.
 * Call this after initialization and pulse width configuration.
 */
void bsp_port_servo_start(void);

/**
 * @brief Stop servo PWM timer
 *
 * Disables TIMA0 counter, stopping PWM generation.
 */
void bsp_port_servo_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_PORT_SERVO_H */
