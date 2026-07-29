#ifndef RACE_CONTROLLER_CONFIG_H
#define RACE_CONTROLLER_CONFIG_H

/* Set to 1 to restore the OpenMV-gated startup servo sweep. */
#ifndef RACE_STARTUP_SERVO_ENABLED
#define RACE_STARTUP_SERVO_ENABLED      0
#endif

/* Race state timing. */
#define RACE_SELECT_WINDOW_MS          5000U
#define RACE_KEY_POLL_MS               10U
#define RACE_KEY_DEBOUNCE_MS           50U
#define RACE_SELECTION_MAX_COUNT       9U
#define RACE_DISPLAY_PERIOD_MS         100U
#define RACE_STOP_PERIOD_MS            50U
#define RACE_FINISH_BEEP_MS            500U
#define RACE_MPU_STALE_MS              200U

/* MPU-only automatic lap detection. */
#define RACE_LAP_TURN_MIN_DEG          340.0f
#define RACE_LAP_TURN_MAX_DEG          380.0f
#define RACE_HEADING_TOLERANCE_DEG     15.0f
#define RACE_SQUARE_HEADING_TOLERANCE_DEG 5.0f

#endif
