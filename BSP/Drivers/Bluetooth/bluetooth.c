#include "bluetooth.h"

#include <string.h>

#include "BSP/Port/MSPM0/bsp_port_bluetooth_uart.h"
#include "BSP/Portable/BluetoothLink/bluetooth_link.h"
#include "BSP/Portable/BluetoothLink/bluetooth_link_config.h"

#if ((BLUETOOTH_RX_QUEUE_CAPACITY & (BLUETOOTH_RX_QUEUE_CAPACITY - 1U)) != 0U)
#error BLUETOOTH_RX_QUEUE_CAPACITY_must_be_a_power_of_two
#endif
#if ((BLUETOOTH_TX_QUEUE_CAPACITY & (BLUETOOTH_TX_QUEUE_CAPACITY - 1U)) != 0U)
#error BLUETOOTH_TX_QUEUE_CAPACITY_must_be_a_power_of_two
#endif

typedef struct {
    volatile uint8_t data[BLUETOOTH_RX_QUEUE_CAPACITY];
    volatile uint16_t head;
    volatile uint16_t tail;
} BluetoothRxRing;

typedef struct {
    uint8_t data[BLUETOOTH_TX_QUEUE_CAPACITY];
    uint16_t head;
    uint16_t tail;
} BluetoothTxRing;

typedef struct {
    BluetoothProtocol protocol;
    BluetoothRxRing rx;
    BluetoothTxRing tx;
    volatile uint32_t rx_bytes;
    volatile uint32_t rx_queue_overflows;
    uint32_t tx_queue_overflows;
    BluetoothRxConsumer rx_consumer;
    void *rx_consumer_context;
    bool initialized;
} BluetoothContext;

static BluetoothContext g_bluetooth;

static bool rx_push(uint8_t byte)
{
    uint16_t head = g_bluetooth.rx.head;
    if ((uint16_t)(head - g_bluetooth.rx.tail) >=
        BLUETOOTH_RX_QUEUE_CAPACITY) {
        g_bluetooth.rx_queue_overflows++;
        return false;
    }
    g_bluetooth.rx.data[
        head & (BLUETOOTH_RX_QUEUE_CAPACITY - 1U)] = byte;
    g_bluetooth.rx.head = (uint16_t)(head + 1U);
    return true;
}

static bool rx_pop(uint8_t *byte)
{
    uint16_t tail = g_bluetooth.rx.tail;
    if ((byte == NULL) || (tail == g_bluetooth.rx.head)) {
        return false;
    }
    *byte = g_bluetooth.rx.data[
        tail & (BLUETOOTH_RX_QUEUE_CAPACITY - 1U)];
    g_bluetooth.rx.tail = (uint16_t)(tail + 1U);
    return true;
}

static bool tx_push_frame(const uint8_t *frame, size_t length)
{
    uint16_t used = (uint16_t)(g_bluetooth.tx.head -
                               g_bluetooth.tx.tail);
    size_t index;
    if ((frame == NULL) ||
        (length > (size_t)(BLUETOOTH_TX_QUEUE_CAPACITY - used))) {
        return false;
    }
    for (index = 0U; index < length; index++) {
        g_bluetooth.tx.data[
            g_bluetooth.tx.head &
            (BLUETOOTH_TX_QUEUE_CAPACITY - 1U)] = frame[index];
        g_bluetooth.tx.head = (uint16_t)(g_bluetooth.tx.head + 1U);
    }
    return true;
}

static bool tx_peek(uint8_t *byte)
{
    if ((byte == NULL) ||
        (g_bluetooth.tx.tail == g_bluetooth.tx.head)) {
        return false;
    }
    *byte = g_bluetooth.tx.data[
        g_bluetooth.tx.tail & (BLUETOOTH_TX_QUEUE_CAPACITY - 1U)];
    return true;
}

static void tx_discard_one(void)
{
    g_bluetooth.tx.tail = (uint16_t)(g_bluetooth.tx.tail + 1U);
}

bool Bluetooth_Init(void)
{
    memset(&g_bluetooth, 0, sizeof(g_bluetooth));
    BluetoothProtocol_Init(&g_bluetooth.protocol);
    g_bluetooth.initialized = true;
    if (!bsp_port_bluetooth_uart_init()) {
        g_bluetooth.initialized = false;
        return false;
    }
    return true;
}

void Bluetooth_Task(uint32_t now_ms)
{
    uint8_t byte;
    if (!g_bluetooth.initialized) {
        return;
    }
    while (rx_pop(&byte)) {
        if ((g_bluetooth.rx_consumer == NULL) ||
            !g_bluetooth.rx_consumer(byte, now_ms,
                                     g_bluetooth.rx_consumer_context)) {
            BluetoothProtocol_PushByte(&g_bluetooth.protocol, byte, now_ms);
        }
    }
    BluetoothProtocol_UpdateTimeout(&g_bluetooth.protocol, now_ms);
    while (tx_peek(&byte) && bsp_port_bluetooth_uart_try_write(byte)) {
        tx_discard_one();
    }
}

bool Bluetooth_GetState(BluetoothCommandState *state)
{
    if (!g_bluetooth.initialized) {
        return false;
    }
    return BluetoothProtocol_GetState(&g_bluetooth.protocol, state);
}

bool Bluetooth_SendTelemetry(const BluetoothTelemetry *telemetry)
{
    BluetoothTelemetryFrame frame_type;
    char frame[BLUETOOTH_TELEMETRY_FRAME_CAPACITY];
    size_t length;

    if (!g_bluetooth.initialized || (telemetry == NULL)) {
        return false;
    }
    frame_type = BluetoothProtocol_NextTelemetryFrame(&g_bluetooth.protocol);
    if (!BluetoothProtocol_FormatTelemetry(&g_bluetooth.protocol, telemetry,
                                            frame_type, frame, sizeof(frame),
                                            &length)) {
        return false;
    }
    if (!tx_push_frame((const uint8_t *)frame, length)) {
        g_bluetooth.tx_queue_overflows++;
        return false;
    }
    BluetoothProtocol_CommitTelemetry(&g_bluetooth.protocol, frame_type);
    return true;
}

bool Bluetooth_SendBytes(const uint8_t *data, size_t length)
{
    if (!g_bluetooth.initialized || (data == NULL) || (length == 0U)) {
        return false;
    }
    if (!tx_push_frame(data, length)) {
        g_bluetooth.tx_queue_overflows++;
        return false;
    }
    return true;
}

void Bluetooth_SetRxConsumer(BluetoothRxConsumer consumer, void *context)
{
    g_bluetooth.rx_consumer = consumer;
    g_bluetooth.rx_consumer_context = context;
}

void Bluetooth_GetStats(BluetoothStats *stats)
{
    BluetoothProtocolStats protocol_stats;
    if (stats == NULL) {
        return;
    }
    memset(stats, 0, sizeof(*stats));
    if (!g_bluetooth.initialized) {
        return;
    }
    BluetoothProtocol_GetStats(&g_bluetooth.protocol, &protocol_stats);
    stats->rx_bytes = g_bluetooth.rx_bytes;
    stats->rx_queue_overflows = g_bluetooth.rx_queue_overflows;
    stats->tx_queue_overflows = g_bluetooth.tx_queue_overflows;
    stats->malformed_frames = protocol_stats.malformed_frames;
    stats->rejected_values = protocol_stats.rejected_values;
    stats->uart_errors = bsp_port_bluetooth_uart_get_error_count();
}

void Bluetooth_OnRxByte(uint8_t byte)
{
    if (g_bluetooth.initialized) {
        g_bluetooth.rx_bytes++;
        (void)rx_push(byte);
    }
}

#define BLUETOOTH_LINK_PREFIX "@BT:"
#define BLUETOOTH_LINK_PING   "@BT:PING:"
#define BLUETOOTH_LINK_ACK    "@BT:ACK:"
#define BLUETOOTH_LINK_COMMAND "@BT:CMD:"

#if ((BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY & (BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY - 1U)) != 0U)
#error BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY_must_be_a_power_of_two
#endif
#if (BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY > 128U)
#error BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY_must_not_exceed_128
#endif

typedef struct {
    BluetoothLinkStatus status;
    char rx_frame[BLUETOOTH_LINK_FRAME_CAPACITY];
    uint8_t rx_length;
    bool collecting;
    bool rx_overflow;
    bool reply_pending;
    uint16_t reply_sequence;
    uint32_t last_tx_ms;
    uint32_t last_reply_ms;
    char command_queue[BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY];
    uint8_t command_head;
    uint8_t command_tail;
} BluetoothLinkContext;

static BluetoothLinkContext g_link;

static bool link_command_is_valid(char command)
{
    uint8_t value = (uint8_t)command;
    return (value >= 0x20U) && (value <= 0x7EU);
}

static bool link_command_push(char command)
{
    uint8_t head = g_link.command_head;

    if ((uint8_t)(head - g_link.command_tail) >=
        BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY) {
        g_link.status.command_queue_overflows++;
        return false;
    }
    g_link.command_queue[
        head & (BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY - 1U)] = command;
    g_link.command_head = (uint8_t)(head + 1U);
    return true;
}

static char link_hex_digit(uint8_t value)
{
    value &= 0x0FU;
    if (value < 10U) {
        return (char)((uint8_t)'0' + value);
    }
    return (char)((uint8_t)'A' + value - 10U);
}

static bool link_parse_hex_sequence(const char *digits, uint16_t *sequence)
{
    uint16_t value = 0U;
    uint8_t index;

    if ((digits == NULL) || (sequence == NULL)) {
        return false;
    }
    for (index = 0U; index < 4U; index++) {
        uint8_t nibble;
        char digit = digits[index];

        if ((digit >= '0') && (digit <= '9')) {
            nibble = (uint8_t)(digit - '0');
        } else if ((digit >= 'A') && (digit <= 'F')) {
            nibble = (uint8_t)(digit - 'A' + 10);
        } else {
            return false;
        }
        value = (uint16_t)((value << 4U) | nibble);
    }
    *sequence = value;
    return true;
}

static size_t link_build_frame(char *frame, const char *kind,
                               uint16_t sequence)
{
    size_t length = 0U;
    size_t index;

    for (index = 0U; BLUETOOTH_LINK_PREFIX[index] != '\0'; index++) {
        frame[length++] = BLUETOOTH_LINK_PREFIX[index];
    }
    for (index = 0U; kind[index] != '\0'; index++) {
        frame[length++] = kind[index];
    }
    frame[length++] = ':';
    frame[length++] = link_hex_digit((uint8_t)(sequence >> 12U));
    frame[length++] = link_hex_digit((uint8_t)(sequence >> 8U));
    frame[length++] = link_hex_digit((uint8_t)(sequence >> 4U));
    frame[length++] = link_hex_digit((uint8_t)sequence);
    frame[length++] = '\r';
    frame[length++] = '\n';
    return length;
}

static void link_handle_complete_frame(uint32_t now_ms)
{
    uint16_t sequence;

    g_link.rx_frame[g_link.rx_length] = '\0';
    if ((g_link.status.role == BLUETOOTH_LINK_ROLE_MASTER) &&
        (g_link.rx_length == 12U) &&
        (memcmp(g_link.rx_frame, BLUETOOTH_LINK_ACK, 8U) == 0) &&
        link_parse_hex_sequence(&g_link.rx_frame[8], &sequence) &&
        ((uint16_t)(g_link.status.last_tx_sequence - sequence) <=
         BLUETOOTH_LINK_ACK_WINDOW)) {
        g_link.status.connected = true;
        g_link.status.last_rx_sequence = sequence;
        g_link.status.received_heartbeats++;
        g_link.last_reply_ms = now_ms;
    } else if ((g_link.status.role == BLUETOOTH_LINK_ROLE_SLAVE) &&
               (g_link.rx_length == 13U) &&
               (memcmp(g_link.rx_frame, BLUETOOTH_LINK_PING, 9U) == 0) &&
               link_parse_hex_sequence(&g_link.rx_frame[9], &sequence)) {
        g_link.status.connected = true;
        g_link.status.last_rx_sequence = sequence;
        g_link.status.received_heartbeats++;
        g_link.last_reply_ms = now_ms;
        g_link.reply_sequence = sequence;
        g_link.reply_pending = true;
    } else if ((g_link.status.role == BLUETOOTH_LINK_ROLE_SLAVE) &&
               (g_link.rx_length == 9U) &&
               (memcmp(g_link.rx_frame, BLUETOOTH_LINK_COMMAND, 8U) == 0) &&
               link_command_is_valid(g_link.rx_frame[8])) {
        g_link.status.received_commands++;
        (void)link_command_push(g_link.rx_frame[8]);
    }
}

static bool link_consume_rx_byte(uint8_t byte, uint32_t now_ms, void *context)
{
    (void)context;

    if (!g_link.collecting) {
        if (byte != (uint8_t)'@') {
            return false;
        }
        g_link.collecting = true;
        g_link.rx_overflow = false;
        g_link.rx_length = 0U;
    }

    if (byte == (uint8_t)'\n') {
        if (!g_link.rx_overflow && (g_link.rx_length > 0U) &&
            (g_link.rx_frame[g_link.rx_length - 1U] == '\r')) {
            g_link.rx_length--;
            link_handle_complete_frame(now_ms);
        }
        g_link.collecting = false;
        g_link.rx_overflow = false;
        g_link.rx_length = 0U;
        return true;
    }

    if (!g_link.rx_overflow) {
        if (g_link.rx_length < (BLUETOOTH_LINK_FRAME_CAPACITY - 1U)) {
            g_link.rx_frame[g_link.rx_length++] = (char)byte;
        } else {
            g_link.rx_overflow = true;
        }
    }
    return true;
}

static bool link_send_heartbeat(const char *kind, uint16_t sequence)
{
    char frame[BLUETOOTH_LINK_FRAME_CAPACITY];
    size_t length = link_build_frame(frame, kind, sequence);

    if (!Bluetooth_SendBytes((const uint8_t *)frame, length)) {
        return false;
    }
    g_link.status.last_tx_sequence = sequence;
    g_link.status.transmitted_heartbeats++;
    return true;
}

bool BluetoothLink_Init(BluetoothLinkRole role)
{
    memset(&g_link, 0, sizeof(g_link));
    g_link.status.role = role;
    if (!Bluetooth_Init()) {
        return false;
    }
    Bluetooth_SetRxConsumer(link_consume_rx_byte, NULL);
    g_link.status.initialized = true;
    g_link.last_tx_ms = 0U - BLUETOOTH_LINK_HEARTBEAT_PERIOD_MS;
    return true;
}

void BluetoothLink_Task(uint32_t now_ms)
{
    if (!g_link.status.initialized) {
        return;
    }

    Bluetooth_Task(now_ms);
    if (g_link.status.role == BLUETOOTH_LINK_ROLE_MASTER) {
        if ((uint32_t)(now_ms - g_link.last_tx_ms) >=
            BLUETOOTH_LINK_HEARTBEAT_PERIOD_MS) {
            uint16_t next = (uint16_t)(g_link.status.last_tx_sequence + 1U);
            if (link_send_heartbeat("PING", next)) {
                g_link.last_tx_ms = now_ms;
            }
        }
    } else if (g_link.reply_pending &&
               link_send_heartbeat("ACK", g_link.reply_sequence)) {
        g_link.reply_pending = false;
    }

    if (g_link.status.connected &&
        ((uint32_t)(now_ms - g_link.last_reply_ms) >=
         BLUETOOTH_LINK_HEARTBEAT_TIMEOUT_MS)) {
        g_link.status.connected = false;
    }
    Bluetooth_Task(now_ms);
}

void BluetoothLink_GetStatus(BluetoothLinkStatus *status)
{
    if (status != NULL) {
        *status = g_link.status;
    }
}

bool BluetoothLink_IsConnected(void)
{
    return g_link.status.initialized && g_link.status.connected;
}

bool BluetoothLink_SendCommand(char command)
{
    char frame[] = "@BT:CMD:X\r\n";

    if (!g_link.status.initialized || !g_link.status.connected ||
        (g_link.status.role != BLUETOOTH_LINK_ROLE_MASTER) ||
        !link_command_is_valid(command)) {
        return false;
    }
    frame[8] = command;
    return Bluetooth_SendBytes((const uint8_t *)frame, sizeof(frame) - 1U);
}

bool BluetoothLink_TakeCommand(char *command)
{
    uint8_t tail;

    if (!g_link.status.initialized ||
        (g_link.status.role != BLUETOOTH_LINK_ROLE_SLAVE) ||
        (command == NULL) ||
        (g_link.command_tail == g_link.command_head)) {
        return false;
    }
    tail = g_link.command_tail;
    *command = g_link.command_queue[
        tail & (BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY - 1U)];
    g_link.command_tail = (uint8_t)(tail + 1U);
    return true;
}
