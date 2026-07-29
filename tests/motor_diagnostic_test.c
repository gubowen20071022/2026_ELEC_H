#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "motor_diagnostic.h"
#include "motor_diagnostic_protocol.h"

static uint32_t g_now;
static char g_motor_tx[32768];
static size_t g_motor_tx_length;
static char g_debug_tx[65536];
static size_t g_debug_tx_length;
static bool g_accept_tx = true;

static uint32_t fake_get_ms(void)
{
    return g_now;
}

static bool fake_motor_write(const uint8_t *data, uint16_t length)
{
    if ((g_motor_tx_length + length + 2U) < sizeof(g_motor_tx)) {
        memcpy(g_motor_tx + g_motor_tx_length, data, length);
        g_motor_tx_length += length;
        g_motor_tx[g_motor_tx_length++] = '\n';
        g_motor_tx[g_motor_tx_length] = '\0';
    }
    return g_accept_tx;
}

static void fake_debug_write(const uint8_t *data, uint16_t length)
{
    if ((g_debug_tx_length + length + 1U) < sizeof(g_debug_tx)) {
        memcpy(g_debug_tx + g_debug_tx_length, data, length);
        g_debug_tx_length += length;
        g_debug_tx[g_debug_tx_length] = '\0';
    }
}

static const MotorDiagnosticPort g_port = {
    fake_get_ms,
    fake_motor_write,
    fake_debug_write
};

static void reset_fixture(void)
{
    g_now = 0U;
    g_motor_tx_length = 0U;
    g_debug_tx_length = 0U;
    g_accept_tx = true;
    memset(g_motor_tx, 0, sizeof(g_motor_tx));
    memset(g_debug_tx, 0, sizeof(g_debug_tx));
    assert(MotorDiagnostic_Init(&g_port));
}

static void feed_command(const char *command)
{
    while (*command != '\0') {
        MotorDiagnostic_FeedDebugByte((uint8_t)*command++);
    }
    MotorDiagnostic_FeedDebugByte((uint8_t)'\n');
    MotorDiagnostic_Task();
}

static void feed_frame(const char *frame)
{
    while (*frame != '\0') {
        MotorDiagnostic_FeedMotorByte((uint8_t)*frame++);
    }
    MotorDiagnostic_Task();
}

static void advance_time(uint32_t amount)
{
    g_now += amount;
    MotorDiagnostic_Task();
}

static void run_battery_samples(const float samples[5])
{
    unsigned int index;
    char frame[40];

    feed_command("MD BATTERY");
    for (index = 0U; index < 5U; index++) {
        (void)snprintf(frame, sizeof(frame), "$Battery:%.2fV#", samples[index]);
        feed_frame(frame);
        advance_time(100U);
    }
    advance_time(300U);
}

static void test_protocol_parser(void)
{
    MotorDiagnosticFrameParser parser;
    MotorDiagnosticFrame parsed;
    char completed[MOTOR_DIAG_FRAME_MAX_LEN];
    const char *frame = "$MAll:1,-2,3,4#";

    MotorDiagnosticProtocol_Init(&parser);
    while (*frame != '\0') {
        bool ready = MotorDiagnosticProtocol_Feed(
            &parser, (uint8_t)*frame++, completed, sizeof(completed));
        if (ready) {
            assert(strcmp(completed, "MAll:1,-2,3,4") == 0);
        }
    }
    assert(MotorDiagnosticProtocol_Parse(completed, &parsed));
    assert(parsed.type == MOTOR_DIAG_FRAME_MALL);
    assert(parsed.integer[0] == 1);
    assert(parsed.integer[1] == -2);

    assert(MotorDiagnosticProtocol_Parse("MSPD:1.5,-2.0,0,4", &parsed));
    assert(parsed.type == MOTOR_DIAG_FRAME_MSPD);
    assert(parsed.real[1] == -2.0f);
    assert(MotorDiagnosticProtocol_Parse("Battery:12.34V", &parsed));
    assert(parsed.type == MOTOR_DIAG_FRAME_BATTERY);
    assert(parsed.battery_voltage > 12.33f);
    assert(!MotorDiagnosticProtocol_Parse("Battery:badV", &parsed));
    assert(!MotorDiagnosticProtocol_Parse("MTEP:1,2,3", &parsed));
}

static void test_sequential_feedback_check(void)
{
    MotorDiagnosticResult result;

    reset_fixture();
    feed_command("MD CHECK");
    feed_frame("$MAll:0,0,0,0#");
    advance_time(500U);
    feed_frame("$MTEP:0,0,0,0#");
    advance_time(500U);
    feed_frame("$MSPD:0,0,0,0#");
    advance_time(500U);
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.phase == MOTOR_DIAG_PHASE_COMPLETE);
    assert((result.faults & MOTOR_DIAG_FAULT_NO_FEEDBACK) == 0U);
    assert(strstr(g_motor_tx, "$upload:1,0,0#") != NULL);
    assert(strstr(g_motor_tx, "$upload:0,1,0#") != NULL);
    assert(strstr(g_motor_tx, "$upload:0,0,1#") != NULL);
}

static void test_battery_median_and_meter(void)
{
    MotorDiagnosticResult result;

    reset_fixture();
    feed_command("MD BATTERY");
    feed_frame("$Battery:12.10V#");
    feed_frame("$MSPD:1,2,3,4#");
    advance_time(100U);
    feed_frame("$Battery:11.90V#");
    advance_time(100U);
    feed_frame("$Battery:12.00V#");
    advance_time(100U);
    feed_frame("$Battery:12.20V#");
    advance_time(100U);
    feed_frame("$Battery:8.00V#");
    advance_time(400U);
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.battery_valid);
    assert(result.battery_voltage > 11.99f && result.battery_voltage < 12.01f);
    assert(strstr(g_motor_tx, "$read_vol#") != NULL);
    assert(result.speed[3] == 4.0f);

    feed_command("MD METER 11.00");
    assert(MotorDiagnostic_GetResult(&result));
    assert((result.faults & MOTOR_DIAG_FAULT_BAT_METER_MISMATCH) != 0U);
}

static void test_encoder_variation_warning(void)
{
    static const int32_t deltas[5] = {440, 441, 439, 442, 700};
    MotorDiagnosticResult result;
    unsigned int index;
    int32_t baseline = 1000;
    char frame[48];

    reset_fixture();
    for (index = 0U; index < 5U; index++) {
        feed_command("MD ENC M1 BEGIN");
        (void)snprintf(frame, sizeof(frame), "$MAll:%ld,0,0,0#",
                       (long)baseline);
        feed_frame(frame);
        advance_time(100U);
        baseline += deltas[index];
        (void)snprintf(frame, sizeof(frame), "$MAll:%ld,0,0,0#",
                       (long)baseline);
        feed_frame(frame);
        feed_command("MD ENC M1 END");
    }
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.encoder_turn_sample_count[0] == 5U);
    assert((result.motor_faults[0] &
            MOTOR_DIAG_FAULT_ENCODER_VARIATION) != 0U);
}

static void test_encoder_begin_end(void)
{
    MotorDiagnosticResult result;

    reset_fixture();
    feed_command("MD ENC M1 BEGIN");
    feed_frame("$MAll:100,0,0,0#");
    advance_time(100U);
    feed_frame("$MAll:540,0,0,0#");
    feed_command("MD ENC M1 END");
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.encoder_turn_sample_count[0] == 1U);
    assert(result.encoder_turn_samples[0][0] == 440);
}

static void test_authorization_and_emergency_stop(void)
{
    static const float samples[5] = {12.0f, 12.0f, 12.0f, 12.0f, 12.0f};
    MotorDiagnosticResult result;

    reset_fixture();
    run_battery_samples(samples);
    feed_command("MD NOLOAD");
    assert(!MotorDiagnostic_IsBusy());
    assert(strstr(g_debug_tx, "MDERR,send MD ARM") != NULL);

    feed_command("MD ARM");
    feed_command("MD NOLOAD");
    assert(MotorDiagnostic_IsBusy());
    advance_time(100U);
    assert(strstr(g_motor_tx, "$pwm:300,0,0,0#") != NULL);
    feed_command("MD STOP");
    assert(MotorDiagnostic_GetResult(&result));
    assert(!result.busy);
    assert(result.phase == MOTOR_DIAG_PHASE_ABORTED);
    assert(strstr(g_motor_tx, "$pwm:0,0,0,0#") != NULL);
}

static void test_dynamic_low_voltage_stops_motion(void)
{
    static const float samples[5] = {12.0f, 12.0f, 12.0f, 12.0f, 12.0f};
    MotorDiagnosticResult result;

    reset_fixture();
    run_battery_samples(samples);
    feed_command("MD ARM");
    feed_command("MD NOLOAD");
    advance_time(100U);
    feed_frame("$Battery:9.50V#");
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.phase == MOTOR_DIAG_PHASE_ABORTED);
    assert((result.faults & MOTOR_DIAG_FAULT_BAT_DROOP_STOP) != 0U);
}

static void test_tx_rejection_is_reported(void)
{
    MotorDiagnosticResult result;

    reset_fixture();
    g_accept_tx = false;
    feed_command("MD CHECK");
    assert(MotorDiagnostic_GetResult(&result));
    assert((result.faults & MOTOR_DIAG_FAULT_PORT_TX_REJECTED) != 0U);
}

static void test_motion_without_feedback_stops(void)
{
    static const float samples[5] = {12.0f, 12.0f, 12.0f, 12.0f, 12.0f};
    MotorDiagnosticResult result;

    reset_fixture();
    run_battery_samples(samples);
    feed_command("MD ARM");
    feed_command("MD NOLOAD");
    advance_time(100U);
    advance_time(500U);
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.phase == MOTOR_DIAG_PHASE_ABORTED);
    assert((result.faults & MOTOR_DIAG_FAULT_NO_FEEDBACK) != 0U);
}

static void test_rx_queue_overflow_is_reported(void)
{
    MotorDiagnosticResult result;
    unsigned int frame_index;
    const char *frame;

    reset_fixture();
    for (frame_index = 0U; frame_index < 6U; frame_index++) {
        frame = "$MSPD:1,2,3,4#";
        while (*frame != '\0') {
            MotorDiagnostic_FeedMotorByte((uint8_t)*frame++);
        }
    }
    MotorDiagnostic_Task();
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.dropped_frames != 0U);
    assert((result.faults & MOTOR_DIAG_FAULT_RX_OVERFLOW) != 0U);
}

static void test_endurance_state_machine_completes(void)
{
    static const float samples[5] = {12.0f, 12.0f, 12.0f, 12.0f, 12.0f};
    MotorDiagnosticResult result;
    unsigned int index;

    reset_fixture();
    run_battery_samples(samples);
    feed_command("MD ARM");
    feed_command("MD ENDURANCE");
    advance_time(100U);
    for (index = 0U; index < 6000U; index++) {
        feed_frame("$MSPD:200,201,199,200#");
        advance_time(100U);
    }
    advance_time(300U);
    advance_time(2000U);
    advance_time(300U);
    advance_time(1U);
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.phase == MOTOR_DIAG_PHASE_COMPLETE);
    assert(!result.busy);
    assert((result.faults & MOTOR_DIAG_FAULT_ENDURANCE_DRIFT) == 0U);
}

static void test_complete_noload_sequence(void)
{
    static const float samples[5] = {12.0f, 12.0f, 12.0f, 12.0f, 12.0f};
    MotorDiagnosticResult result;
    char frame[80];
    unsigned int iteration;
    unsigned int motor;
    bool any_command;
    bool speed_command;

    reset_fixture();
    run_battery_samples(samples);
    feed_command("MD ARM");
    feed_command("MD NOLOAD");

    for (iteration = 0U; iteration < 600U; iteration++) {
        assert(MotorDiagnostic_GetResult(&result));
        if (!result.busy) {
            break;
        }
        any_command = false;
        speed_command = false;
        for (motor = 0U; motor < 4U; motor++) {
            if (result.command[motor] != 0) {
                any_command = true;
                if ((result.command[motor] == 100) ||
                    (result.command[motor] == -100)) {
                    speed_command = true;
                }
            }
        }
        if (speed_command) {
            (void)snprintf(frame, sizeof(frame), "$MSPD:%d,%d,%d,%d#",
                           result.command[0], result.command[1],
                           result.command[2], result.command[3]);
            feed_frame(frame);
        } else {
            int delta[4] = {0, 0, 0, 0};
            if (any_command) {
                for (motor = 0U; motor < 4U; motor++) {
                    delta[motor] = (result.command[motor] > 0) ? 5 :
                                   ((result.command[motor] < 0) ? -5 : 0);
                }
            }
            (void)snprintf(frame, sizeof(frame), "$MTEP:%d,%d,%d,%d#",
                           delta[0], delta[1], delta[2], delta[3]);
            feed_frame(frame);
            feed_frame("$MSPD:0,0,0,0#");
        }
        feed_frame("$Battery:12.00V#");
        advance_time(100U);
    }
    assert(MotorDiagnostic_GetResult(&result));
    assert(result.phase == MOTOR_DIAG_PHASE_COMPLETE);
    for (motor = 0U; motor < 4U; motor++) {
        assert(result.start_pwm[motor][0] == 300U);
        assert(result.start_pwm[motor][1] == 300U);
        assert(result.speed_average[motor][0] >= 99.0f);
        assert(result.speed_average[motor][1] >= 99.0f);
    }
    assert((result.faults & MOTOR_DIAG_FAULT_PWM_NO_ENCODER) == 0U);
    assert((result.faults & MOTOR_DIAG_FAULT_SPD_NO_RESPONSE) == 0U);
}

int main(void)
{
    assert(!MotorDiagnostic_Init(NULL));
    test_protocol_parser();
    test_sequential_feedback_check();
    test_battery_median_and_meter();
    test_encoder_begin_end();
    test_encoder_variation_warning();
    test_authorization_and_emergency_stop();
    test_dynamic_low_voltage_stops_motion();
    test_tx_rejection_is_reported();
    test_motion_without_feedback_stops();
    test_rx_queue_overflow_is_reported();
    test_endurance_state_machine_completes();
    test_complete_noload_sequence();
    puts("motor_diagnostic_test: PASS");
    return 0;
}
