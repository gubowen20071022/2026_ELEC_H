#include <assert.h>

#include "BSP/Portable/PID/pid.h"

static bool float_near(float actual, float expected)
{
    float difference = actual - expected;

    if (difference < 0.0f) {
        difference = -difference;
    }
    return difference < 0.001f;
}

int main(void)
{
    PID_t pid;

    PID_Init(&pid, 1.0f, 1.0f, 1.0f);
    PID_SetOutputLimits(&pid, -100.0f, 100.0f);
    PID_SetIntegralLimits(&pid, -0.3f, 0.3f);

    assert(float_near(PID_UpdateDt(&pid, 2.0f, 0.1f), 2.2f));
    assert(float_near(PID_UpdateDt(&pid, 2.0f, 0.1f), 2.3f));
    assert(float_near(pid.integral, 0.3f));
    assert(float_near(PID_UpdateDt(&pid, 4.0f, 0.1f), 24.3f));

    PID_Reset(&pid);
    assert(!pid.has_prev_error);
    assert(float_near(pid.integral, 0.0f));
    assert(float_near(PID_Update(&pid, 200.0f), 100.0f));
    return 0;
}
