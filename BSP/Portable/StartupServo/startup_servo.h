#ifndef STARTUP_SERVO_H
#define STARTUP_SERVO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    STARTUP_SERVO_HOMING,
    STARTUP_SERVO_SWEEP_UP,
    STARTUP_SERVO_SWEEP_DOWN,
    STARTUP_SERVO_LOCKED
} StartupServoState;

void StartupServo_Init(uint32_t now_ms);
void StartupServo_Task(uint32_t now_ms, bool stop_requested);
bool StartupServo_IsLocked(void);
uint16_t StartupServo_GetAngle(void);
StartupServoState StartupServo_GetState(void);

#endif /* STARTUP_SERVO_H */
