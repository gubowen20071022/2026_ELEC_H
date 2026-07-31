#include "race_controller.h"

#include <stdio.h>

#include "race_controller_config.h"
#include "race_controller_ui.h"

#include "../../Drivers/GrayscaleSensor/grayscale_sensor.h"
#include "../../Drivers/Key/key.h"
#include "../../Drivers/Stepper42/stepper42.h"
#include "../../Drivers/StepperEncoder/stepper_encoder.h"
#include "../../Drivers/WheelEncoder/wheel_encoder.h"
#include "../../Port/MSPM0/bsp_port_encoder_sample_timer.h"
#include "../../Port/MSPM0/bsp_port_openmv_uart.h"
#include "../../Port/MSPM0/bsp_port_time.h"
#include "../../Port/MSPM0/usart.h"
#include "../Attitude/attitude.h"
#include "../ChassisDrive/chassis_drive.h"
#include "../LineTracker/app_irtracking.h"
#include "../LineTracker/arc_line_tracker.h"
#include "../StepperClosedLoop/stepper_closed_loop.h"
#include "../StepperClosedLoop/stepper_closed_loop_config.h"
#include "../VehicleMotion/ball_balance_feedforward.h"
#include "../VehicleMotion/race_motion_profile.h"
#include "../VehicleMotion/vehicle_odometry.h"
#include "../VehicleMotion/vehicle_speed_controller.h"

static RaceControllerState g_state;
static ArcLineTracker g_arc_line_tracker;
static RaceMotionProfile g_motion_profile;
static VehicleOdometry g_odometry;
static VehicleSpeedController g_speed_controller;
static VehicleOdometrySample g_motion_sample;
static BallBalanceFeedforwardOutput g_balance_output;
static uint16_t g_sensor_data[GRAYSCALE_SENSOR_CHANNELS];
static uint32_t g_start_pressed_ms;
static uint32_t g_motion_started_ms;
static uint32_t g_finish_elapsed_ms;
static uint32_t g_brake_started_ms;
static uint32_t g_last_line_ms;
static uint32_t g_last_speed_ms;
static uint32_t g_last_display_ms;
static int16_t g_forward_command;
static bool g_attitude_available;
static bool g_k1_release_seen;
static bool g_stepper_closed_loop_available;
static uint32_t g_last_stepper_control_ms;

static uint32_t race_elapsed_ms(uint32_t now_ms)
{
    if (g_state == RACE_STATE_WAIT_START) {
        return 0U;
    }
    if ((g_state == RACE_STATE_BRAKING) ||
        (g_state == RACE_STATE_FINISHED)) {
        return g_finish_elapsed_ms;
    }
    return (uint32_t)(now_ms - g_start_pressed_ms);
}

static void race_show(const char *status, uint32_t now_ms)
{
    float speed_mps =
        ((g_state == RACE_STATE_RUNNING) ? g_motion_sample.speed_mps : 0.0f);

    (void)BallBalanceFeedforward_GetOutput(&g_balance_output);
    RaceControllerUI_SetBalanceTelemetry(&g_balance_output);
    RaceControllerUI_ShowTelemetry(status, race_elapsed_ms(now_ms),
                                   g_motion_sample.distance_m, speed_mps);
}

static const char *race_status_text(void)
{
    switch (g_state) {
        case RACE_STATE_WAIT_START:
            return "WAIT K1";
        case RACE_STATE_START_DELAY:
            return "START DELAY";
        case RACE_STATE_RUNNING:
            return "ARC RUN";
        case RACE_STATE_BRAKING:
            return "FINISH BRAKE";
        case RACE_STATE_FINISHED:
            return "FINISHED";
        case RACE_STATE_FAULT:
            return "FAULT";
        default:
            return "STATE ERROR";
    }
}

static void race_disable_drive(void)
{
    ChassisDrive_Stop();
    (void)ChassisDrive_SetArmed(false);
}

static void race_enter_fault(const char *message)
{
    ChassisDrive_Brake();
    race_disable_drive();
    g_state = RACE_STATE_FAULT;
    RaceControllerUI_ShowTelemetry(message, g_finish_elapsed_ms,
                                   g_motion_sample.distance_m, 0.0f);
    printf("RaceController fault: %s\r\n", message);
}

static void race_begin_start_delay(uint32_t now_ms)
{
    g_start_pressed_ms = now_ms;
    g_finish_elapsed_ms = 0U;
    g_state = RACE_STATE_START_DELAY;
    g_last_display_ms = now_ms - RACE_DISPLAY_PERIOD_MS;
    race_show("START DELAY", now_ms);
}

static void race_start_motion(uint32_t now_ms)
{
    int32_t left_count;
    int32_t right_count;

    WheelEncoder_Reset();
    bsp_port_encoder_sample_timer_reset();
    WheelEncoder_GetCounts(&left_count, &right_count);
    VehicleOdometry_Init(&g_odometry, now_ms, left_count, right_count);
    (void)VehicleOdometry_GetSample(&g_odometry, &g_motion_sample);
    RaceMotionProfile_Init(&g_motion_profile);
    VehicleSpeedController_Reset(&g_speed_controller);
    BallBalanceFeedforward_BeginMotion();
    ArcLineTracker_Init(&g_arc_line_tracker);
    LineWalking_Reset();
    Grayscale_Sensor_Read_All(g_sensor_data);
    (void)ArcLineTracker_Update(&g_arc_line_tracker, g_sensor_data);

    if (!ChassisDrive_SetArmed(true)) {
        race_enter_fault("MOTOR ERROR");
        return;
    }

    g_motion_started_ms = now_ms;
    g_last_line_ms = now_ms;
    g_last_speed_ms = now_ms;
    g_last_display_ms = now_ms - RACE_DISPLAY_PERIOD_MS;
    g_forward_command = RACE_STARTUP_FORWARD_COMMAND;
    g_state = RACE_STATE_RUNNING;
    race_show("ARC RUN", now_ms);
}

static void race_finish_immediately(uint32_t now_ms)
{
    ChassisDrive_Brake();
    g_finish_elapsed_ms = (uint32_t)(now_ms - g_start_pressed_ms);
    g_brake_started_ms = now_ms;
    g_state = RACE_STATE_BRAKING;
    race_show("FINISH BRAKE", now_ms);
}

static void race_wait_start_task(uint32_t now_ms)
{
    if (!Key_IsPressed(KEY_ID_K1)) {
        g_k1_release_seen = true;
        return;
    }

    if (!g_k1_release_seen) {
        return;
    }

    g_k1_release_seen = false;
    race_begin_start_delay(now_ms);
}

static void race_line_task(uint32_t now_ms)
{
    uint32_t motion_elapsed_ms;

    if ((uint32_t)(now_ms - g_last_line_ms) < RACE_LINE_PERIOD_MS) {
        return;
    }
    g_last_line_ms = now_ms;
    motion_elapsed_ms = (uint32_t)(now_ms - g_motion_started_ms);
    Grayscale_Sensor_Read_All(g_sensor_data);

    if (ArcLineTracker_Update(&g_arc_line_tracker, g_sensor_data)) {
        race_finish_immediately(now_ms);
        return;
    }

    if ((motion_elapsed_ms >= RACE_SAFETY_TIMEOUT_MS) ||
        (g_motion_sample.distance_m >= RACE_SAFETY_DISTANCE_M)) {
        race_finish_immediately(now_ms);
        return;
    }

    if (!LineWalkingAtSpeed(g_sensor_data, g_forward_command)) {
        race_enter_fault("MOTOR ERROR");
    }
}

static void race_speed_task(uint32_t now_ms)
{
    int32_t left_count;
    int32_t right_count;
    uint32_t motion_elapsed_ms;
    uint32_t elapsed_ms;
    float target_speed_mps;

    if (bsp_port_encoder_sample_timer_take_ticks() == 0U) {
        return;
    }

    motion_elapsed_ms = (uint32_t)(now_ms - g_motion_started_ms);
    elapsed_ms = (uint32_t)(now_ms - g_last_speed_ms);
    WheelEncoder_GetCounts(&left_count, &right_count);
    VehicleOdometry_Update(&g_odometry, now_ms, left_count, right_count);
    (void)VehicleOdometry_GetSample(&g_odometry, &g_motion_sample);

    if (g_motion_sample.distance_m >= RACE_SAFETY_DISTANCE_M) {
        race_finish_immediately(now_ms);
        return;
    }

    target_speed_mps =
        RaceMotionProfile_TargetSpeed(&g_motion_profile, motion_elapsed_ms,
                                      g_motion_sample.distance_m);
    if ((target_speed_mps <= 0.0f) &&
        ((motion_elapsed_ms >= RACE_MOTION_TOTAL_TIME_MS) ||
         (g_motion_sample.distance_m >= RACE_MOTION_TRACK_LENGTH_M))) {
        target_speed_mps = RACE_FINISH_SEARCH_SPEED_MPS;
    }

    g_forward_command = VehicleSpeedController_Update(
        &g_speed_controller, target_speed_mps, g_motion_sample.speed_mps,
        (float)elapsed_ms / 1000.0f);
    g_last_speed_ms = now_ms;
}

static void race_running_task(uint32_t now_ms)
{
    race_line_task(now_ms);
    if (g_state == RACE_STATE_RUNNING) {
        race_speed_task(now_ms);
    }
}

void RaceController_Init(void)
{
    int attitude_status;
    Stepper42Status stepper_status;
    uint32_t now_ms;

    bsp_port_time_init();
    USART_Init();
    bsp_port_openmv_uart_init();
    RaceControllerUI_Init();
    Grayscale_Sensor_Init();
    Key_Init();

    if (!WheelEncoder_Init() || !ChassisDrive_Init() ||
        !bsp_port_encoder_sample_timer_init()) {
        race_enter_fault("MOTOR ERROR");
        return;
    }

    stepper_status = Stepper42_Init();
    if (stepper_status != STEPPER42_STATUS_OK) {
        printf("RaceController warning: stepper init failed (%d)\r\n",
               (int)stepper_status);
    }

    g_stepper_closed_loop_available = false;
    if ((stepper_status == STEPPER42_STATUS_OK) &&
        StepperEncoder_Init() && StepperClosedLoop_Init()) {
        g_stepper_closed_loop_available = true;
    } else if (stepper_status == STEPPER42_STATUS_OK) {
        printf("RaceController warning: stepper encoder init failed\r\n");
    }

    attitude_status = Attitude_Init();
    g_attitude_available = (attitude_status == 0);
    if (!g_attitude_available) {
        printf("RaceController warning: MPU init failed (%d)\r\n",
               attitude_status);
    }

    race_disable_drive();
    VehicleSpeedController_Init(&g_speed_controller);
    now_ms = bsp_port_time_ms();
    g_last_stepper_control_ms = now_ms;
    BallBalanceFeedforward_Init(now_ms, g_attitude_available);
    VehicleOdometry_Init(&g_odometry, now_ms, 0, 0);
    (void)VehicleOdometry_GetSample(&g_odometry, &g_motion_sample);
    g_k1_release_seen = false;
    g_finish_elapsed_ms = 0U;
    g_last_display_ms = now_ms;
    g_state = RACE_STATE_WAIT_START;
    race_show("WAIT K1", now_ms);
}

void RaceController_Loop(void)
{
    uint32_t now_ms;
    uint32_t stepper_elapsed_ms;

    now_ms = bsp_port_time_ms();

    if (g_stepper_closed_loop_available &&
        ((uint32_t)(now_ms - g_last_stepper_control_ms) >=
         STEPPER_CLOSED_LOOP_PERIOD_MS)) {
        stepper_elapsed_ms =
            (uint32_t)(now_ms - g_last_stepper_control_ms);
        g_last_stepper_control_ms = now_ms;
        StepperEncoder_Tick(stepper_elapsed_ms);
        StepperClosedLoop_Process();
    }

    switch (g_state) {
        case RACE_STATE_WAIT_START:
            race_wait_start_task(now_ms);
            break;
        case RACE_STATE_START_DELAY:
            if ((uint32_t)(now_ms - g_start_pressed_ms) >=
                RACE_START_DELAY_MS) {
                race_start_motion(now_ms);
            }
            break;
        case RACE_STATE_RUNNING:
            race_running_task(now_ms);
            break;
        case RACE_STATE_BRAKING:
            if ((uint32_t)(now_ms - g_brake_started_ms) >=
                RACE_FAST_BRAKE_HOLD_MS) {
                race_disable_drive();
                g_state = RACE_STATE_FINISHED;
                race_show("FINISHED", now_ms);
            }
            break;
        case RACE_STATE_FINISHED:
            break;
        case RACE_STATE_FAULT:
            race_disable_drive();
            break;
        default:
            race_enter_fault("STATE ERROR");
            break;
    }

    if (g_attitude_available) {
        Attitude_Task();
    }
    BallBalanceFeedforward_Task(
        now_ms,
        (g_state == RACE_STATE_WAIT_START) ||
        (g_state == RACE_STATE_START_DELAY));

    if ((uint32_t)(now_ms - g_last_display_ms) >=
        RACE_DISPLAY_PERIOD_MS) {
        g_last_display_ms = now_ms;
        race_show(race_status_text(), now_ms);
    }
    RaceControllerUI_Task(now_ms);
}

RaceControllerState RaceController_GetState(void)
{
    return g_state;
}

uint32_t RaceController_GetElapsedMs(void)
{
    return race_elapsed_ms(bsp_port_time_ms());
}

float RaceController_GetDistanceM(void)
{
    return g_motion_sample.distance_m;
}

float RaceController_GetSpeedMps(void)
{
    return (g_state == RACE_STATE_RUNNING) ? g_motion_sample.speed_mps : 0.0f;
}
