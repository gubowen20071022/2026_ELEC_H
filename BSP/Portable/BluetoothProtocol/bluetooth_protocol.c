#include "bluetooth_protocol.h"

#include <stdio.h>
#include <string.h>

static void stop_motion(BluetoothProtocol *protocol)
{
    protocol->state.direction = 0U;
    protocol->state.turn_left = false;
    protocol->state.turn_right = false;
}

static void record_control(BluetoothProtocol *protocol, uint32_t now_ms)
{
    protocol->state.last_valid_control_ms = now_ms;
    protocol->state.link_alive = true;
}

static void apply_direction(BluetoothProtocol *protocol, uint8_t direction,
                            uint32_t now_ms)
{
    stop_motion(protocol);
    if (protocol->state.interface_mode == BLUETOOTH_INTERFACE_DIRECTION) {
        protocol->state.direction = direction;
    } else {
        switch (direction) {
            case 1U:
            case 5U:
                protocol->state.direction = direction;
                break;
            case 3U:
                protocol->state.turn_right = true;
                break;
            case 7U:
                protocol->state.turn_left = true;
                break;
            default:
                break;
        }
    }
    record_control(protocol, now_ms);
}

static void handle_control_byte(BluetoothProtocol *protocol, uint8_t byte,
                                uint32_t now_ms)
{
    if ((byte >= (uint8_t)'A') && (byte <= (uint8_t)'H')) {
        apply_direction(protocol, (uint8_t)(byte - (uint8_t)'A' + 1U),
                        now_ms);
    } else if ((byte >= 1U) && (byte <= 8U)) {
        apply_direction(protocol, byte, now_ms);
    } else if ((byte == (uint8_t)'I') || (byte == (uint8_t)'J')) {
        protocol->state.interface_mode = BLUETOOTH_INTERFACE_DIRECTION;
        stop_motion(protocol);
        record_control(protocol, now_ms);
    } else if (byte == (uint8_t)'K') {
        protocol->state.interface_mode = BLUETOOTH_INTERFACE_STEERING;
        stop_motion(protocol);
        record_control(protocol, now_ms);
    } else if (byte == (uint8_t)'X') {
        if (protocol->state.speed_mm_s <=
            BLUETOOTH_MAX_SPEED_MM_S - BLUETOOTH_SPEED_STEP_MM_S) {
            protocol->state.speed_mm_s += BLUETOOTH_SPEED_STEP_MM_S;
        } else {
            protocol->state.speed_mm_s = BLUETOOTH_MAX_SPEED_MM_S;
        }
        record_control(protocol, now_ms);
    } else if (byte == (uint8_t)'Y') {
        if (protocol->state.speed_mm_s >= BLUETOOTH_SPEED_STEP_MM_S) {
            protocol->state.speed_mm_s -= BLUETOOTH_SPEED_STEP_MM_S;
        } else {
            protocol->state.speed_mm_s = BLUETOOTH_MIN_SPEED_MM_S;
        }
        record_control(protocol, now_ms);
    } else {
        stop_motion(protocol);
    }
}

static bool parse_decimal(const char *digits, uint8_t length,
                          uint32_t *value)
{
    uint32_t result = 0U;
    uint8_t index;

    if ((digits == NULL) || (value == NULL) || (length == 0U)) {
        return false;
    }
    for (index = 0U; index < length; index++) {
        uint32_t digit;
        if ((digits[index] < '0') || (digits[index] > '9')) {
            return false;
        }
        digit = (uint32_t)(digits[index] - '0');
        if (result > (UINT32_MAX - digit) / 10U) {
            return false;
        }
        result = result * 10U + digit;
    }
    *value = result;
    return true;
}

static void commit_parameter(BluetoothProtocol *protocol, uint32_t now_ms)
{
    uint32_t value;
    char parameter_index;
    const char *payload = protocol->parameter_payload;
    uint8_t length = protocol->parameter_length;

    if ((length == 3U) && (payload[0] == '0') &&
        (payload[1] == '#') && (payload[2] == 'P')) {
        protocol->state.parameter_reply_requested = true;
        return;
    }
    if ((length < 3U) || (payload[1] != '#')) {
        protocol->stats.malformed_frames++;
        return;
    }
    parameter_index = payload[0];
    if ((parameter_index != '0') && (parameter_index != '1') &&
        (parameter_index != '2')) {
        protocol->stats.rejected_values++;
        return;
    }
    if (!parse_decimal(&payload[2], (uint8_t)(length - 2U), &value)) {
        bool digits_only = true;
        uint8_t index;
        for (index = 2U; index < length; index++) {
            if ((payload[index] < '0') || (payload[index] > '9')) {
                digits_only = false;
            }
        }
        if (digits_only) {
            protocol->stats.rejected_values++;
        } else {
            protocol->stats.malformed_frames++;
        }
        return;
    }
    if ((parameter_index == '2') &&
        (value <= BLUETOOTH_MAX_SPEED_MM_S)) {
        protocol->state.speed_mm_s = (uint16_t)value;
        record_control(protocol, now_ms);
    } else if ((parameter_index == '0') &&
               (value <= BLUETOOTH_MAX_VELOCITY_GAIN)) {
        protocol->state.velocity_kp = (uint16_t)value;
    } else if ((parameter_index == '1') &&
               (value <= BLUETOOTH_MAX_VELOCITY_GAIN)) {
        protocol->state.velocity_ki = (uint16_t)value;
    } else {
        protocol->stats.rejected_values++;
    }
}

static uint32_t magnitude_i32(int32_t value)
{
    if (value >= 0) {
        return (uint32_t)value;
    }
    return (uint32_t)(-(value + 1)) + 1U;
}

void BluetoothProtocol_Init(BluetoothProtocol *protocol)
{
    if (protocol == NULL) {
        return;
    }
    memset(protocol, 0, sizeof(*protocol));
    protocol->state.interface_mode = BLUETOOTH_INTERFACE_DIRECTION;
    protocol->state.speed_mm_s = BLUETOOTH_INITIAL_SPEED_MM_S;
    protocol->state.velocity_kp = BLUETOOTH_INITIAL_VELOCITY_KP;
    protocol->state.velocity_ki = BLUETOOTH_INITIAL_VELOCITY_KI;
    protocol->next_regular_frame_is_a = true;
}

void BluetoothProtocol_PushByte(BluetoothProtocol *protocol, uint8_t byte,
                                uint32_t now_ms)
{
    if (protocol == NULL) {
        return;
    }
    if (byte == (uint8_t)'{') {
        if (protocol->collecting_parameter &&
            !protocol->parameter_overflow) {
            protocol->stats.malformed_frames++;
        }
        protocol->collecting_parameter = true;
        protocol->parameter_overflow = false;
        protocol->parameter_length = 0U;
        return;
    }
    if (!protocol->collecting_parameter) {
        if (byte == (uint8_t)'}') {
            protocol->stats.malformed_frames++;
        } else {
            handle_control_byte(protocol, byte, now_ms);
        }
        return;
    }
    if (byte == (uint8_t)'}') {
        if (!protocol->parameter_overflow) {
            commit_parameter(protocol, now_ms);
        }
        protocol->collecting_parameter = false;
        protocol->parameter_overflow = false;
        protocol->parameter_length = 0U;
        return;
    }
    if (protocol->parameter_overflow) {
        return;
    }
    if (protocol->parameter_length >=
        sizeof(protocol->parameter_payload)) {
        protocol->stats.malformed_frames++;
        protocol->parameter_overflow = true;
        return;
    }
    protocol->parameter_payload[protocol->parameter_length++] = (char)byte;
}

void BluetoothProtocol_UpdateTimeout(BluetoothProtocol *protocol,
                                     uint32_t now_ms)
{
    if ((protocol == NULL) || !protocol->state.link_alive) {
        return;
    }
    if ((uint32_t)(now_ms - protocol->state.last_valid_control_ms) >=
        BLUETOOTH_LINK_TIMEOUT_MS) {
        stop_motion(protocol);
        protocol->state.link_alive = false;
    }
}

bool BluetoothProtocol_GetState(const BluetoothProtocol *protocol,
                                BluetoothCommandState *state)
{
    if ((protocol == NULL) || (state == NULL)) {
        return false;
    }
    *state = protocol->state;
    return true;
}

void BluetoothProtocol_GetStats(const BluetoothProtocol *protocol,
                                BluetoothProtocolStats *stats)
{
    if ((protocol == NULL) || (stats == NULL)) {
        return;
    }
    *stats = protocol->stats;
}

BluetoothTelemetryFrame BluetoothProtocol_NextTelemetryFrame(
    const BluetoothProtocol *protocol)
{
    if ((protocol != NULL) &&
        protocol->state.parameter_reply_requested) {
        return BLUETOOTH_TELEMETRY_C;
    }
    if ((protocol == NULL) || protocol->next_regular_frame_is_a) {
        return BLUETOOTH_TELEMETRY_A;
    }
    return BLUETOOTH_TELEMETRY_B;
}

bool BluetoothProtocol_FormatTelemetry(const BluetoothProtocol *protocol,
                                       const BluetoothTelemetry *telemetry,
                                       BluetoothTelemetryFrame frame_type,
                                       char *output, size_t output_capacity,
                                       size_t *output_length)
{
    int result;
    unsigned long left;
    unsigned long right;

    if ((protocol == NULL) || (telemetry == NULL) || (output == NULL) ||
        (output_length == NULL) || (output_capacity == 0U)) {
        return false;
    }
    *output_length = 0U;
    left = (unsigned long)magnitude_i32(telemetry->left_speed_mm_s);
    right = (unsigned long)magnitude_i32(telemetry->right_speed_mm_s);
    switch (frame_type) {
        case BLUETOOTH_TELEMETRY_A:
            result = snprintf(output, output_capacity,
                              "{A%lu:%lu:0:0}$", left, right);
            break;
        case BLUETOOTH_TELEMETRY_B:
            result = snprintf(output, output_capacity,
                              "{B%lu:%lu:0}$", left, right);
            break;
        case BLUETOOTH_TELEMETRY_C:
            result = snprintf(
                output, output_capacity,
                "{C%u:%u:%u:0:0:0:0:0:0}$",
                (unsigned int)protocol->state.velocity_kp,
                (unsigned int)protocol->state.velocity_ki,
                (unsigned int)protocol->state.speed_mm_s);
            break;
        default:
            return false;
    }
    if ((result < 0) || ((size_t)result >= output_capacity)) {
        return false;
    }
    *output_length = (size_t)result;
    return true;
}

void BluetoothProtocol_CommitTelemetry(BluetoothProtocol *protocol,
                                       BluetoothTelemetryFrame frame_type)
{
    if (protocol == NULL) {
        return;
    }
    if (frame_type == BLUETOOTH_TELEMETRY_C) {
        protocol->state.parameter_reply_requested = false;
    } else if ((frame_type == BLUETOOTH_TELEMETRY_A) ||
               (frame_type == BLUETOOTH_TELEMETRY_B)) {
        protocol->next_regular_frame_is_a =
            !protocol->next_regular_frame_is_a;
    }
}
