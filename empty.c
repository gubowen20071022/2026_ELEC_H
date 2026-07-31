#include "ti_msp_dl_config.h"

#include <stdint.h>

#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Drivers/StepperEncoder/stepper_encoder.h"
#include "BSP/Port/MSPM0/bsp_port_time.h"
#include "BSP/Portable/StepperClosedLoop/stepper_closed_loop.h"
#include "BSP/Portable/StepperClosedLoop/stepper_closed_loop_config.h"

#define STEPPER_TEST_ANGLE_DEG             5.0f
#define STEPPER_TEST_HOLD_MS               1000U

/* Set to 0 if a positive encoder angle is counterclockwise on the mechanism. */
#define STEPPER_TEST_CLOCKWISE_IS_POSITIVE 1

#if STEPPER_TEST_CLOCKWISE_IS_POSITIVE
#define STEPPER_TEST_CLOCKWISE_TARGET_DEG  STEPPER_TEST_ANGLE_DEG
#else
#define STEPPER_TEST_CLOCKWISE_TARGET_DEG  (-STEPPER_TEST_ANGLE_DEG)
#endif

typedef enum {
    STEPPER_TEST_MOVING_CLOCKWISE = 0,
    STEPPER_TEST_HOLDING_CLOCKWISE,
    STEPPER_TEST_MOVING_COUNTERCLOCKWISE,
    STEPPER_TEST_COMPLETE,
    STEPPER_TEST_INIT_FAULT,
    STEPPER_TEST_COMMAND_FAULT,
    STEPPER_TEST_CLOSED_LOOP_FAULT
} StepperTestState;

volatile StepperTestState g_stepper_test_state = STEPPER_TEST_INIT_FAULT;
volatile StepperClosedLoopFault g_stepper_test_fault =
    STEPPER_CLOSED_LOOP_FAULT_NONE;

static uint32_t g_stepper_test_last_control_ms;
static uint32_t g_stepper_test_hold_started_ms;

static void stepper_test_enter_fault(StepperTestState state)
{
    StepperClosedLoop_Stop();
    g_stepper_test_fault = StepperClosedLoop_GetFault();
    g_stepper_test_state = state;
}

static bool stepper_test_init(void)
{
    if ((Stepper42_Init() != STEPPER42_STATUS_OK) ||
        !StepperEncoder_Init() || !StepperClosedLoop_Init()) {
        stepper_test_enter_fault(STEPPER_TEST_INIT_FAULT);
        return false;
    }

    g_stepper_test_fault = STEPPER_CLOSED_LOOP_FAULT_NONE;
    g_stepper_test_last_control_ms = bsp_port_time_ms();
    if (!StepperClosedLoop_SetTargetAngle(
            STEPPER_TEST_CLOCKWISE_TARGET_DEG)) {
        stepper_test_enter_fault(STEPPER_TEST_COMMAND_FAULT);
        return false;
    }

    g_stepper_test_state = STEPPER_TEST_MOVING_CLOCKWISE;
    return true;
}

static void stepper_test_process(uint32_t now_ms)
{
    uint32_t elapsed_ms =
        (uint32_t)(now_ms - g_stepper_test_last_control_ms);

    if ((g_stepper_test_state == STEPPER_TEST_COMPLETE) ||
        (g_stepper_test_state == STEPPER_TEST_INIT_FAULT) ||
        (g_stepper_test_state == STEPPER_TEST_COMMAND_FAULT) ||
        (g_stepper_test_state == STEPPER_TEST_CLOSED_LOOP_FAULT)) {
        return;
    }

    if (elapsed_ms < STEPPER_CLOSED_LOOP_PERIOD_MS) {
        return;
    }

    g_stepper_test_last_control_ms = now_ms;
    StepperEncoder_Tick(elapsed_ms);
    StepperClosedLoop_Process();
    g_stepper_test_fault = StepperClosedLoop_GetFault();
    if (g_stepper_test_fault != STEPPER_CLOSED_LOOP_FAULT_NONE) {
        stepper_test_enter_fault(STEPPER_TEST_CLOSED_LOOP_FAULT);
        return;
    }

    switch (g_stepper_test_state) {
        case STEPPER_TEST_MOVING_CLOCKWISE:
            if (StepperClosedLoop_IsReached()) {
                g_stepper_test_hold_started_ms = now_ms;
                g_stepper_test_state = STEPPER_TEST_HOLDING_CLOCKWISE;
            }
            break;

        case STEPPER_TEST_HOLDING_CLOCKWISE:
            if ((uint32_t)(now_ms - g_stepper_test_hold_started_ms) >=
                STEPPER_TEST_HOLD_MS) {
                if (!StepperClosedLoop_SetTargetAngle(0.0f)) {
                    stepper_test_enter_fault(STEPPER_TEST_COMMAND_FAULT);
                    return;
                }
                g_stepper_test_state =
                    STEPPER_TEST_MOVING_COUNTERCLOCKWISE;
            }
            break;

        case STEPPER_TEST_MOVING_COUNTERCLOCKWISE:
            if (StepperClosedLoop_IsReached()) {
                StepperClosedLoop_Stop();
                if (Stepper42_SetEnabled(false) != STEPPER42_STATUS_OK) {
                    stepper_test_enter_fault(STEPPER_TEST_COMMAND_FAULT);
                    return;
                }
                g_stepper_test_state = STEPPER_TEST_COMPLETE;
            }
            break;

        case STEPPER_TEST_COMPLETE:
        case STEPPER_TEST_INIT_FAULT:
        case STEPPER_TEST_COMMAND_FAULT:
        case STEPPER_TEST_CLOSED_LOOP_FAULT:
        default:
            break;
    }
}

int main(void)
{
    SYSCFG_DL_init();
    bsp_port_time_init();
    (void)stepper_test_init();

    for (;;) {
        stepper_test_process(bsp_port_time_ms());
        __WFI();
    }
}
