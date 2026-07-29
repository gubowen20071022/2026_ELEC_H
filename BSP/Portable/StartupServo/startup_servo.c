#include "startup_servo.h"

#include "../../Drivers/Servo/servo.h"

#define STARTUP_SERVO_MIN_ANGLE_DEG       0U
#define STARTUP_SERVO_MAX_ANGLE_DEG       270U
#define STARTUP_SERVO_STEP_DEG            5U
#define STARTUP_SERVO_STEP_PERIOD_MS      50U
#define STARTUP_SERVO_MAX_CATCHUP_STEPS   8U

static StartupServoState g_state = STARTUP_SERVO_HOMING;
static uint16_t g_current_angle = STARTUP_SERVO_MIN_ANGLE_DEG;
static uint32_t g_last_step_ms;

static void startup_servo_step_once(void)
{
    switch (g_state) {
        case STARTUP_SERVO_HOMING:
            if (g_current_angle <= STARTUP_SERVO_STEP_DEG) {
                g_current_angle = STARTUP_SERVO_MIN_ANGLE_DEG;
                g_state = STARTUP_SERVO_SWEEP_UP;
            } else {
                g_current_angle -= STARTUP_SERVO_STEP_DEG;
            }
            break;

        case STARTUP_SERVO_SWEEP_UP:
            if (g_current_angle >=
                (STARTUP_SERVO_MAX_ANGLE_DEG - STARTUP_SERVO_STEP_DEG)) {
                g_current_angle = STARTUP_SERVO_MAX_ANGLE_DEG;
                g_state = STARTUP_SERVO_SWEEP_DOWN;
            } else {
                g_current_angle += STARTUP_SERVO_STEP_DEG;
            }
            break;

        case STARTUP_SERVO_SWEEP_DOWN:
            if (g_current_angle <= STARTUP_SERVO_STEP_DEG) {
                g_current_angle = STARTUP_SERVO_MIN_ANGLE_DEG;
                g_state = STARTUP_SERVO_SWEEP_UP;
            } else {
                g_current_angle -= STARTUP_SERVO_STEP_DEG;
            }
            break;

        case STARTUP_SERVO_LOCKED:
        default:
            return;
    }

    Servo270_SetAngle(g_current_angle);
}

void StartupServo_Init(uint32_t now_ms)
{
    g_current_angle = Servo270_GetAngle();
    if (g_current_angle > STARTUP_SERVO_MAX_ANGLE_DEG) {
        g_current_angle = STARTUP_SERVO_MAX_ANGLE_DEG;
        Servo270_SetAngle(g_current_angle);
    }

    g_state = (g_current_angle == STARTUP_SERVO_MIN_ANGLE_DEG) ?
              STARTUP_SERVO_SWEEP_UP : STARTUP_SERVO_HOMING;
    g_last_step_ms = now_ms;
}

void StartupServo_Task(uint32_t now_ms, bool stop_requested)
{
    uint32_t elapsed_ms;
    uint32_t step_count;

    if (g_state == STARTUP_SERVO_LOCKED) {
        return;
    }
    if (stop_requested) {
        g_state = STARTUP_SERVO_LOCKED;
        return;
    }

    elapsed_ms = (uint32_t)(now_ms - g_last_step_ms);
    if (elapsed_ms < STARTUP_SERVO_STEP_PERIOD_MS) {
        return;
    }

    step_count = elapsed_ms / STARTUP_SERVO_STEP_PERIOD_MS;
    if (step_count > STARTUP_SERVO_MAX_CATCHUP_STEPS) {
        step_count = STARTUP_SERVO_MAX_CATCHUP_STEPS;
        g_last_step_ms = now_ms;
    } else {
        g_last_step_ms += step_count * STARTUP_SERVO_STEP_PERIOD_MS;
    }

    while (step_count > 0U) {
        startup_servo_step_once();
        step_count--;
    }
}

bool StartupServo_IsLocked(void)
{
    return g_state == STARTUP_SERVO_LOCKED;
}

uint16_t StartupServo_GetAngle(void)
{
    return g_current_angle;
}

StartupServoState StartupServo_GetState(void)
{
    return g_state;
}
