#include "attitude.h"

#include <stddef.h>

#include "bsp_port_time.h"
#include "/../MPU6050/inv_mpu.h"

static AttitudeSample g_attitude_sample;
static uint32_t g_attitude_error_count;
static uint32_t g_attitude_last_poll_ms;
static bool g_attitude_ready;

int Attitude_Init(void)
{
    int status = mpu_dmp_init();

    g_attitude_ready = false;
    g_attitude_error_count = 0U;
    g_attitude_last_poll_ms = bsp_port_time_ms();
    return status;
}

void Attitude_Task(void)
{
    uint32_t now = bsp_port_time_ms();
    int status;

    if ((uint32_t)(now - g_attitude_last_poll_ms) < 10U) {
        return;
    }
    g_attitude_last_poll_ms = now;
    status = mpu_dmp_get_data(&g_attitude_sample.pitch_deg,
                              &g_attitude_sample.roll_deg,
                              &g_attitude_sample.yaw_deg);
    if (status == 0) {
        g_attitude_sample.timestamp_ms = now;
        g_attitude_ready = true;
    } else if (status == 1) {
        g_attitude_error_count++;
    }
}

bool Attitude_IsReady(void)
{
    return g_attitude_ready;
}

bool Attitude_GetLatest(AttitudeSample *sample)
{
    if ((sample == NULL) || !g_attitude_ready) {
        return false;
    }
    *sample = g_attitude_sample;
    return true;
}

uint32_t Attitude_GetErrorCount(void)
{
    return g_attitude_error_count;
}
