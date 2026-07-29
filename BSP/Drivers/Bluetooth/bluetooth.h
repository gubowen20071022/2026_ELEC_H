#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "BSP/Portable/BluetoothProtocol/bluetooth_protocol.h"

typedef struct {
    uint32_t rx_bytes;
    uint32_t rx_queue_overflows;
    uint32_t tx_queue_overflows;
    uint32_t malformed_frames;
    uint32_t rejected_values;
    uint32_t uart_errors;
} BluetoothStats;

typedef bool (*BluetoothRxConsumer)(uint8_t byte, uint32_t now_ms,
                                    void *context);

bool Bluetooth_Init(void);
void Bluetooth_Task(uint32_t now_ms);
bool Bluetooth_GetState(BluetoothCommandState *state);
bool Bluetooth_SendTelemetry(const BluetoothTelemetry *telemetry);
bool Bluetooth_SendBytes(const uint8_t *data, size_t length);
void Bluetooth_SetRxConsumer(BluetoothRxConsumer consumer, void *context);
void Bluetooth_GetStats(BluetoothStats *stats);
void Bluetooth_OnRxByte(uint8_t byte);

#endif
