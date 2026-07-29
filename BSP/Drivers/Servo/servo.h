/**
 * @file servo.h
 * @brief Dual servo control driver interface
 * @version 1.0
 * @date 2026-06-20
 *
 * Provides high-level interface for controlling two servos:
 * - Servo 1: 180° servo (0-180 degrees)
 * - Servo 2: 270° servo (0-270 degrees)
 *
 * Features:
 * - Hardware PWM generation at 50 Hz
 * - Precise angle control with automatic pulse width conversion
 * - Center positioning on initialization
 * - Support for both 180° and 270° servo types
 */

#ifndef SERVO_H
#define SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize servo system
 *
 * Initializes both servos to their center positions:
 * - 180° servo: 90 degrees
 * - 270° servo: 135 degrees
 *
 * @note Call this during system initialization before using servo functions
 */
void Servo_Init(void);

/**
 * @brief Set 180° servo angle
 *
 * @param angle Target angle in degrees (0-180)
 *
 * Sets the position of the 180° servo (channel 0).
 * Values outside the valid range are clamped to 0-180°.
 */
void Servo_SetAngle(uint8_t angle);

/**
 * @brief Get current 180° servo angle
 *
 * @return Current angle in degrees (0-180)
 */
uint8_t Servo_GetAngle(void);

/**
 * @brief Set 270° servo angle
 *
 * @param angle Target angle in degrees (0-270)
 *
 * Sets the position of the 270° servo (channel 1).
 * Values outside the valid range are clamped to 0-270°.
 */
void Servo270_SetAngle(uint16_t angle);

/**
 * @brief Get current 270° servo angle
 *
 * @return Current angle in degrees (0-270)
 */
uint16_t Servo270_GetAngle(void);

#ifdef __cplusplus
}
#endif

#endif /* SERVO_H */
