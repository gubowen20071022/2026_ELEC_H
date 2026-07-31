#include "ball_balance_feedforward.h"

#include <math.h>
#include <stddef.h>

#include "ball_balance_feedforward_config.h"
#include "../../Drivers/MPU6050/mpu6050.h"

#if BALL_BALANCE_LONGITUDINAL_AXIS > 2U
#error "BALL_BALANCE_LONGITUDINAL_AXIS must be 0, 1, or 2"
#endif

typedef struct {
    BallBalanceFeedforwardOutput output;
    float zero_raw;
    float filtered_acceleration_mps2;
    uint32_t zero_sample_count;
    uint32_t last_sample_ms;
    bool zero_initialized;
    bool motion_started;
    bool hardware_enabled;
} BallBalanceFeedforwardState;

static BallBalanceFeedforwardState g_feedforward;

static float absolute_float(float value)
{
    return (value < 0.0f) ? -value : value;
}

static float clamp_float(float value, float minimum, float maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

static uint32_t rounded_positive(float value)
{
    if (value <= 0.0f) {
        return 0U;
    }
    return (uint32_t)(value + 0.5f);
}

static void set_hold_output(uint32_t now_ms)
{
    g_feedforward.output.acceleration_mps2 = 0.0f;
    g_feedforward.output.actuator_offset_mm = 0.0f;
    g_feedforward.output.target_steps = 0U;
    g_feedforward.output.action = BALL_BALANCE_ACTION_HOLD;
    g_feedforward.output.timestamp_ms = now_ms;
}

static void update_zero(float raw, uint32_t now_ms)
{
    if (!g_feedforward.zero_initialized) {
        g_feedforward.zero_raw = raw;
        g_feedforward.zero_initialized = true;
    } else {
        g_feedforward.zero_raw +=
            BALL_BALANCE_ZERO_FILTER_ALPHA *
            (raw - g_feedforward.zero_raw);
    }

    if (g_feedforward.zero_sample_count < UINT32_MAX) {
        g_feedforward.zero_sample_count++;
    }
    g_feedforward.output.calibrated =
        (g_feedforward.zero_sample_count >=
         BALL_BALANCE_ZERO_MIN_SAMPLES);
    g_feedforward.filtered_acceleration_mps2 = 0.0f;
    set_hold_output(now_ms);
}

static void update_compensation(float raw, uint32_t now_ms)
{
    float raw_delta;
    float acceleration_mps2;
    float effective_acceleration_mps2;
    float actuator_offset_mm;
    float crank_angle_rad;
    float crank_max_angle_rad;
    float crank_max_offset_mm;
    float target_steps;

    if (!g_feedforward.output.calibrated) {
        set_hold_output(now_ms);
        return;
    }

    raw_delta = (raw - g_feedforward.zero_raw) *
                BALL_BALANCE_FORWARD_ACCEL_SIGN;
    acceleration_mps2 =
        (raw_delta / BALL_BALANCE_ACCEL_LSB_PER_G) *
        BALL_BALANCE_GRAVITY_MPS2;
    g_feedforward.filtered_acceleration_mps2 +=
        BALL_BALANCE_ACCEL_FILTER_ALPHA *
        (acceleration_mps2 -
         g_feedforward.filtered_acceleration_mps2);

    effective_acceleration_mps2 =
        g_feedforward.filtered_acceleration_mps2;
    if (absolute_float(effective_acceleration_mps2) <
        BALL_BALANCE_ACCEL_DEADBAND_MPS2) {
        effective_acceleration_mps2 = 0.0f;
    }

    /*
     * In the accelerating car frame, equilibrium requires
     * tan(theta) = -a_car/g.  With the left end hinged, the right-end
     * height offset is L*tan(theta) = -L*a_car/g.
     */
    actuator_offset_mm =
        -BALL_BALANCE_LEVER_LENGTH_M *
        effective_acceleration_mps2 /
        BALL_BALANCE_GRAVITY_MPS2 * 1000.0f;
    crank_max_angle_rad =
        BALL_BALANCE_CRANK_MAX_ANGLE_DEG *
        3.14159265358979323846f / 180.0f;
    crank_max_offset_mm =
        BALL_BALANCE_CRANK_RADIUS_MM * sinf(crank_max_angle_rad);
    actuator_offset_mm = clamp_float(
        actuator_offset_mm,
        -crank_max_offset_mm,
        crank_max_offset_mm);
    actuator_offset_mm = clamp_float(
        actuator_offset_mm,
        -BALL_BALANCE_MAX_ACTUATOR_OFFSET_MM,
        BALL_BALANCE_MAX_ACTUATOR_OFFSET_MM);
    crank_angle_rad = asinf(
        actuator_offset_mm / BALL_BALANCE_CRANK_RADIUS_MM);
    target_steps =
        absolute_float(crank_angle_rad) /
        (2.0f * 3.14159265358979323846f) *
        BALL_BALANCE_STEPS_PER_REV;

    g_feedforward.output.acceleration_mps2 =
        effective_acceleration_mps2;
    g_feedforward.output.actuator_offset_mm = actuator_offset_mm;
    g_feedforward.output.target_steps = rounded_positive(target_steps);
    if (actuator_offset_mm > 0.0f) {
        g_feedforward.output.action =
            BALL_BALANCE_ACTION_RAISE_RIGHT;
    } else if (actuator_offset_mm < 0.0f) {
        g_feedforward.output.action =
            BALL_BALANCE_ACTION_LOWER_RIGHT;
    } else {
        g_feedforward.output.action = BALL_BALANCE_ACTION_HOLD;
    }
    g_feedforward.output.timestamp_ms = now_ms;
}

void BallBalanceFeedforward_Init(uint32_t now_ms, bool sensor_available)
{
    g_feedforward.output.sensor_available = sensor_available;
    g_feedforward.output.calibrated = false;
    g_feedforward.output.read_error_count = 0U;
    g_feedforward.zero_raw = 0.0f;
    g_feedforward.filtered_acceleration_mps2 = 0.0f;
    g_feedforward.zero_sample_count = 0U;
    g_feedforward.last_sample_ms = now_ms;
    g_feedforward.zero_initialized = false;
    g_feedforward.motion_started = false;
    g_feedforward.hardware_enabled = sensor_available;
    set_hold_output(now_ms);
}

void BallBalanceFeedforward_Task(uint32_t now_ms, bool car_stationary)
{
    short raw_acceleration[3];
    float longitudinal_raw;

    if (!g_feedforward.hardware_enabled) {
        return;
    }
    if ((uint32_t)(now_ms - g_feedforward.last_sample_ms) <
        BALL_BALANCE_SAMPLE_PERIOD_MS) {
        return;
    }
    g_feedforward.last_sample_ms = now_ms;

    if (MPU6050_ReadAcc(raw_acceleration) != 0) {
        g_feedforward.output.sensor_available = false;
        if (g_feedforward.output.read_error_count < UINT32_MAX) {
            g_feedforward.output.read_error_count++;
        }
        set_hold_output(now_ms);
        return;
    }

    g_feedforward.output.sensor_available = true;
    longitudinal_raw =
        (float)raw_acceleration[BALL_BALANCE_LONGITUDINAL_AXIS];
    if (car_stationary && !g_feedforward.motion_started) {
        update_zero(longitudinal_raw, now_ms);
    } else {
        update_compensation(longitudinal_raw, now_ms);
    }
}

void BallBalanceFeedforward_BeginMotion(void)
{
    g_feedforward.motion_started = true;
    g_feedforward.filtered_acceleration_mps2 = 0.0f;
}

bool BallBalanceFeedforward_GetOutput(
    BallBalanceFeedforwardOutput *output)
{
    if (output == NULL) {
        return false;
    }
    *output = g_feedforward.output;
    return true;
}
