#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

void SYSCFG_DL_init(void);
void __WFI(void);

#define main stepper_firmware_main
#include "../empty.c"
#undef main

static Stepper42Status g_motor_init_status;
static bool g_encoder_init_status;
static bool g_closed_loop_init_status;
static bool g_target_status;
static bool g_reached;
static StepperClosedLoopFault g_fault;
static uint32_t g_now_ms;
static uint32_t g_tick_count;
static uint32_t g_process_count;
static uint32_t g_stop_count;
static uint32_t g_disable_count;
static float g_last_target_deg;

void SYSCFG_DL_init(void) {}
void __WFI(void) {}

Stepper42Status Stepper42_Init(void)
{
    return g_motor_init_status;
}

Stepper42Status Stepper42_SetEnabled(bool enabled)
{
    assert(!enabled);
    g_disable_count++;
    return STEPPER42_STATUS_OK;
}

bool StepperEncoder_Init(void)
{
    return g_encoder_init_status;
}

void StepperEncoder_Tick(uint32_t elapsed_ms)
{
    assert(elapsed_ms >= STEPPER_CLOSED_LOOP_PERIOD_MS);
    g_tick_count++;
}

bool StepperClosedLoop_Init(void)
{
    return g_closed_loop_init_status;
}

bool StepperClosedLoop_SetTargetAngle(float target_deg)
{
    g_last_target_deg = target_deg;
    return g_target_status;
}

void StepperClosedLoop_Process(void)
{
    g_process_count++;
}

void StepperClosedLoop_Stop(void)
{
    g_stop_count++;
}

StepperClosedLoopFault StepperClosedLoop_GetFault(void)
{
    return g_fault;
}

bool StepperClosedLoop_IsReached(void)
{
    return g_reached;
}

uint32_t bsp_port_time_ms(void)
{
    return g_now_ms;
}

void bsp_port_time_init(void) {}

static void reset_fakes(void)
{
    g_motor_init_status = STEPPER42_STATUS_OK;
    g_encoder_init_status = true;
    g_closed_loop_init_status = true;
    g_target_status = true;
    g_reached = false;
    g_fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_now_ms = 0U;
    g_tick_count = 0U;
    g_process_count = 0U;
    g_stop_count = 0U;
    g_disable_count = 0U;
    g_last_target_deg = 0.0f;
    g_stepper_test_state = STEPPER_TEST_INIT_FAULT;
    g_stepper_test_fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_stepper_test_last_control_ms = 0U;
    g_stepper_test_hold_started_ms = 0U;
}

static void test_clockwise_then_counterclockwise(void)
{
    reset_fakes();
    assert(stepper_test_init());
    assert(g_stepper_test_state == STEPPER_TEST_MOVING_CLOCKWISE);
    assert(g_last_target_deg == STEPPER_TEST_CLOCKWISE_TARGET_DEG);

    stepper_test_process(STEPPER_CLOSED_LOOP_PERIOD_MS - 1U);
    assert(g_process_count == 0U);

    g_reached = true;
    stepper_test_process(STEPPER_CLOSED_LOOP_PERIOD_MS);
    assert(g_stepper_test_state == STEPPER_TEST_HOLDING_CLOCKWISE);
    assert(g_tick_count == 1U);
    assert(g_process_count == 1U);

    stepper_test_process(
        STEPPER_CLOSED_LOOP_PERIOD_MS + STEPPER_TEST_HOLD_MS - 1U);
    assert(g_stepper_test_state == STEPPER_TEST_HOLDING_CLOCKWISE);

    stepper_test_process(
        (2U * STEPPER_CLOSED_LOOP_PERIOD_MS) +
        STEPPER_TEST_HOLD_MS - 1U);
    assert(g_stepper_test_state == STEPPER_TEST_MOVING_COUNTERCLOCKWISE);
    assert(g_last_target_deg == 0.0f);

    stepper_test_process(
        (3U * STEPPER_CLOSED_LOOP_PERIOD_MS) +
        STEPPER_TEST_HOLD_MS - 1U);
    assert(g_stepper_test_state == STEPPER_TEST_COMPLETE);
    assert(g_stop_count == 1U);
    assert(g_disable_count == 1U);

    stepper_test_process(UINT32_MAX);
    assert(g_tick_count == 4U);
    assert(g_process_count == 4U);
}

static void test_fault_states_are_preserved(void)
{
    reset_fakes();
    g_motor_init_status = STEPPER42_STATUS_PORT_ERROR;
    assert(!stepper_test_init());
    assert(g_stepper_test_state == STEPPER_TEST_INIT_FAULT);
    stepper_test_process(100U);
    assert(g_stepper_test_state == STEPPER_TEST_INIT_FAULT);

    reset_fakes();
    assert(stepper_test_init());
    g_fault = STEPPER_CLOSED_LOOP_FAULT_NO_ENCODER;
    stepper_test_process(STEPPER_CLOSED_LOOP_PERIOD_MS);
    assert(g_stepper_test_state == STEPPER_TEST_CLOSED_LOOP_FAULT);
    assert(g_stepper_test_fault == STEPPER_CLOSED_LOOP_FAULT_NO_ENCODER);
}

int main(void)
{
    test_clockwise_then_counterclockwise();
    test_fault_states_are_preserved();
    puts("stepper_function_test: PASS");
    return 0;
}
