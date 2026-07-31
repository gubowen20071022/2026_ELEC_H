#ifndef BALL_BALANCE_FEEDFORWARD_H
#define BALL_BALANCE_FEEDFORWARD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BALL_BALANCE_ACTION_HOLD = 0,
    BALL_BALANCE_ACTION_RAISE_RIGHT,
    BALL_BALANCE_ACTION_LOWER_RIGHT
} BallBalanceAction;

typedef struct {
    bool sensor_available;
    bool calibrated;
    float acceleration_mps2;
    float actuator_offset_mm;
    uint32_t target_steps;
    BallBalanceAction action;
    uint32_t timestamp_ms;
    uint32_t read_error_count;
} BallBalanceFeedforwardOutput;

void BallBalanceFeedforward_Init(uint32_t now_ms, bool sensor_available);
void BallBalanceFeedforward_Task(uint32_t now_ms, bool car_stationary);
void BallBalanceFeedforward_BeginMotion(void);
bool BallBalanceFeedforward_GetOutput(
    BallBalanceFeedforwardOutput *output);

#endif
