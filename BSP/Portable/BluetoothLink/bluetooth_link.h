#ifndef BLUETOOTH_LINK_H
#define BLUETOOTH_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "bluetooth_link_config.h"

typedef enum {
    BLUETOOTH_LINK_ROLE_MASTER = 0,
    BLUETOOTH_LINK_ROLE_SLAVE
} BluetoothLinkRole;

typedef enum {
    BLUETOOTH_LINK_COMMAND_START = 'S',
    BLUETOOTH_LINK_COMMAND_PAUSE = 'P',
    BLUETOOTH_LINK_COMMAND_CONTINUE = 'C',
    BLUETOOTH_LINK_COMMAND_STOP = 'X',
    BLUETOOTH_LINK_COMMAND_RESET = 'R'
} BluetoothLinkStandardCommand;

typedef struct {
    BluetoothLinkRole role;
    bool initialized;
    bool connected;
    uint16_t last_tx_sequence;
    uint16_t last_rx_sequence;
    uint32_t transmitted_heartbeats;
    uint32_t received_heartbeats;
    uint32_t received_commands;
    uint32_t command_queue_overflows;
} BluetoothLinkStatus;

bool BluetoothLink_Init(BluetoothLinkRole role);
void BluetoothLink_Task(uint32_t now_ms);
void BluetoothLink_GetStatus(BluetoothLinkStatus *status);
bool BluetoothLink_IsConnected(void);
bool BluetoothLink_SendCommand(char command);
bool BluetoothLink_TakeCommand(char *command);

#endif
