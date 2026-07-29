#include "race_controller.h"

#include <stdbool.h>
#include <stdio.h>

#include "race_controller_config.h"
#include "race_controller_ui.h"
#include "race_lap_tracker.h"
#include "race_selection.h"

#include "../../Drivers/Buzzer/buzzer.h"
#include "../../Drivers/GrayscaleSensor/grayscale_sensor.h"
#include "../../Drivers/Key/key.h"
#include "../../Drivers/MosfetDriver/mosfet_driver.h"
#include "../../Drivers/Servo/servo.h"
#include "../../Port/MSPM0/bsp_port_openmv_uart.h"
#include "../../Port/MSPM0/bsp_port_time.h"
#include "../../Port/MSPM0/usart.h"
#include "../Attitude/attitude.h"
#include "../BluetoothLink/bluetooth_link.h"
#include "../ChassisDrive/chassis_drive.h"
#include "../HeadingHold/heading_hold.h"
#include "../LineTracker/app_irtracking.h"
#include "../LineTracker/square_line_tracker.h"
#include "../OpenMV/bsp_openmv_usart.h"
#if RACE_STARTUP_SERVO_ENABLED
#include "../StartupServo/startup_servo.h"
#endif

static const RaceSelectionConfig g_selection_config = {
    RACE_SELECT_WINDOW_MS,
    RACE_KEY_POLL_MS,
    RACE_KEY_DEBOUNCE_MS,
    RACE_SELECTION_MAX_COUNT
};

static const RaceLapTrackerConfig g_arc_lap_tracker_config = {
    RACE_LAP_TURN_MIN_DEG,
    RACE_LAP_TURN_MAX_DEG,
    RACE_HEADING_TOLERANCE_DEG
};

static const RaceLapTrackerConfig g_square_lap_tracker_config = {
    RACE_LAP_TURN_MIN_DEG,
    RACE_LAP_TURN_MAX_DEG,
    RACE_SQUARE_HEADING_TOLERANCE_DEG
};

static RaceControllerState g_state;
static RaceSelection g_selection;
static RaceLapTracker g_lap_tracker;
static uint16_t g_sensor_data[GRAYSCALE_SENSOR_CHANNELS];
static uint8_t g_completed_laps;
static bool g_finish_beep_active;
static bool g_square_lap_pending;
static RaceLapEvent g_square_lap_event;
static uint32_t g_last_display_ms;
static uint32_t g_last_stop_ms;
static uint32_t g_finish_beep_started_ms;
static bool g_bluetooth_initialized;

static void race_stop(void)
{
    ChassisDrive_Stop();
}

static void race_disable_drive(void)
{
    ChassisDrive_Stop();
    (void)ChassisDrive_SetArmed(false);
}

static void race_enter_fault(const char *message)
{
    race_disable_drive();
    Buzzer_Off();
    g_finish_beep_active = false;
    g_state = RACE_STATE_FAULT;
    RaceControllerUI_ShowFault(message);
    printf("RaceController fault: %s\r\n", message);
}

static void race_record_lap(const RaceLapEvent *event)
{
    const char *direction = "UNKNOWN";

    if (event->direction == RACE_LAP_DIRECTION_CLOCKWISE) {
        direction = "CW";
    } else if (event->direction == RACE_LAP_DIRECTION_COUNTERCLOCKWISE) {
        direction = "CCW";
    }

    g_completed_laps++;
    printf("LAP %u direction=%s signed_turn=%.1fdeg heading_err=%.1fdeg\r\n",
           (unsigned int)g_completed_laps, direction,
           event->signed_turn_deg, event->heading_error_deg);
    RaceLapTracker_ResetOrigin(&g_lap_tracker);
}

static bool race_finish_if_target_reached(uint32_t now)
{
    if (g_completed_laps < RaceSelection_GetTargetLaps(&g_selection)) {
        return false;
    }

    race_disable_drive();
    Buzzer_On();
    g_finish_beep_active = true;
    g_finish_beep_started_ms = now;
    g_state = RACE_STATE_FINISHED;
    RaceControllerUI_ShowFinished();
    return true;
}

static void race_start_selection(uint32_t now)
{
    if (!RaceSelection_Init(&g_selection, &g_selection_config, now,
                            Key_IsPressed(KEY_ID_K1),
                            Key_IsPressed(KEY_ID_K2))) {
        race_enter_fault("STATE ERROR");
        return;
    }

    g_state = RACE_STATE_SELECTING;
    g_last_display_ms = now - RACE_DISPLAY_PERIOD_MS;
    g_last_stop_ms = now;
    Buzzer_On();
    RaceControllerUI_ShowSelection(
        RaceSelection_GetRemainingMs(&g_selection, now),
        RaceSelection_GetTargetLaps(&g_selection),
        RaceSelection_GetTrackMode(&g_selection));
    printf("RaceController selection started (%u ms)\r\n",
           (unsigned int)RACE_SELECT_WINDOW_MS);
}

#if RACE_STARTUP_SERVO_ENABLED
static void race_servo_aligning_task(uint32_t now)
{
    StartupServo_Task(now, OpenMV_StartupStopEventPending());

    if (StartupServo_IsLocked()) {
        race_start_selection(now);
        return;
    }
    if ((uint32_t)(now - g_last_stop_ms) >= RACE_STOP_PERIOD_MS) {
        g_last_stop_ms = now;
        race_stop();
    }
    if ((uint32_t)(now - g_last_display_ms) >= RACE_DISPLAY_PERIOD_MS) {
        g_last_display_ms = now;
        RaceControllerUI_ShowServoSearch(StartupServo_GetAngle());
    }
}
#endif

static void race_finish_selection(uint32_t now)
{
    AttitudeSample sample;
    HeadingHoldStatus heading_status;
    const RaceLapTrackerConfig *lap_config;
    RaceTrackMode track_mode = RaceSelection_GetTrackMode(&g_selection);

    Buzzer_Off();
    race_stop();
    if ((track_mode != RACE_TRACK_MODE_HEADING_HOLD) &&
        (RaceSelection_GetTargetLaps(&g_selection) == 0U)) {
        race_disable_drive();
        g_state = RACE_STATE_WAIT_NO_LAPS;
        RaceControllerUI_ShowNoLaps();
        return;
    }
    g_completed_laps = 0U;
    g_square_lap_pending = false;
    if (track_mode == RACE_TRACK_MODE_HEADING_HOLD) {
        heading_status = HeadingHold_Start();
        if (heading_status != HEADING_HOLD_STATUS_OK) {
            race_enter_fault("MPU ERROR");
            return;
        }
    } else {
        HeadingHold_Reset();
        if (!Attitude_GetLatest(&sample) ||
            ((uint32_t)(now - sample.timestamp_ms) > RACE_MPU_STALE_MS)) {
            race_enter_fault("MPU ERROR");
            return;
        }
        lap_config = (track_mode == RACE_TRACK_MODE_SQUARE) ?
                     &g_square_lap_tracker_config :
                     &g_arc_lap_tracker_config;
        if (!RaceLapTracker_Init(&g_lap_tracker, lap_config)) {
            race_enter_fault("STATE ERROR");
            return;
        }
        if (track_mode == RACE_TRACK_MODE_SQUARE) {
            SquareLineTracker_Init(now);
        }
    }

    if (!ChassisDrive_SetArmed(true)) {
        race_enter_fault("MOTOR ERROR");
        return;
    }

    g_state = RACE_STATE_RUNNING;
    RaceControllerUI_StartRunning();
    printf("RaceController running: target=%u mode=%u\r\n",
           (unsigned int)RaceSelection_GetTargetLaps(&g_selection),
           (unsigned int)track_mode);
}

static void race_selecting_task(uint32_t now)
{
    if (RaceSelection_IsExpired(&g_selection, now)) {
        race_finish_selection(now);
        return;
    }

    if ((uint32_t)(now - g_last_stop_ms) >= RACE_STOP_PERIOD_MS) {
        g_last_stop_ms = now;
        race_stop();
    }
    if (RaceSelection_IsPollDue(&g_selection, now)) {
        RaceSelection_ProcessKeys(&g_selection, now,
                                  Key_IsPressed(KEY_ID_K1),
                                  Key_IsPressed(KEY_ID_K2));
    }
    if ((uint32_t)(now - g_last_display_ms) >= RACE_DISPLAY_PERIOD_MS) {
        g_last_display_ms = now;
        RaceControllerUI_ShowSelection(
            RaceSelection_GetRemainingMs(&g_selection, now),
            RaceSelection_GetTargetLaps(&g_selection),
            RaceSelection_GetTrackMode(&g_selection));
    }
}

static void race_update_running_display(uint32_t now)
{
    bool turning = false;
    RaceTrackMode track_mode = RaceSelection_GetTrackMode(&g_selection);

    if ((uint32_t)(now - g_last_display_ms) < RACE_DISPLAY_PERIOD_MS) {
        return;
    }

    if (track_mode == RACE_TRACK_MODE_SQUARE) {
        SquareLineState square_state = SquareLineTracker_GetState();

        turning =
            (square_state == SQUARE_LINE_STATE_APPROACH_STRAIGHT) ||
            (square_state == SQUARE_LINE_STATE_TURNING);
    }
    g_last_display_ms = now;
    RaceControllerUI_ShowRunning(track_mode, turning);
}

static void race_running_task(uint32_t now)
{
    AttitudeSample sample;
    RaceLapEvent lap_event;
    bool lap_detected;
    SquareLineCommand square_command;
    SquareLineEvent square_event;
    SquareLineResult square_result;
    SquareLineState square_state;
    HeadingHoldCommand heading_command;
    HeadingHoldStatus heading_status;
    RaceTrackMode track_mode = RaceSelection_GetTrackMode(&g_selection);

    if (track_mode == RACE_TRACK_MODE_HEADING_HOLD) {
        heading_status = HeadingHold_Update(&heading_command);
        if ((heading_status == HEADING_HOLD_STATUS_MPU_UNAVAILABLE) ||
            (heading_status == HEADING_HOLD_STATUS_MPU_STALE) ||
            (heading_status == HEADING_HOLD_STATUS_NOT_STARTED)) {
            race_enter_fault("MPU ERROR");
            return;
        }
        if (heading_command.command_ready) {
            if (!ChassisDrive_SetMotion(heading_command.forward_speed,
                                        heading_command.turn_speed)) {
                race_enter_fault("MOTOR ERROR");
                return;
            }
        }
        race_update_running_display(now);
        return;
    }

    if (!Attitude_GetLatest(&sample) ||
        ((uint32_t)(now - sample.timestamp_ms) > RACE_MPU_STALE_MS)) {
        race_enter_fault("MPU ERROR");
        return;
    }
    square_state = SquareLineTracker_GetState();
    lap_detected = RaceLapTracker_Update(&g_lap_tracker, sample.yaw_deg,
                                         &lap_event);
    if (track_mode == RACE_TRACK_MODE_SQUARE) {
        if (lap_detected &&
            (square_state == SQUARE_LINE_STATE_TURNING)) {
            g_square_lap_pending = true;
            g_square_lap_event = lap_event;
        }
    } else if (lap_detected) {
        race_record_lap(&lap_event);
        if (race_finish_if_target_reached(now)) {
            return;
        }
    }

    if (track_mode == RACE_TRACK_MODE_SQUARE) {
        Grayscale_Sensor_Read_All(g_sensor_data);
        square_result = SquareLineTracker_Update(
            g_sensor_data, now, (int16_t)g_line_speed,
            sample.yaw_deg, sample.timestamp_ms,
            &square_command, &square_event);
        if (square_result == SQUARE_LINE_TURN_TIMEOUT) {
            race_enter_fault("TURN TIMEOUT");
            return;
        }
        if (square_result != SQUARE_LINE_OK) {
            race_enter_fault("LINE LOST");
            return;
        }
        if (square_event.corner_completed) {
            printf("SQUARE CORNER COMPLETE target=%.1fdeg error=%.1fdeg\r\n",
                   SquareLineTracker_GetTargetYaw(),
                   SquareLineTracker_GetYawError());
            if (g_square_lap_pending) {
                race_record_lap(&g_square_lap_event);
                g_square_lap_pending = false;
                if (race_finish_if_target_reached(now)) {
                    return;
                }
            }
        }
        if (square_command.command_ready) {
            if (!ChassisDrive_SetMotion(square_command.forward_speed,
                                        square_command.turn_speed)) {
                race_enter_fault("MOTOR ERROR");
                return;
            }
        } else if (SquareLineTracker_GetState() ==
                   SQUARE_LINE_STATE_TRACKING) {
            if (!LineWalking(g_sensor_data)) {
                race_enter_fault("MOTOR ERROR");
                return;
            }
        }
    } else {
        Grayscale_Sensor_Read_All(g_sensor_data);
        if (!LineWalking(g_sensor_data)) {
            race_enter_fault("MOTOR ERROR");
            return;
        }
    }
    race_update_running_display(now);
}

void RaceController_Init(void)
{
    int attitude_status;
    uint32_t now;

    USART_Init();
    bsp_port_time_init();
    OpenMV_ResetStartupStopEvent();
    bsp_port_openmv_uart_init();
    RaceControllerUI_Init();
    g_bluetooth_initialized = BluetoothLink_Init(BLUETOOTH_LINK_ROLE_MASTER);
    RaceControllerUI_SetBluetoothStatus(g_bluetooth_initialized, false);
    Grayscale_Sensor_Init();
    Buzzer_Init();
    /* PB2 remains low unless a later application action explicitly enables it. */
    (void)MosfetDriver_Init();
    Key_Init();
    Servo_Init();

    if (!ChassisDrive_Init()) {
        race_enter_fault("MOTOR ERROR");
        return;
    }

    attitude_status = Attitude_Init();
    if (attitude_status != 0) {
        g_state = RACE_STATE_FAULT;
        RaceControllerUI_ShowFault("MPU ERROR");
        race_stop();
        printf("MPU6050 DMP init failed: %d\r\n", attitude_status);
        return;
    }
    HeadingHold_Init();
    race_stop();

    now = bsp_port_time_ms();
    if (!RaceLapTracker_Init(&g_lap_tracker, &g_arc_lap_tracker_config)) {
        race_enter_fault("STATE ERROR");
        return;
    }

    g_completed_laps = 0U;
    g_finish_beep_active = false;
    g_square_lap_pending = false;
#if RACE_STARTUP_SERVO_ENABLED
    StartupServo_Init(now);
    g_state = RACE_STATE_SERVO_ALIGNING;
    g_last_display_ms = now - RACE_DISPLAY_PERIOD_MS;
    g_last_stop_ms = now;
    Buzzer_Off();
    RaceControllerUI_ShowServoSearch(StartupServo_GetAngle());
    printf("RaceController waiting for OpenMV; startup servo scanning\r\n");
#else
    printf("RaceController startup servo scan disabled\r\n");
    race_start_selection(now);
#endif
}

void RaceController_Loop(void)
{
    uint32_t now;

    Attitude_Task();
    now = bsp_port_time_ms();
    BluetoothLink_Task(now);
    RaceControllerUI_SetBluetoothStatus(g_bluetooth_initialized,
                                        BluetoothLink_IsConnected());

    switch (g_state) {
#if RACE_STARTUP_SERVO_ENABLED
        case RACE_STATE_SERVO_ALIGNING:
            race_servo_aligning_task(now);
            break;
#endif
        case RACE_STATE_SELECTING:
            race_selecting_task(now);
            break;
        case RACE_STATE_RUNNING:
            race_running_task(now);
            break;
        case RACE_STATE_FINISHED:
            if (g_finish_beep_active &&
                ((uint32_t)(now - g_finish_beep_started_ms) >=
                 RACE_FINISH_BEEP_MS)) {
                Buzzer_Off();
                g_finish_beep_active = false;
            }
            /* fall through */
        case RACE_STATE_WAIT_NO_LAPS:
        case RACE_STATE_FAULT:
            if ((uint32_t)(now - g_last_stop_ms) >= RACE_STOP_PERIOD_MS) {
                g_last_stop_ms = now;
                race_stop();
            }
            break;
        default:
            race_enter_fault("STATE ERROR");
            break;
    }
    /* Running OLED output is spread across loops to protect line timing. */
    RaceControllerUI_Task(now);
}

uint8_t RaceController_GetTargetLaps(void)
{
    return RaceSelection_GetTargetLaps(&g_selection);
}

uint8_t RaceController_GetCompletedLaps(void)
{
    return g_completed_laps;
}

RaceTrackMode RaceController_GetTrackMode(void)
{
    return RaceSelection_GetTrackMode(&g_selection);
}

uint8_t RaceController_GetModePressCount(void)
{
    return RaceSelection_GetModePressCount(&g_selection);
}

RaceControllerState RaceController_GetState(void)
{
    return g_state;
}
