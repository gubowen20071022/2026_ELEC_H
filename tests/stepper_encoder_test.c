#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/StepperEncoder/stepper_encoder.h"
#include "BSP/Port/MSPM0/bsp_port_stepper_encoder.h"

static bool g_port_init_ok;
static uint16_t g_hardware_count;
static int8_t g_direction_sign;
static BspStepperEncoderPwmEvent g_pwm_event;
static uint32_t g_pwm_capture;
static uint32_t g_pwm_high_capture;
static bool g_z_pending;
static bool g_pwm_reloaded;

bool bsp_port_stepper_encoder_init(uint16_t *initial_count)
{
    if (!g_port_init_ok || (initial_count == NULL)) {
        return false;
    }
    *initial_count = g_hardware_count;
    return true;
}

uint16_t bsp_port_stepper_encoder_read_count(void)
{
    return g_hardware_count;
}

int8_t bsp_port_stepper_encoder_read_direction_sign(void)
{
    return g_direction_sign;
}

bool bsp_port_stepper_encoder_take_pwm_event(
    BspStepperEncoderPwmEvent *event, uint32_t *capture_count)
{
    if (g_pwm_event == BSP_STEPPER_ENCODER_PWM_EVENT_NONE) {
        return false;
    }
    *event = g_pwm_event;
    *capture_count = g_pwm_capture;
    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_NONE;
    return true;
}

uint32_t bsp_port_stepper_encoder_read_pwm_high_capture(void)
{
    return g_pwm_high_capture;
}

void bsp_port_stepper_encoder_reload_pwm_counter(void)
{
    g_pwm_reloaded = true;
}

uint32_t bsp_port_stepper_encoder_get_pwm_load(void)
{
    return 49999U;
}

bool bsp_port_stepper_encoder_take_z_irq(void)
{
    bool pending = g_z_pending;

    g_z_pending = false;
    return pending;
}

uint32_t bsp_port_stepper_encoder_enter_critical(void)
{
    return 0U;
}

void bsp_port_stepper_encoder_exit_critical(uint32_t key)
{
    (void)key;
}

static bool float_near(float actual, float expected, float tolerance)
{
    float difference = actual - expected;

    if (difference < 0.0f) {
        difference = -difference;
    }
    return difference <= tolerance;
}

static void test_init_and_wrap_extension(void)
{
    g_port_init_ok = false;
    g_hardware_count = 12U;
    assert(!StepperEncoder_Init());
    assert(!StepperEncoder_IsInitialized());
    g_z_pending = true;
    StepperEncoder_ZIRQHandler();
    assert(!g_z_pending);

    g_port_init_ok = true;
    g_hardware_count = 65534U;
    assert(StepperEncoder_Init());
    assert(StepperEncoder_IsInitialized());
    assert(StepperEncoder_GetCount() == 0);

    g_hardware_count = 1U;
    StepperEncoder_Tick(5U);
    assert(StepperEncoder_GetCount() == 3);

    g_hardware_count = 65534U;
    StepperEncoder_Tick(5U);
    assert(StepperEncoder_GetCount() == 0);
}

static void test_angle_zero_and_speed(void)
{
    g_port_init_ok = true;
    g_hardware_count = 100U;
    assert(StepperEncoder_Init());

    g_hardware_count = 1100U;
    StepperEncoder_Tick(5U);
    assert(StepperEncoder_GetCount() == 1000);
    assert(float_near(StepperEncoder_GetAngleDeg(), 90.0f, 0.001f));
    assert(float_near(StepperEncoder_CalcSpeedDps(100U),
                      900.0f, 0.001f));
    assert(StepperEncoder_CalcSpeedDps(0U) == 0.0f);

    StepperEncoder_SetZero();
    assert(StepperEncoder_GetCount() == 0);
    g_hardware_count = 2100U;
    StepperEncoder_Tick(5U);
    assert(StepperEncoder_GetCount() == 1000);
    assert(float_near(StepperEncoder_CalcSpeedDps(100U),
                      900.0f, 0.001f));
}

static void test_pwm_and_z_diagnostics(void)
{
    float angle;

    g_port_init_ok = true;
    g_hardware_count = 0U;
    g_direction_sign = 1;
    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_NONE;
    g_z_pending = false;
    g_pwm_reloaded = false;
    assert(StepperEncoder_Init());
    assert(!StepperEncoder_GetPwmAngleDeg(&angle));

    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_RISING;
    g_pwm_capture = 48999U;
    StepperEncoder_PwmIRQHandler();
    assert(g_pwm_reloaded);
    g_pwm_high_capture = 49749U;
    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_RISING;
    g_pwm_capture = 48999U;
    StepperEncoder_PwmIRQHandler();
    assert(StepperEncoder_GetPwmAngleDeg(&angle));
    assert(float_near(angle, 89.9f, 0.2f));

    StepperEncoder_Tick(105U);
    assert(!StepperEncoder_GetPwmAngleDeg(&angle));
    assert(!StepperEncoder_GetPwmAngleDeg(NULL));

    g_hardware_count = 4000U;
    StepperEncoder_Tick(5U);
    g_z_pending = true;
    StepperEncoder_ZIRQHandler();
    assert(StepperEncoder_GetZCount() == 1);
    assert(StepperEncoder_GetCountAtLastZ() == 4000);

    g_direction_sign = -1;
    g_z_pending = true;
    StepperEncoder_ZIRQHandler();
    assert(StepperEncoder_GetZCount() == 0);
    StepperEncoder_SetZero();
    assert(StepperEncoder_GetZCount() == 0);
    assert(StepperEncoder_GetCountAtLastZ() == 0);
}

static void test_pwm_rejects_invalid_capture(void)
{
    float angle;

    g_port_init_ok = true;
    g_hardware_count = 0U;
    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_RISING;
    g_pwm_capture = 48999U;
    g_pwm_high_capture = 49749U;
    assert(StepperEncoder_Init());
    StepperEncoder_PwmIRQHandler();

    g_pwm_event = BSP_STEPPER_ENCODER_PWM_EVENT_RISING;
    g_pwm_capture = 50000U;
    StepperEncoder_PwmIRQHandler();
    assert(!StepperEncoder_GetPwmAngleDeg(&angle));
}

int main(void)
{
    test_init_and_wrap_extension();
    test_angle_zero_and_speed();
    test_pwm_and_z_diagnostics();
    test_pwm_rejects_invalid_capture();
    puts("stepper_encoder_test: PASS");
    return 0;
}
