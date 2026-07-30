#ifndef WHEEL_ENCODER_H
#define WHEEL_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

#define WHEEL_ENCODER_IRQ_LEFT  (1U << 0)
#define WHEEL_ENCODER_IRQ_RIGHT (1U << 1)

bool WheelEncoder_Init(void);
void WheelEncoder_Reset(void);
void WheelEncoder_GetCounts(int32_t *left_count, int32_t *right_count);
void WheelEncoder_IRQHandler(void);

#endif
