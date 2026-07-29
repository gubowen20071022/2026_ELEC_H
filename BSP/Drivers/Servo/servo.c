/**
 * @file servo.c
 * @brief Dual servo control driver implementation
 * @version 1.0
 * @date 2026-06-20
 */

#include "servo.h"
#include "bsp_port_servo.h"
#include "bsp_port_config.h"

/* Current servo angles */
static uint8_t g_servo1_angle = BSP_SERVO1_CENTER_ANGLE;
static uint16_t g_servo2_angle = BSP_SERVO2_CENTER_ANGLE;

/**
 * @brief Convert angle to pulse width in microseconds
 *
 * @param angle Servo angle in degrees
 * @param max_angle Maximum angle for this servo type (180 or 270)
 * @return Pulse width in microseconds (500-2500)
 *
 * Linear interpolation formula:
 * pulse_us = MIN_PULSE + (angle / max_angle) * (MAX_PULSE - MIN_PULSE)
 */
static uint16_t angle_to_pulse_us(uint16_t angle, uint16_t max_angle)
{
    /* Clamp angle to valid range */
    if (angle > max_angle) {
        angle = max_angle;
    }

    /* Linear interpolation: 0° = 500us, max° = 2500us */
    uint32_t pulse_us = BSP_SERVO_MIN_PULSE_US +
                        ((uint32_t)angle * (BSP_SERVO_MAX_PULSE_US - BSP_SERVO_MIN_PULSE_US)) / max_angle;

    return (uint16_t)pulse_us;
}

/**
 * @brief Initialize servo system
 */
void Servo_Init(void)
{
    /* Initialize hardware layer */
    bsp_port_servo_init();

    /* Set both servos to center positions */
    g_servo1_angle = BSP_SERVO1_CENTER_ANGLE;
    g_servo2_angle = BSP_SERVO2_CENTER_ANGLE;

    Servo_SetAngle(g_servo1_angle);
    Servo270_SetAngle(g_servo2_angle);

    /* Start PWM generation */
    bsp_port_servo_start();
}

/**
 * @brief Set 180° servo angle
 */
void Servo_SetAngle(uint8_t angle)
{
    /* Clamp to valid range */
    if (angle > BSP_SERVO1_MAX_ANGLE) {
        angle = BSP_SERVO1_MAX_ANGLE;
    }

    /* Update current angle */
    g_servo1_angle = angle;

    /* Convert angle to pulse width and set hardware */
    uint16_t pulse_us = angle_to_pulse_us(angle, BSP_SERVO1_MAX_ANGLE);
    bsp_port_servo_set_pulse_us(BSP_SERVO_CHANNEL_0, pulse_us);
}

/**
 * @brief Get current 180° servo angle
 */
uint8_t Servo_GetAngle(void)
{
    return g_servo1_angle;
}

/**
 * @brief Set 270° servo angle
 */
void Servo270_SetAngle(uint16_t angle)
{
    /* Clamp to valid range */
    if (angle > BSP_SERVO2_MAX_ANGLE) {
        angle = BSP_SERVO2_MAX_ANGLE;
    }

    /* Update current angle */
    g_servo2_angle = angle;

    /* Convert angle to pulse width and set hardware */
    uint16_t pulse_us = angle_to_pulse_us(angle, BSP_SERVO2_MAX_ANGLE);
    bsp_port_servo_set_pulse_us(BSP_SERVO_CHANNEL_1, pulse_us);
}

/**
 * @brief Get current 270° servo angle
 */
uint16_t Servo270_GetAngle(void)
{
    return g_servo2_angle;
}
