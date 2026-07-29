#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "BSP/Drivers/Key/key.h"
#include "BSP/Portable/Attitude/attitude.h"
#include "BSP/Portable/HeadingHold/heading_hold.h"
#include "BSP/Portable/LineTracker/square_line_tracker.h"
#include "BSP/Portable/RaceController/race_controller.h"
#include "BSP/Portable/RaceController/race_lap_tracker.h"

static uint32_t g_now_ms;
static bool g_keys[KEY_ID_COUNT];
static bool g_chassis_armed;
static bool g_chassis_accept_command;
static int16_t g_chassis_forward;
static int16_t g_chassis_turn;
static uint32_t g_chassis_stop_count;
static uint32_t g_line_call_count;
static bool g_line_accept_command;
static bool g_lap_detected;
static bool g_square_command_ready;
static bool g_heading_command_ready;
static char g_fault_message[24];
static bool g_finished_page;
static bool g_no_laps_page;

int g_line_speed = 300;

void USART_Init(void) {}
void bsp_port_time_init(void) {}
uint32_t bsp_port_time_ms(void) { return g_now_ms; }
void OpenMV_ResetStartupStopEvent(void) {}
void bsp_port_openmv_uart_init(void) {}
void Grayscale_Sensor_Init(void) {}
void Grayscale_Sensor_Read_All(uint16_t *values)
{
    uint8_t index;

    for (index = 0U; index < 8U; index++) {
        values[index] = 1U;
    }
}
void Buzzer_Init(void) {}
void Buzzer_On(void) {}
void Buzzer_Off(void) {}
bool MosfetDriver_Init(void) { return true; }
void Key_Init(void) {}
bool Key_IsPressed(KeyId_t key) { return g_keys[key]; }
void Servo_Init(void) {}

bool ChassisDrive_Init(void)
{
    g_chassis_armed = false;
    g_chassis_forward = 0;
    g_chassis_turn = 0;
    g_chassis_stop_count = 0U;
    return true;
}

bool ChassisDrive_SetArmed(bool armed)
{
    g_chassis_armed = armed;
    if (!armed) {
        g_chassis_forward = 0;
        g_chassis_turn = 0;
    }
    return true;
}

bool ChassisDrive_SetMotion(int16_t forward, int16_t turn)
{
    if (!g_chassis_armed || !g_chassis_accept_command) {
        return false;
    }
    g_chassis_forward = forward;
    g_chassis_turn = turn;
    return true;
}

void ChassisDrive_Stop(void)
{
    g_chassis_forward = 0;
    g_chassis_turn = 0;
    g_chassis_stop_count++;
}

int Attitude_Init(void) { return 0; }
void Attitude_Task(void) {}
bool Attitude_GetLatest(AttitudeSample *sample)
{
    sample->yaw_deg = 0.0f;
    sample->timestamp_ms = g_now_ms;
    return true;
}

void HeadingHold_Init(void) {}
HeadingHoldStatus HeadingHold_Start(void) { return HEADING_HOLD_STATUS_OK; }
HeadingHoldStatus HeadingHold_Update(HeadingHoldCommand *command)
{
    command->command_ready = g_heading_command_ready;
    command->forward_speed = 300;
    command->turn_speed = 800;
    return HEADING_HOLD_STATUS_OK;
}
void HeadingHold_Reset(void) {}

void SquareLineTracker_Init(uint32_t now_ms) { (void)now_ms; }
SquareLineResult SquareLineTracker_Update(
    const uint16_t sensors[SQUARE_LINE_SENSOR_COUNT], uint32_t now_ms,
    int16_t requested_speed, float yaw_deg, uint32_t yaw_timestamp_ms,
    SquareLineCommand *command, SquareLineEvent *event)
{
    (void)sensors;
    (void)now_ms;
    (void)requested_speed;
    (void)yaw_deg;
    (void)yaw_timestamp_ms;
    command->command_ready = g_square_command_ready;
    command->forward_speed = 200;
    command->turn_speed = -500;
    event->corner_started = false;
    event->corner_completed = false;
    return SQUARE_LINE_OK;
}
SquareLineState SquareLineTracker_GetState(void)
{
    return SQUARE_LINE_STATE_TRACKING;
}
float SquareLineTracker_GetTargetYaw(void) { return 0.0f; }
float SquareLineTracker_GetYawError(void) { return 0.0f; }

bool RaceLapTracker_Init(RaceLapTracker *tracker,
                         const RaceLapTrackerConfig *config)
{
    tracker->config = *config;
    tracker->initialized = true;
    return true;
}
void RaceLapTracker_ResetOrigin(RaceLapTracker *tracker)
{
    tracker->signed_turn_deg = 0.0f;
}
bool RaceLapTracker_Update(RaceLapTracker *tracker, float raw_yaw_deg,
                           RaceLapEvent *event)
{
    (void)tracker;
    (void)raw_yaw_deg;
    event->signed_turn_deg = 360.0f;
    event->heading_error_deg = 0.0f;
    event->direction = RACE_LAP_DIRECTION_COUNTERCLOCKWISE;
    return g_lap_detected;
}

bool LineWalking(uint16_t *sensor_data)
{
    (void)sensor_data;
    g_line_call_count++;
    return g_line_accept_command;
}

void RaceControllerUI_Init(void) {}
void RaceControllerUI_Task(uint32_t now_ms) { (void)now_ms; }
void RaceControllerUI_ShowSelection(uint32_t remaining_ms,
                                    uint8_t target_laps,
                                    RaceTrackMode track_mode)
{
    (void)remaining_ms;
    (void)target_laps;
    (void)track_mode;
}
void RaceControllerUI_StartRunning(void) {}
void RaceControllerUI_ShowRunning(RaceTrackMode track_mode, bool turning)
{
    (void)track_mode;
    (void)turning;
}
void RaceControllerUI_ShowFault(const char *message)
{
    (void)strncpy(g_fault_message, message, sizeof(g_fault_message) - 1U);
    g_fault_message[sizeof(g_fault_message) - 1U] = '\0';
}
void RaceControllerUI_ShowNoLaps(void) { g_no_laps_page = true; }
void RaceControllerUI_ShowFinished(void) { g_finished_page = true; }

static void reset_test_state(void)
{
    uint8_t index;

    g_now_ms = 0U;
    for (index = 0U; index < KEY_ID_COUNT; index++) {
        g_keys[index] = false;
    }
    g_chassis_accept_command = true;
    g_line_call_count = 0U;
    g_line_accept_command = true;
    g_lap_detected = false;
    g_square_command_ready = false;
    g_heading_command_ready = false;
    g_fault_message[0] = '\0';
    g_finished_page = false;
    g_no_laps_page = false;
    RaceController_Init();
    assert(RaceController_GetState() == RACE_STATE_SELECTING);
    assert(!g_chassis_armed);
}

static void process_keys(uint32_t now_ms, bool k1, bool k2)
{
    g_now_ms = now_ms;
    g_keys[KEY_ID_K1] = k1;
    g_keys[KEY_ID_K2] = k2;
    RaceController_Loop();
}

static void finish_selection(void)
{
    g_now_ms = 5000U;
    RaceController_Loop();
}

static void test_no_laps_stays_disarmed(void)
{
    reset_test_state();
    finish_selection();
    assert(RaceController_GetState() == RACE_STATE_WAIT_NO_LAPS);
    assert(g_no_laps_page);
    assert(!g_chassis_armed);
}

static void test_arc_line_and_finish(void)
{
    reset_test_state();
    process_keys(10U, true, false);
    process_keys(20U, false, false);
    finish_selection();
    assert(RaceController_GetState() == RACE_STATE_RUNNING);
    assert(g_chassis_armed);

    g_now_ms = 5010U;
    RaceController_Loop();
    assert(g_line_call_count == 1U);

    g_lap_detected = true;
    g_now_ms = 5020U;
    RaceController_Loop();
    assert(RaceController_GetState() == RACE_STATE_FINISHED);
    assert(g_finished_page);
    assert(!g_chassis_armed);
}

static void test_arc_drive_failure(void)
{
    reset_test_state();
    process_keys(10U, true, false);
    process_keys(20U, false, false);
    finish_selection();
    g_line_accept_command = false;
    g_now_ms = 5010U;
    RaceController_Loop();
    assert(RaceController_GetState() == RACE_STATE_FAULT);
    assert(strcmp(g_fault_message, "MOTOR ERROR") == 0);
    assert(!g_chassis_armed);
}

static void test_square_command_route(void)
{
    reset_test_state();
    process_keys(10U, true, true);
    process_keys(20U, false, false);
    finish_selection();
    assert(RaceController_GetTrackMode() == RACE_TRACK_MODE_SQUARE);
    assert(RaceController_GetState() == RACE_STATE_RUNNING);

    g_square_command_ready = true;
    g_now_ms = 5010U;
    RaceController_Loop();
    assert(g_chassis_forward == 200);
    assert(g_chassis_turn == -500);
}

static void test_heading_command_route(void)
{
    reset_test_state();
    process_keys(10U, false, true);
    process_keys(20U, false, false);
    process_keys(60U, false, true);
    process_keys(70U, false, false);
    finish_selection();
    assert(RaceController_GetTrackMode() == RACE_TRACK_MODE_HEADING_HOLD);
    assert(RaceController_GetState() == RACE_STATE_RUNNING);

    g_heading_command_ready = true;
    g_now_ms = 5010U;
    RaceController_Loop();
    assert(g_chassis_forward == 300);
    assert(g_chassis_turn == 800);

    g_chassis_accept_command = false;
    g_now_ms = 5020U;
    RaceController_Loop();
    assert(RaceController_GetState() == RACE_STATE_FAULT);
    assert(!g_chassis_armed);
}

int main(void)
{
    test_no_laps_stays_disarmed();
    test_arc_line_and_finish();
    test_arc_drive_failure();
    test_square_command_route();
    test_heading_command_route();
    return 0;
}
