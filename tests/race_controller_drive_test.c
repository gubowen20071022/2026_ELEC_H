#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "BSP/Drivers/Key/key.h"
#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Drivers/StepperEncoder/stepper_encoder.h"
#include "BSP/Portable/RaceController/race_controller.h"
#include "BSP/Portable/StepperClosedLoop/stepper_closed_loop.h"
#include "BSP/Portable/VehicleMotion/ball_balance_feedforward.h"

static uint32_t g_now_ms;
static bool g_k1_pressed;
static bool g_chassis_armed;
static bool g_chassis_accept_command;
static uint32_t g_brake_count;
static uint32_t g_line_call_count;
static int16_t g_last_forward_command;
static int32_t g_left_count;
static int32_t g_right_count;
static uint16_t g_sensor_values[8];
static char g_ui_status[22];
static uint32_t g_ui_elapsed_ms;
static unsigned int g_stepper_init_count;
static unsigned int g_attitude_init_count;
static unsigned int g_encoder_init_count;
static unsigned int g_encoder_read_count;
static unsigned int g_encoder_timer_init_count;
static uint32_t g_encoder_sample_ticks;
static uint32_t g_event_sequence;
static uint32_t g_line_event_sequence;
static uint32_t g_attitude_event_sequence;
static Stepper42Status g_stepper_init_status;
static int g_attitude_init_status;

void bsp_port_time_init(void) {}
uint32_t bsp_port_time_ms(void) { return g_now_ms; }
void USART_Init(void) {}
void bsp_port_openmv_uart_init(void) {}
void Grayscale_Sensor_Init(void) {}
void Grayscale_Sensor_Read_All(uint16_t *values)
{
    memcpy(values, g_sensor_values, sizeof(g_sensor_values));
}
void Key_Init(void) {}
bool Key_IsPressed(KeyId_t key)
{
    return (key == KEY_ID_K1) && g_k1_pressed;
}

bool WheelEncoder_Init(void)
{
    g_encoder_init_count++;
    return true;
}
void WheelEncoder_Reset(void)
{
    g_left_count = 0;
    g_right_count = 0;
}
void WheelEncoder_GetCounts(int32_t *left_count, int32_t *right_count)
{
    g_encoder_read_count++;
    *left_count = g_left_count;
    *right_count = g_right_count;
}

bool bsp_port_encoder_sample_timer_init(void)
{
    g_encoder_timer_init_count++;
    return true;
}
void bsp_port_encoder_sample_timer_reset(void)
{
    g_encoder_sample_ticks = 0U;
}
uint32_t bsp_port_encoder_sample_timer_take_ticks(void)
{
    uint32_t ticks = g_encoder_sample_ticks;

    g_encoder_sample_ticks = 0U;
    return ticks;
}

bool ChassisDrive_Init(void)
{
    g_chassis_armed = false;
    return true;
}
bool ChassisDrive_SetArmed(bool armed)
{
    g_chassis_armed = armed;
    return true;
}
bool ChassisDrive_SetMotion(int16_t forward, int16_t turn)
{
    (void)turn;
    if (!g_chassis_armed || !g_chassis_accept_command) {
        return false;
    }
    g_last_forward_command = forward;
    return true;
}
void ChassisDrive_Stop(void) {}
void ChassisDrive_Brake(void) { g_brake_count++; }

Stepper42Status Stepper42_Init(void)
{
    g_stepper_init_count++;
    return g_stepper_init_status;
}
bool StepperEncoder_Init(void) { return true; }
void StepperEncoder_Tick(uint32_t elapsed_ms) { (void)elapsed_ms; }
bool StepperClosedLoop_Init(void) { return true; }
void StepperClosedLoop_Process(void) {}
int Attitude_Init(void)
{
    g_attitude_init_count++;
    return g_attitude_init_status;
}
void Attitude_Task(void)
{
    g_attitude_event_sequence = ++g_event_sequence;
}
void BallBalanceFeedforward_Init(uint32_t now_ms, bool sensor_available)
{
    (void)now_ms;
    (void)sensor_available;
}
void BallBalanceFeedforward_Task(uint32_t now_ms, bool car_stationary)
{
    (void)now_ms;
    (void)car_stationary;
}
void BallBalanceFeedforward_BeginMotion(void) {}
bool BallBalanceFeedforward_GetOutput(
    BallBalanceFeedforwardOutput *output)
{
    memset(output, 0, sizeof(*output));
    return true;
}

void LineWalking_Reset(void) {}
bool LineWalkingAtSpeed(const uint16_t sensor_data[8], int16_t forward)
{
    (void)sensor_data;
    g_line_event_sequence = ++g_event_sequence;
    g_line_call_count++;
    g_last_forward_command = forward;
    return g_chassis_accept_command;
}

void RaceControllerUI_Init(void) {}
void RaceControllerUI_Task(uint32_t now_ms) { (void)now_ms; }
void RaceControllerUI_SetBalanceTelemetry(
    const BallBalanceFeedforwardOutput *balance)
{
    (void)balance;
}
void RaceControllerUI_ShowTelemetry(const char *status,
                                    uint32_t elapsed_ms,
                                    float distance_m,
                                    float speed_mps)
{
    (void)distance_m;
    (void)speed_mps;
    strncpy(g_ui_status, status, sizeof(g_ui_status) - 1U);
    g_ui_status[sizeof(g_ui_status) - 1U] = '\0';
    g_ui_elapsed_ms = elapsed_ms;
}

static void set_black_mask(uint8_t black_mask)
{
    for (uint8_t index = 0U; index < 8U; index++) {
        g_sensor_values[index] =
            ((black_mask & (uint8_t)(1U << index)) != 0U) ? 0U : 1U;
    }
}

static void run_at(uint32_t now_ms)
{
    g_now_ms = now_ms;
    RaceController_Loop();
}

static void reset_test(void)
{
    g_now_ms = 0U;
    g_k1_pressed = false;
    g_chassis_accept_command = true;
    g_brake_count = 0U;
    g_line_call_count = 0U;
    g_last_forward_command = 0;
    g_left_count = 0;
    g_right_count = 0;
    g_ui_status[0] = '\0';
    g_ui_elapsed_ms = 0U;
    g_stepper_init_count = 0U;
    g_attitude_init_count = 0U;
    g_encoder_init_count = 0U;
    g_encoder_read_count = 0U;
    g_encoder_timer_init_count = 0U;
    g_encoder_sample_ticks = 0U;
    g_event_sequence = 0U;
    g_line_event_sequence = 0U;
    g_attitude_event_sequence = 0U;
    g_stepper_init_status = STEPPER42_STATUS_OK;
    g_attitude_init_status = 0;
    set_black_mask(0x3CU);
    RaceController_Init();
}

int main(void)
{
    reset_test();
    assert(RaceController_GetState() == RACE_STATE_WAIT_START);
    assert(!g_chassis_armed);
    assert(g_stepper_init_count == 1U);
    assert(g_attitude_init_count == 1U);
    assert(g_encoder_init_count == 1U);
    assert(g_encoder_timer_init_count == 1U);

    run_at(90U);
    assert(RaceController_GetState() == RACE_STATE_WAIT_START);
    assert(RaceController_GetElapsedMs() == 0U);
    assert(g_line_call_count == 0U);

    g_k1_pressed = true;
    run_at(100U);
    assert(RaceController_GetState() == RACE_STATE_START_DELAY);
    assert(RaceController_GetElapsedMs() == 0U);

    run_at(599U);
    assert(!g_chassis_armed);
    run_at(600U);
    assert(RaceController_GetState() == RACE_STATE_RUNNING);
    assert(g_chassis_armed);
    assert(g_encoder_read_count == 1U);

    /* Initial black bar is recorded as the start, not the finish. */
    g_event_sequence = 0U;
    g_line_event_sequence = 0U;
    g_attitude_event_sequence = 0U;
    run_at(610U);
    assert(RaceController_GetState() == RACE_STATE_RUNNING);
    assert(g_line_call_count == 1U);
    assert(g_last_forward_command == 300);
    assert(g_encoder_read_count == 1U);
    assert(g_line_event_sequence > 0U);
    assert(g_attitude_event_sequence > g_line_event_sequence);

    set_black_mask(0x18U);
    run_at(620U);
    assert(g_line_call_count == 2U);
    assert(g_encoder_read_count == 1U);

    /*
     * If calibrated distance reaches 6.14 m just before the finish bar is
     * sampled, keep a slow search command instead of stopping short.
     */
    g_left_count = 10393;
    g_right_count = 10393;
    g_encoder_sample_ticks = 1U;
    run_at(650U);
    assert(g_line_call_count == 3U);
    assert(g_encoder_read_count == 2U);
    run_at(660U);
    if (g_last_forward_command <= 0) {
        return 3;
    }

    /* The returning bar brakes before another tracking command is issued. */
    set_black_mask(0x3CU);
    run_at(670U);
    assert(RaceController_GetState() == RACE_STATE_BRAKING);
    assert(g_brake_count == 1U);
    assert(g_line_call_count == 4U);
    assert(RaceController_GetElapsedMs() == 570U);
    assert(strcmp(g_ui_status, "FINISH BRAKE") == 0);

    run_at(919U);
    assert(RaceController_GetState() == RACE_STATE_BRAKING);
    run_at(920U);
    assert(RaceController_GetState() == RACE_STATE_FINISHED);
    assert(!g_chassis_armed);
    assert(RaceController_GetElapsedMs() == 570U);
    assert(g_ui_elapsed_ms == 570U);

    /* Unused auxiliary modules are initialized, but their absence must not
     * prevent the ARC car from waiting for K1 and starting. */
    g_now_ms = 1000U;
    g_k1_pressed = false;
    g_chassis_accept_command = true;
    g_stepper_init_status = STEPPER42_STATUS_PORT_ERROR;
    g_attitude_init_status = -1;
    set_black_mask(0x3CU);
    RaceController_Init();
    assert(RaceController_GetState() == RACE_STATE_WAIT_START);
    assert(RaceController_GetElapsedMs() == 0U);
    assert(!g_chassis_armed);

    run_at(1001U);
    g_k1_pressed = true;
    run_at(1100U);
    assert(RaceController_GetState() == RACE_STATE_START_DELAY);
    run_at(1600U);
    assert(RaceController_GetState() == RACE_STATE_RUNNING);
    assert(g_chassis_armed);

    /* A key that is held (or reads active) during power-up must not
     * auto-start. A release followed by a new press is required. */
    g_now_ms = 2000U;
    g_k1_pressed = true;
    g_stepper_init_status = STEPPER42_STATUS_OK;
    g_attitude_init_status = 0;
    RaceController_Init();
    run_at(2001U);
    if ((RaceController_GetState() != RACE_STATE_WAIT_START) ||
        (RaceController_GetElapsedMs() != 0U)) {
        return 2;
    }

    g_k1_pressed = false;
    run_at(2010U);
    assert(RaceController_GetState() == RACE_STATE_WAIT_START);
    g_k1_pressed = true;
    run_at(2020U);
    assert(RaceController_GetState() == RACE_STATE_START_DELAY);
    assert(RaceController_GetElapsedMs() == 0U);

    /* The safety timeout must not interrupt the 27.5 s motion plan. */
    reset_test();
    run_at(1U);
    g_k1_pressed = true;
    run_at(10U);
    run_at(510U);
    set_black_mask(0x18U);
    run_at(520U);
    run_at(26510U);
    if (RaceController_GetState() != RACE_STATE_RUNNING) {
        return 4;
    }
    return 0;
}
