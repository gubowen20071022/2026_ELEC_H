#ifndef BLUETOOTH_PROTOCOL_H
#define BLUETOOTH_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bluetooth_protocol_config.h"

typedef enum {
    BLUETOOTH_INTERFACE_DIRECTION = 0,
    BLUETOOTH_INTERFACE_STEERING
} BluetoothInterfaceMode;

typedef struct {
    BluetoothInterfaceMode interface_mode;
    uint8_t direction;
    bool turn_left;
    bool turn_right;
    uint16_t speed_mm_s;
    uint16_t velocity_kp;
    uint16_t velocity_ki;
    bool parameter_reply_requested;
    bool link_alive;
    uint32_t last_valid_control_ms;
} BluetoothCommandState;

typedef struct {
    int32_t left_speed_mm_s;
    int32_t right_speed_mm_s;
} BluetoothTelemetry;

typedef struct {
    uint32_t malformed_frames;
    uint32_t rejected_values;
} BluetoothProtocolStats;

typedef enum {
    BLUETOOTH_TELEMETRY_A = 0,
    BLUETOOTH_TELEMETRY_B,
    BLUETOOTH_TELEMETRY_C
} BluetoothTelemetryFrame;

typedef struct {
    BluetoothCommandState state;
    BluetoothProtocolStats stats;
    char parameter_payload[BLUETOOTH_PARAMETER_FRAME_CAPACITY - 2U];
    uint8_t parameter_length;
    bool collecting_parameter;
    bool parameter_overflow;
    bool next_regular_frame_is_a;
} BluetoothProtocol;

void BluetoothProtocol_Init(BluetoothProtocol *protocol);
void BluetoothProtocol_PushByte(BluetoothProtocol *protocol, uint8_t byte,
                                uint32_t now_ms);
void BluetoothProtocol_UpdateTimeout(BluetoothProtocol *protocol,
                                     uint32_t now_ms);
bool BluetoothProtocol_GetState(const BluetoothProtocol *protocol,
                                BluetoothCommandState *state);
void BluetoothProtocol_GetStats(const BluetoothProtocol *protocol,
                                BluetoothProtocolStats *stats);
BluetoothTelemetryFrame BluetoothProtocol_NextTelemetryFrame(
    const BluetoothProtocol *protocol);
bool BluetoothProtocol_FormatTelemetry(const BluetoothProtocol *protocol,
                                       const BluetoothTelemetry *telemetry,
                                       BluetoothTelemetryFrame frame_type,
                                       char *output, size_t output_capacity,
                                       size_t *output_length);
void BluetoothProtocol_CommitTelemetry(BluetoothProtocol *protocol,
                                       BluetoothTelemetryFrame frame_type);

#endif
