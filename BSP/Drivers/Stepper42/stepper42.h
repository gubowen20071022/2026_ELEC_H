/**
 * @file stepper42.h
 * @brief Interrupt-driven PWM driver for a TB6600-style step/direction interface.
 */

#ifndef STEPPER42_H
#define STEPPER42_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STEPPER42_MIN_INTERVAL_US       100U
#define STEPPER42_MAX_INTERVAL_US       5000U
#define STEPPER42_DEFAULT_INTERVAL_US   1000U
/* Board contract: PUL is active high; ENA is active low. */
#define STEPPER42_PULSE_HIGH_US         10U
#define STEPPER42_DIRECTION_SETUP_US    10U
#define STEPPER42_ENABLE_SETTLE_US      10000U
#define STEPPER42_ACCEL_START_INTERVAL_US 3000U

typedef enum {
    STEPPER42_DIRECTION_FORWARD = 0,
    STEPPER42_DIRECTION_REVERSE = 1
} Stepper42Direction;

typedef enum {
    STEPPER42_STATUS_OK = 0,
    STEPPER42_STATUS_INVALID_ARGUMENT,
    STEPPER42_STATUS_NOT_INITIALIZED,
    STEPPER42_STATUS_PORT_NOT_CONFIGURED,
    STEPPER42_STATUS_BUSY,
    STEPPER42_STATUS_POSITION_OVERFLOW,
    STEPPER42_STATUS_ABORTED,
    STEPPER42_STATUS_PORT_ERROR
} Stepper42Status;

typedef struct {
    bool initialized;
    bool enabled;
    bool moving;
    Stepper42Direction direction;
    int32_t position;
    uint32_t interval_us;
    Stepper42Status last_status;
} Stepper42State;

Stepper42Status Stepper42_Init(void);
Stepper42Status Stepper42_SetEnabled(bool enabled);
Stepper42Status Stepper42_SetDirection(Stepper42Direction direction);
Stepper42Status Stepper42_SetIntervalUs(uint32_t interval_us);
Stepper42Status Stepper42_StartSteps(int32_t steps);
Stepper42Status Stepper42_StartStepsAccel(int32_t steps);
Stepper42Status Stepper42_MoveSteps(int32_t steps);
Stepper42Status Stepper42_MoveStepsAccel(int32_t steps);
Stepper42Status Stepper42_RunForMs(uint32_t time_ms);
Stepper42Status Stepper42_RunForMsAccel(uint32_t time_ms);
Stepper42Status Stepper42_SetPosition(int32_t position);
Stepper42Status Stepper42_MoveTo(int32_t position);
void Stepper42_RequestStop(void);
void Stepper42_PulseIRQHandler(void);
bool Stepper42_GetState(Stepper42State *state);
Stepper42Status Stepper42_GetLastStatus(void);

/* STM32 source-compatible names. Inspect Stepper42_GetLastStatus() for errors. */
void Stepper_Init(void);
void Stepper_Enable(void);
void Stepper_Disable(void);
void Stepper_SetDirection(uint8_t direction);
void Stepper_ToggleDirection(void);
void Stepper_SetSpeed(uint32_t speed_us);
void Stepper_MoveSteps(int32_t steps);
void Stepper_MoveStepsAccel(int32_t steps);
void Stepper_RunTime(uint32_t time_ms);
void Stepper_RunTimeAccel(uint32_t time_ms);
void Stepper_SetPosition(int32_t position);
int32_t Stepper_GetPosition(void);
void Stepper_MoveTo(int32_t position);
void Stepper_Stop(void);
uint8_t Stepper_IsMoving(void);
void Stepper_Pin_Init(void);
void moter_run(int32_t speed, uint32_t pulse_count);
void moter_on(void);
void moter_off(void);

#ifdef __cplusplus
}
#endif

#endif /* STEPPER42_H */
