#ifndef SQUARE_LINE_TRACKER_CONFIG_H
#define SQUARE_LINE_TRACKER_CONFIG_H

/* State-machine timing. */
#define SQUARE_CONTROL_PERIOD_MS             5U
#define SQUARE_APPROACH_STRAIGHT_MS          150U
#define SQUARE_YAW_CONTROL_PERIOD_MS         10U
#define SQUARE_TURN_TIMEOUT_MS               2000U

/* The existing LineWalking convention is 0 = black, nonzero = white. */
#define SQUARE_CORNER_LEFT_SENSOR_COUNT      5U
#define SQUARE_CORNER_LEFT_BLACK_MIN         4U
#define SQUARE_CORNER_CONFIRM_COUNT          2U

/* Positive yaw offset is the configured left turn for the current chassis. */
#define SQUARE_TURN_YAW_OFFSET_DEG           90.0f
#define SQUARE_TURN_COMPLETE_TOLERANCE_DEG   10.0f
#define SQUARE_TURN_OUTPUT_SIGN              1.0f

/* MPU yaw PID used only while pivoting at a square corner. */
#define SQUARE_TURN_KP                       25.0f
#define SQUARE_TURN_KI                       0.0f
#define SQUARE_TURN_KD                       0.8f
#define SQUARE_TURN_LIMIT                    2200.0f
#define SQUARE_TURN_INTEGRAL_LIMIT           100.0f

#endif
