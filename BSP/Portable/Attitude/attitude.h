#ifndef ATTITUDE_H
#define ATTITUDE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float pitch_deg;
    float roll_deg;
    float yaw_deg;
    uint32_t timestamp_ms;
} AttitudeSample;

int Attitude_Init(void);
void Attitude_Task(void);
bool Attitude_IsReady(void);
bool Attitude_GetLatest(AttitudeSample *sample);
uint32_t Attitude_GetErrorCount(void);

#endif
