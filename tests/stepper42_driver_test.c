#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Port/MSPM0/bsp_port_stepper42.h"

#define TEST_PULSE_CAPACITY 128U

static BspStepper42PortStatus g_init_status;
static BspStepper42PortStatus g_line_status;
static bool g_port_enabled;
static bool g_port_reverse;
static bool g_timer_running;
static bool g_auto_irq;
static uint32_t g_enable_delay_us;
static uint32_t g_delay_before_start_us;
static uint32_t g_period_us[TEST_PULSE_CAPACITY];
static uint32_t g_current_period_us;
static uint32_t g_pulse_count;
static uint32_t g_start_count;
static uint32_t g_update_count;
static uint32_t g_fail_update_at;
static uint32_t g_stop_after_pulses;
static bool g_all_pulses_saw_moving;

static void simulate_pulse_irq(void)
{
    assert(g_timer_running);
    assert(g_pulse_count < TEST_PULSE_CAPACITY);
    g_all_pulses_saw_moving =
        g_all_pulses_saw_moving && (Stepper_IsMoving() != 0U);
    g_period_us[g_pulse_count] = g_current_period_us;
    g_pulse_count++;
    if ((g_stop_after_pulses != 0U) &&
        (g_pulse_count == g_stop_after_pulses)) {
        Stepper42_RequestStop();
    }
    Stepper42_PulseIRQHandler();
}

BspStepper42PortStatus bsp_port_stepper42_init_safe(void)
{
    g_port_enabled = false;
    g_port_reverse = false;
    g_timer_running = false;
    return g_init_status;
}

BspStepper42PortStatus bsp_port_stepper42_set_enabled(bool enabled)
{
    if (g_line_status == BSP_STEPPER42_PORT_STATUS_OK) {
        g_port_enabled = enabled;
    }
    return g_line_status;
}

BspStepper42PortStatus bsp_port_stepper42_set_direction(bool reverse)
{
    if (g_line_status == BSP_STEPPER42_PORT_STATUS_OK) {
        g_port_reverse = reverse;
    }
    return g_line_status;
}

BspStepper42PortStatus bsp_port_stepper42_start_pulses(uint32_t period_us)
{
    g_start_count++;
    g_delay_before_start_us = g_enable_delay_us;
    g_current_period_us = period_us;
    g_timer_running = true;
    if (g_auto_irq) {
        while (g_timer_running) {
            simulate_pulse_irq();
        }
    }
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_update_period(uint32_t period_us)
{
    g_update_count++;
    if ((g_fail_update_at != 0U) &&
        (g_update_count == g_fail_update_at)) {
        return BSP_STEPPER42_PORT_STATUS_ERROR;
    }
    g_current_period_us = period_us;
    return BSP_STEPPER42_PORT_STATUS_OK;
}

BspStepper42PortStatus bsp_port_stepper42_stop_pulses(void)
{
    g_timer_running = false;
    return BSP_STEPPER42_PORT_STATUS_OK;
}

bool bsp_port_stepper42_take_pulse_irq(void)
{
    return true;
}

void bsp_port_stepper42_delay_us(uint32_t delay_us)
{
    g_enable_delay_us += delay_us;
}

static void reset_fake_port(void)
{
    uint32_t index;

    g_init_status = BSP_STEPPER42_PORT_STATUS_OK;
    g_line_status = BSP_STEPPER42_PORT_STATUS_OK;
    g_port_enabled = false;
    g_port_reverse = false;
    g_timer_running = false;
    g_auto_irq = true;
    g_enable_delay_us = 0U;
    g_delay_before_start_us = 0U;
    g_current_period_us = 0U;
    g_pulse_count = 0U;
    g_start_count = 0U;
    g_update_count = 0U;
    g_fail_update_at = 0U;
    g_stop_after_pulses = 0U;
    g_all_pulses_saw_moving = true;
    for (index = 0U; index < TEST_PULSE_CAPACITY; index++) {
        g_period_us[index] = 0U;
    }
}

static Stepper42State get_state(void)
{
    Stepper42State state;

    assert(Stepper42_GetState(&state));
    return state;
}

static void test_initialization_and_port_status(void)
{
    Stepper42State state;

    reset_fake_port();
    g_init_status = BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED;
    assert(Stepper42_Init() == STEPPER42_STATUS_PORT_NOT_CONFIGURED);
    state = get_state();
    assert(!state.initialized);
    assert(!state.enabled);
    assert(state.position == 0);
    assert(state.interval_us == STEPPER42_DEFAULT_INTERVAL_US);
    assert(!Stepper42_GetState(NULL));

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    state = get_state();
    assert(state.initialized);
    assert(!state.enabled);
    assert(state.direction == STEPPER42_DIRECTION_FORWARD);
    assert(Stepper42_MoveSteps(0) == STEPPER42_STATUS_OK);
    assert(!g_port_enabled);
    assert(g_enable_delay_us == 0U);
}

static void test_nonblocking_fixed_motion(void)
{
    Stepper42State state;

    reset_fake_port();
    g_auto_irq = false;
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_StartSteps(3) == STEPPER42_STATUS_OK);
    assert(g_timer_running);
    assert(g_start_count == 1U);
    assert(g_current_period_us == 1010U);
    assert(Stepper_IsMoving() != 0U);
    assert(Stepper42_SetIntervalUs(800U) == STEPPER42_STATUS_BUSY);

    simulate_pulse_irq();
    assert(get_state().position == 1);
    assert(g_timer_running);
    simulate_pulse_irq();
    simulate_pulse_irq();
    state = get_state();
    assert(state.position == 3);
    assert(!state.moving);
    assert(!g_timer_running);
    assert(g_all_pulses_saw_moving);
}

static void test_fixed_motion_and_enable(void)
{
    Stepper42State state;

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_MoveSteps(3) == STEPPER42_STATUS_OK);
    assert(g_port_enabled);
    assert(g_enable_delay_us == STEPPER42_ENABLE_SETTLE_US);
    assert(g_delay_before_start_us == STEPPER42_ENABLE_SETTLE_US);
    assert(g_pulse_count == 3U);
    assert(g_period_us[0] == 1010U);

    assert(Stepper42_MoveSteps(-2) == STEPPER42_STATUS_OK);
    assert(g_port_reverse);
    assert(g_enable_delay_us ==
           (STEPPER42_ENABLE_SETTLE_US + STEPPER42_DIRECTION_SETUP_US));
    assert(g_delay_before_start_us == g_enable_delay_us);
    assert(Stepper42_SetDirection(STEPPER42_DIRECTION_REVERSE) ==
           STEPPER42_STATUS_OK);
    assert(g_enable_delay_us ==
           (STEPPER42_ENABLE_SETTLE_US + STEPPER42_DIRECTION_SETUP_US));
    state = get_state();
    assert(state.position == 1);
    assert(!state.moving);
    assert(Stepper42_SetEnabled(false) == STEPPER42_STATUS_OK);
    assert(!g_port_enabled);
}

static void test_interval_and_acceleration_boundaries(void)
{
    uint32_t index;

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_SetIntervalUs(99U) ==
           STEPPER42_STATUS_INVALID_ARGUMENT);
    assert(Stepper42_SetIntervalUs(5001U) ==
           STEPPER42_STATUS_INVALID_ARGUMENT);
    assert(Stepper42_SetIntervalUs(1000U) == STEPPER42_STATUS_OK);
    assert(Stepper42_MoveStepsAccel(8) == STEPPER42_STATUS_OK);
    assert(g_pulse_count == 8U);
    assert(g_period_us[0] == 3010U);
    for (index = 1U; index < 7U; index++) {
        assert(g_period_us[index] == 1010U);
    }
    assert(g_period_us[7] == 3010U);

    g_pulse_count = 0U;
    g_update_count = 0U;
    assert(Stepper42_SetPosition(0) == STEPPER42_STATUS_OK);
    assert(Stepper42_SetIntervalUs(5000U) == STEPPER42_STATUS_OK);
    assert(Stepper42_MoveStepsAccel(4) == STEPPER42_STATUS_OK);
    assert(g_pulse_count == 4U);
    assert(g_period_us[0] == 5010U);
    assert(g_period_us[1] == 5010U);
    assert(g_period_us[2] == 5010U);
    assert(g_period_us[3] == 3010U);

    g_pulse_count = 0U;
    Stepper_SetSpeed(99U);
    Stepper_MoveSteps(1);
    assert(g_period_us[0] == 110U);
    g_pulse_count = 0U;
    Stepper_SetSpeed(5001U);
    Stepper_MoveSteps(1);
    assert(g_period_us[0] == 5010U);
}

static void test_position_and_signed_boundaries(void)
{
    Stepper42State state;

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_SetPosition(INT32_MAX) == STEPPER42_STATUS_OK);
    assert(Stepper42_MoveSteps(1) == STEPPER42_STATUS_POSITION_OVERFLOW);
    assert(g_pulse_count == 0U);

    assert(Stepper42_SetPosition(-1) == STEPPER42_STATUS_OK);
    assert(Stepper42_MoveSteps(INT32_MIN) ==
           STEPPER42_STATUS_POSITION_OVERFLOW);
    assert(g_pulse_count == 0U);

    assert(Stepper42_SetPosition(INT32_MAX) == STEPPER42_STATUS_OK);
    g_stop_after_pulses = 1U;
    assert(Stepper42_MoveTo(INT32_MIN) == STEPPER42_STATUS_ABORTED);
    state = get_state();
    assert(state.position == (INT32_MAX - 1));
    assert(!state.moving);

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_SetPosition(INT32_MAX - 1) == STEPPER42_STATUS_OK);
    assert(Stepper42_RunForMsAccel(10U) ==
           STEPPER42_STATUS_POSITION_OVERFLOW);
    assert(g_pulse_count == 1U);
    assert(get_state().position == INT32_MAX);
}

static void test_stop_and_port_failure(void)
{
    Stepper42State state;

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    g_stop_after_pulses = 2U;
    assert(Stepper42_MoveStepsAccel(20) == STEPPER42_STATUS_ABORTED);
    assert(g_pulse_count == 2U);
    assert(get_state().position == 2);

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    g_fail_update_at = 1U;
    assert(Stepper42_MoveSteps(3) == STEPPER42_STATUS_PORT_ERROR);
    state = get_state();
    assert(state.position == 1);
    assert(!state.moving);
    assert(!state.enabled);
    assert(!g_port_enabled);
}

static void test_timed_runs(void)
{
    uint32_t index;
    uint64_t elapsed_us = 0U;

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_RunForMs(1U) == STEPPER42_STATUS_OK);
    assert(g_pulse_count == 0U);
    assert(!g_port_enabled);

    assert(Stepper42_RunForMs(3U) == STEPPER42_STATUS_OK);
    assert(g_pulse_count == 2U);
    assert(get_state().position == 2);

    reset_fake_port();
    assert(Stepper42_Init() == STEPPER42_STATUS_OK);
    assert(Stepper42_SetIntervalUs(1000U) == STEPPER42_STATUS_OK);
    assert(Stepper42_RunForMsAccel(20U) == STEPPER42_STATUS_OK);
    assert(g_pulse_count > 0U);
    for (index = 0U; index < g_pulse_count; index++) {
        elapsed_us += g_period_us[index];
        assert(g_period_us[index] >=
               (STEPPER42_PULSE_HIGH_US + STEPPER42_MIN_INTERVAL_US));
        assert(g_period_us[index] <=
               (STEPPER42_PULSE_HIGH_US + STEPPER42_MAX_INTERVAL_US));
    }
    assert(elapsed_us <= 20000U);
}

static void test_compatibility_api(void)
{
    reset_fake_port();
    Stepper_Pin_Init();
    assert(Stepper42_GetLastStatus() == STEPPER42_STATUS_OK);
    moter_run(-800, 3U);
    assert(Stepper42_GetLastStatus() == STEPPER42_STATUS_OK);
    assert(g_pulse_count == 3U);
    assert(g_port_reverse);
    assert(g_period_us[0] == 1600U);
    assert(Stepper_GetPosition() == -3);
    assert(g_all_pulses_saw_moving);

    g_pulse_count = 0U;
    moter_run(INT32_MIN, 1U);
    assert(Stepper42_GetLastStatus() ==
           STEPPER42_STATUS_INVALID_ARGUMENT);
    assert(g_pulse_count == 0U);
    moter_off();
    assert(!g_port_enabled);
}

int main(void)
{
    test_initialization_and_port_status();
    test_nonblocking_fixed_motion();
    test_fixed_motion_and_enable();
    test_interval_and_acceleration_boundaries();
    test_position_and_signed_boundaries();
    test_stop_and_port_failure();
    test_timed_runs();
    test_compatibility_api();
    puts("stepper42_driver_test: PASS");
    return 0;
}
