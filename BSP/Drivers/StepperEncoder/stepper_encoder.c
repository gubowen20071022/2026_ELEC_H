/**
 * @file stepper_encoder.c
 * @brief Extends the 16-bit TIMG8 QEI counter to a signed 32-bit position.
 */

#include "stepper_encoder.h"

#include <limits.h>
#include <stddef.h>

#include "bsp_port_stepper_encoder.h"

typedef struct {
    bool initialized;
    uint16_t last_hardware_count;
    int32_t accumulated_count;
    int32_t zero_offset;
    int32_t speed_last_count;
    volatile int32_t z_count;
    volatile int32_t count_at_last_z;
    volatile uint32_t pwm_period;
    volatile uint32_t pwm_high;
    volatile uint32_t pwm_age_ms;
    volatile bool pwm_valid;
    bool pwm_have_rise;
} StepperEncoderState;

static StepperEncoderState g_stepper_encoder;

static int32_t saturate_int32(int64_t value)
{
    if (value > INT32_MAX) {
        return INT32_MAX;
    }
    if (value < INT32_MIN) {
        return INT32_MIN;
    }
    return (int32_t)value;
}

static int32_t wrapped_delta(uint16_t current, uint16_t previous)
{
    uint16_t difference = (uint16_t)(current - previous);
    int32_t delta = (difference <= 0x7FFFU) ?
        (int32_t)difference : ((int32_t)difference - 0x10000L);

#if (STEPPER_ENCODER_AXIS_SIGN < 0)
    delta = -delta;
#endif
    return delta;
}

bool StepperEncoder_Init(void)
{
    uint16_t initial_count;

    g_stepper_encoder.initialized = false;
    g_stepper_encoder.accumulated_count = 0;
    g_stepper_encoder.zero_offset = 0;
    g_stepper_encoder.speed_last_count = 0;
    g_stepper_encoder.z_count = 0;
    g_stepper_encoder.count_at_last_z = 0;
    g_stepper_encoder.pwm_period = 0U;
    g_stepper_encoder.pwm_high = 0U;
    g_stepper_encoder.pwm_age_ms = STEPPER_ENCODER_PWM_TIMEOUT_MS + 1U;
    g_stepper_encoder.pwm_valid = false;
    g_stepper_encoder.pwm_have_rise = false;

    if (!bsp_port_stepper_encoder_init(&initial_count)) {
        return false;
    }

    g_stepper_encoder.last_hardware_count = initial_count;
    g_stepper_encoder.initialized = true;
    return true;
}

void StepperEncoder_Tick(uint32_t elapsed_ms)
{
    uint16_t current;
    int64_t next_count;
    uint32_t critical_key;

    if (!g_stepper_encoder.initialized) {
        return;
    }

    critical_key = bsp_port_stepper_encoder_enter_critical();
    current = bsp_port_stepper_encoder_read_count();
    next_count = (int64_t)g_stepper_encoder.accumulated_count +
        wrapped_delta(current, g_stepper_encoder.last_hardware_count);
    if (next_count > INT32_MAX) {
        next_count = INT32_MAX;
    } else if (next_count < INT32_MIN) {
        next_count = INT32_MIN;
    }
    g_stepper_encoder.accumulated_count = (int32_t)next_count;
    g_stepper_encoder.last_hardware_count = current;
    if (g_stepper_encoder.pwm_age_ms <=
        STEPPER_ENCODER_PWM_TIMEOUT_MS) {
        if (elapsed_ms > (UINT32_MAX - g_stepper_encoder.pwm_age_ms)) {
            g_stepper_encoder.pwm_age_ms = UINT32_MAX;
        } else {
            g_stepper_encoder.pwm_age_ms += elapsed_ms;
        }
        if (g_stepper_encoder.pwm_age_ms >
            STEPPER_ENCODER_PWM_TIMEOUT_MS) {
            g_stepper_encoder.pwm_valid = false;
        }
    }
    bsp_port_stepper_encoder_exit_critical(critical_key);
}

bool StepperEncoder_IsInitialized(void)
{
    return g_stepper_encoder.initialized;
}

int32_t StepperEncoder_GetCount(void)
{
    int64_t relative_count;

    if (!g_stepper_encoder.initialized) {
        return 0;
    }

    relative_count = (int64_t)g_stepper_encoder.accumulated_count -
        g_stepper_encoder.zero_offset;
    if (relative_count > INT32_MAX) {
        return INT32_MAX;
    }
    if (relative_count < INT32_MIN) {
        return INT32_MIN;
    }
    return (int32_t)relative_count;
}

float StepperEncoder_GetAngleDeg(void)
{
    return (float)StepperEncoder_GetCount() * 360.0f /
        (float)STEPPER_ENCODER_COUNTS_PER_REV;
}

float StepperEncoder_CalcSpeedDps(uint32_t period_ms)
{
    int32_t current;
    int64_t delta;

    if (!g_stepper_encoder.initialized || (period_ms == 0U)) {
        return 0.0f;
    }

    current = StepperEncoder_GetCount();
    delta = (int64_t)current - g_stepper_encoder.speed_last_count;
    g_stepper_encoder.speed_last_count = current;
    return (float)delta * 360000.0f /
        ((float)STEPPER_ENCODER_COUNTS_PER_REV * (float)period_ms);
}

void StepperEncoder_SetZero(void)
{
    uint32_t critical_key;

    if (!g_stepper_encoder.initialized) {
        return;
    }

    critical_key = bsp_port_stepper_encoder_enter_critical();
    g_stepper_encoder.zero_offset = g_stepper_encoder.accumulated_count;
    g_stepper_encoder.speed_last_count = 0;
    g_stepper_encoder.z_count = 0;
    g_stepper_encoder.count_at_last_z = 0;
    bsp_port_stepper_encoder_exit_critical(critical_key);
}

bool StepperEncoder_GetPwmAngleDeg(float *angle_deg)
{
    uint32_t period;
    uint32_t high;
    bool valid;
    uint32_t critical_key;
    float angle;

    if (!g_stepper_encoder.initialized || (angle_deg == NULL)) {
        return false;
    }

    critical_key = bsp_port_stepper_encoder_enter_critical();
    period = g_stepper_encoder.pwm_period;
    high = g_stepper_encoder.pwm_high;
    valid = g_stepper_encoder.pwm_valid;
    bsp_port_stepper_encoder_exit_critical(critical_key);

    if (!valid || (period == 0U) || (high == 0U) || (high >= period)) {
        return false;
    }

    angle = ((((float)high / (float)period) *
              STEPPER_ENCODER_PWM_SCALE) - 1.0f) *
        360.0f / STEPPER_ENCODER_PWM_SCALE;
    if (angle < 0.0f) {
        angle = 0.0f;
    } else if (angle >= 360.0f) {
        angle -= 360.0f;
    }
    *angle_deg = angle;
    return true;
}

int32_t StepperEncoder_GetZCount(void)
{
    return g_stepper_encoder.initialized ? g_stepper_encoder.z_count : 0;
}

int32_t StepperEncoder_GetCountAtLastZ(void)
{
    return g_stepper_encoder.initialized ?
        g_stepper_encoder.count_at_last_z : 0;
}

void StepperEncoder_PwmIRQHandler(void)
{
    BspStepperEncoderPwmEvent event;
    uint32_t capture_count;
    uint32_t load = bsp_port_stepper_encoder_get_pwm_load();

    while (bsp_port_stepper_encoder_take_pwm_event(
               &event, &capture_count)) {
        if (event == BSP_STEPPER_ENCODER_PWM_EVENT_RISING) {
            uint32_t high_capture =
                bsp_port_stepper_encoder_read_pwm_high_capture();

            if (g_stepper_encoder.pwm_have_rise &&
                (capture_count <= load) && (high_capture <= load)) {
                uint32_t period = load - capture_count;
                uint32_t high = load - high_capture;

                if ((period > 0U) && (high > 0U) && (high < period)) {
                    g_stepper_encoder.pwm_period = period;
                    g_stepper_encoder.pwm_high = high;
                    g_stepper_encoder.pwm_age_ms = 0U;
                    g_stepper_encoder.pwm_valid = true;
                }
            }
            g_stepper_encoder.pwm_have_rise = true;
            bsp_port_stepper_encoder_reload_pwm_counter();
        }
    }
}

void StepperEncoder_ZIRQHandler(void)
{
    int32_t edge_count;
    int8_t direction;

    if (!bsp_port_stepper_encoder_take_z_irq()) {
        return;
    }
    if (!g_stepper_encoder.initialized) {
        return;
    }

    edge_count = saturate_int32(
        (int64_t)g_stepper_encoder.accumulated_count +
        wrapped_delta(bsp_port_stepper_encoder_read_count(),
                      g_stepper_encoder.last_hardware_count) -
        g_stepper_encoder.zero_offset);
    direction = bsp_port_stepper_encoder_read_direction_sign();
#if (STEPPER_ENCODER_AXIS_SIGN < 0)
    direction = (int8_t)-direction;
#endif
    g_stepper_encoder.z_count = saturate_int32(
        (int64_t)g_stepper_encoder.z_count + direction);
    g_stepper_encoder.count_at_last_z = edge_count;
}
