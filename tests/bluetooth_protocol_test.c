#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Portable/BluetoothProtocol/bluetooth_protocol.h"

static void push_text(BluetoothProtocol *protocol, const char *text,
                      uint32_t now_ms)
{
    while (*text != '\0') {
        BluetoothProtocol_PushByte(protocol, (uint8_t)*text, now_ms);
        text++;
    }
}

static void test_defaults_and_interface_commands(void)
{
    BluetoothProtocol protocol;
    BluetoothCommandState state;

    BluetoothProtocol_Init(&protocol);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.interface_mode == BLUETOOTH_INTERFACE_DIRECTION);
    assert(state.direction == 0U);
    assert(!state.link_alive);
    assert(state.speed_mm_s == 200U);
    assert(state.velocity_kp == 400U);
    assert(state.velocity_ki == 300U);

    BluetoothProtocol_PushByte(&protocol, (uint8_t)'J', 21U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.interface_mode == BLUETOOTH_INTERFACE_DIRECTION);
    assert(state.link_alive);
    assert(state.last_valid_control_ms == 21U);

    BluetoothProtocol_PushByte(&protocol, (uint8_t)'K', 30U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.interface_mode == BLUETOOTH_INTERFACE_STEERING);
    assert(state.direction == 0U);
    assert(state.last_valid_control_ms == 30U);

    BluetoothProtocol_PushByte(&protocol, (uint8_t)'I', 40U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.interface_mode == BLUETOOTH_INTERFACE_DIRECTION);
    assert(state.direction == 0U);

    assert(!BluetoothProtocol_GetState(NULL, &state));
    assert(!BluetoothProtocol_GetState(&protocol, NULL));
    BluetoothProtocol_Init(NULL);
    BluetoothProtocol_PushByte(NULL, (uint8_t)'A', 0U);
}

static void test_direction_and_steering_commands(void)
{
    static const char ascii_commands[] = "ABCDEFGH";
    BluetoothProtocol protocol;
    BluetoothCommandState state;
    uint8_t direction;

    BluetoothProtocol_Init(&protocol);
    for (direction = 1U; direction <= 8U; direction++) {
        BluetoothProtocol_PushByte(
            &protocol, (uint8_t)ascii_commands[direction - 1U], direction);
        assert(BluetoothProtocol_GetState(&protocol, &state));
        assert(state.direction == direction);
    }
    for (direction = 1U; direction <= 8U; direction++) {
        BluetoothProtocol_PushByte(&protocol, direction,
                                   (uint32_t)direction + 10U);
        assert(BluetoothProtocol_GetState(&protocol, &state));
        assert(state.direction == direction);
    }

    BluetoothProtocol_PushByte(&protocol, (uint8_t)'K', 30U);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'C', 31U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.direction == 0U && state.turn_right && !state.turn_left);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'G', 32U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.direction == 0U && state.turn_left && !state.turn_right);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'A', 33U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.direction == 1U && !state.turn_left && !state.turn_right);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'E', 34U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.direction == 5U && !state.turn_left && !state.turn_right);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'?', 40U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.direction == 0U && !state.turn_left && !state.turn_right);
    assert(state.last_valid_control_ms == 34U);
}

static void test_speed_steps_and_clamps(void)
{
    BluetoothProtocol protocol;
    BluetoothCommandState state;
    unsigned int count;

    BluetoothProtocol_Init(&protocol);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'X', 1U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.speed_mm_s == 300U);
    for (count = 0U; count < 20U; count++) {
        BluetoothProtocol_PushByte(&protocol, (uint8_t)'X', count + 2U);
    }
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.speed_mm_s == 1000U);
    for (count = 0U; count < 20U; count++) {
        BluetoothProtocol_PushByte(&protocol, (uint8_t)'Y', count + 30U);
    }
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.speed_mm_s == 0U);
}

static void test_valid_parameter_frames(void)
{
    BluetoothProtocol protocol;
    BluetoothCommandState state;

    BluetoothProtocol_Init(&protocol);
    push_text(&protocol, "{0#450}", 10U);
    push_text(&protocol, "{1#320}", 20U);
    push_text(&protocol, "{2#600}", 30U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.velocity_kp == 450U);
    assert(state.velocity_ki == 320U);
    assert(state.speed_mm_s == 600U);
    assert(state.link_alive);
    assert(state.last_valid_control_ms == 30U);

    push_text(&protocol, "{0#P}", 40U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.parameter_reply_requested);
    assert(state.last_valid_control_ms == 30U);
}

static void test_rejected_frames_preserve_state_and_recover(void)
{
    BluetoothProtocol protocol;
    BluetoothCommandState before;
    BluetoothCommandState after;
    BluetoothProtocolStats stats;
    char oversized[52];
    size_t index;

    BluetoothProtocol_Init(&protocol);
    push_text(&protocol, "{0#500}", 1U);
    assert(BluetoothProtocol_GetState(&protocol, &before));

    push_text(&protocol, "{0-700}", 2U);
    push_text(&protocol, "{0#12x}", 3U);
    push_text(&protocol, "{9#1}", 4U);
    push_text(&protocol, "{1#10001}", 5U);
    push_text(&protocol, "{2#1001}", 6U);
    push_text(&protocol, "{0#42949672960}", 7U);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'}', 7U);

    oversized[0] = '{';
    for (index = 1U; index < sizeof(oversized) - 1U; index++) {
        oversized[index] = '1';
    }
    oversized[sizeof(oversized) - 1U] = '\0';
    push_text(&protocol, oversized, 8U);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'}', 8U);

    push_text(&protocol, "{0#12{1#333}", 9U);
    assert(BluetoothProtocol_GetState(&protocol, &after));
    assert(after.velocity_kp == before.velocity_kp);
    assert(after.velocity_ki == 333U);
    assert(after.speed_mm_s == before.speed_mm_s);

    BluetoothProtocol_GetStats(&protocol, &stats);
    assert(stats.malformed_frames == 5U);
    assert(stats.rejected_values == 4U);
    BluetoothProtocol_GetStats(NULL, &stats);
    BluetoothProtocol_GetStats(&protocol, NULL);
}

static void test_link_timeout_boundaries_and_wrap(void)
{
    BluetoothProtocol protocol;
    BluetoothCommandState state;

    BluetoothProtocol_Init(&protocol);
    BluetoothProtocol_PushByte(&protocol, (uint8_t)'A', 1000U);
    BluetoothProtocol_UpdateTimeout(&protocol, 1499U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.link_alive && state.direction == 1U);
    BluetoothProtocol_UpdateTimeout(&protocol, 1500U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(!state.link_alive && state.direction == 0U);
    assert(!state.turn_left && !state.turn_right);
    assert(state.speed_mm_s == 200U);

    BluetoothProtocol_PushByte(&protocol, (uint8_t)'G', UINT32_MAX - 200U);
    BluetoothProtocol_UpdateTimeout(&protocol, 298U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.link_alive);
    BluetoothProtocol_UpdateTimeout(&protocol, 299U);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(!state.link_alive);
    BluetoothProtocol_UpdateTimeout(NULL, 0U);
}

static void test_telemetry_sequence_capacity_and_commit(void)
{
    BluetoothProtocol protocol;
    BluetoothTelemetry telemetry = {-12, INT32_MIN};
    BluetoothCommandState state;
    BluetoothTelemetryFrame frame_type;
    char frame[BLUETOOTH_TELEMETRY_FRAME_CAPACITY];
    size_t length = 0U;

    BluetoothProtocol_Init(&protocol);
    frame_type = BluetoothProtocol_NextTelemetryFrame(&protocol);
    assert(frame_type == BLUETOOTH_TELEMETRY_A);
    assert(BluetoothProtocol_FormatTelemetry(&protocol, &telemetry, frame_type,
                                             frame, sizeof(frame), &length));
    assert(strcmp(frame, "{A12:2147483648:0:0}$") == 0);
    assert(length == strlen(frame));
    BluetoothProtocol_CommitTelemetry(&protocol, frame_type);
    assert(BluetoothProtocol_NextTelemetryFrame(&protocol) ==
           BLUETOOTH_TELEMETRY_B);
    assert(BluetoothProtocol_FormatTelemetry(
        &protocol, &telemetry, BLUETOOTH_TELEMETRY_B,
        frame, sizeof(frame), &length));
    assert(strcmp(frame, "{B12:2147483648:0}$") == 0);

    push_text(&protocol, "{0#P}", 50U);
    assert(BluetoothProtocol_NextTelemetryFrame(&protocol) ==
           BLUETOOTH_TELEMETRY_C);
    assert(BluetoothProtocol_FormatTelemetry(
        &protocol, &telemetry, BLUETOOTH_TELEMETRY_C,
        frame, sizeof(frame), &length));
    assert(strcmp(frame, "{C400:300:200:0:0:0:0:0:0}$") == 0);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.parameter_reply_requested);
    BluetoothProtocol_CommitTelemetry(&protocol, BLUETOOTH_TELEMETRY_C);
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(!state.parameter_reply_requested);
    assert(BluetoothProtocol_NextTelemetryFrame(&protocol) ==
           BLUETOOTH_TELEMETRY_B);

    push_text(&protocol, "{0#P}", 60U);
    assert(!BluetoothProtocol_FormatTelemetry(
        &protocol, &telemetry, BLUETOOTH_TELEMETRY_C,
        frame, 8U, &length));
    assert(BluetoothProtocol_GetState(&protocol, &state));
    assert(state.parameter_reply_requested);
    assert(!BluetoothProtocol_FormatTelemetry(NULL, &telemetry,
                                               BLUETOOTH_TELEMETRY_A,
                                               frame, sizeof(frame), &length));
    assert(!BluetoothProtocol_FormatTelemetry(&protocol, NULL,
                                               BLUETOOTH_TELEMETRY_A,
                                               frame, sizeof(frame), &length));
}

int main(void)
{
    test_defaults_and_interface_commands();
    test_direction_and_steering_commands();
    test_speed_steps_and_clamps();
    test_valid_parameter_frames();
    test_rejected_frames_preserve_state_and_recover();
    test_link_timeout_boundaries_and_wrap();
    test_telemetry_sequence_capacity_and_commit();
    puts("bluetooth_protocol_test: PASS");
    return 0;
}
