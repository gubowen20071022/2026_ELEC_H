#ifndef BALL_BALANCE_FEEDFORWARD_CONFIG_H
#define BALL_BALANCE_FEEDFORWARD_CONFIG_H

/*
 * MPU6050 installation convention.
 *
 * Axis: 0 = X, 1 = Y, 2 = Z.
 * Sign: keep +1 when a forward launch produces a positive displayed AX.
 * Change to -1 if the actual module is installed in the opposite direction.
 */
#define BALL_BALANCE_LONGITUDINAL_AXIS          0U
#define BALL_BALANCE_FORWARD_ACCEL_SIGN         1.0f

/* MPU6050 is configured by inv_mpu.c for +/-2 g. */
#define BALL_BALANCE_ACCEL_LSB_PER_G             16384.0f
#define BALL_BALANCE_GRAVITY_MPS2                9.80665f
#define BALL_BALANCE_SAMPLE_PERIOD_MS            10U

/*
 * Zero bias is learned only while the car is stationary (WAIT K1 and the
 * 500 ms start delay), then frozen when motion begins.
 */
#define BALL_BALANCE_ZERO_MIN_SAMPLES            25U
#define BALL_BALANCE_ZERO_FILTER_ALPHA           0.05f

/*
 * Acceleration filtering is deliberately faster than the vehicle speed loop
 * so the feedforward indication leads the visible ball motion.
 */
#define BALL_BALANCE_ACCEL_FILTER_ALPHA          0.25f
#define BALL_BALANCE_ACCEL_DEADBAND_MPS2          0.02f

/* H-problem lever length: 25 cm. */
#define BALL_BALANCE_LEVER_LENGTH_M              0.25f
#define BALL_BALANCE_MAX_ACTUATOR_OFFSET_MM      20.0f

/*
 * Hypothetical crank actuator used only to calculate the OLED suggestion.
 *
 * The neutral position is defined with the crank horizontal, so the vertical
 * right-end displacement is h = R*sin(theta).  Limit theta to +/-60 degrees
 * to stay away from the crank dead points.  Replace CRANK_RADIUS_MM with the
 * measured motor-shaft-to-link-pin center distance.
 */
#define BALL_BALANCE_MOTOR_FULL_STEPS_PER_REV    200.0f
#define BALL_BALANCE_DRIVER_MICROSTEPS           8.0f
#define BALL_BALANCE_CRANK_RADIUS_MM             20.0f
#define BALL_BALANCE_CRANK_MAX_ANGLE_DEG         60.0f
#define BALL_BALANCE_STEPS_PER_REV               \
    (BALL_BALANCE_MOTOR_FULL_STEPS_PER_REV *     \
     BALL_BALANCE_DRIVER_MICROSTEPS)

#endif
