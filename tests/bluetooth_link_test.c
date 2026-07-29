#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Drivers/Bluetooth/bluetooth.h"
#include "BSP/Portable/BluetoothLink/bluetooth_link.h"

static bool g_tx_ready;
static uint8_t g_tx_bytes[512];
static size_t g_tx_length;

bool bsp_port_bluetooth_uart_init(void)
{
    return true;
}

bool bsp_port_bluetooth_uart_try_write(uint8_t byte)
{
    if (!g_tx_ready) {
        return false;
    }
    assert(g_tx_length < sizeof(g_tx_bytes));
    g_tx_bytes[g_tx_length++] = byte;
    return true;
}

uint32_t bsp_port_bluetooth_uart_get_error_count(void)
{
    return 0U;
}

void bsp_port_bluetooth_uart_irq_handler(void)
{
}

static void reset_fake_port(void)
{
    g_tx_ready = true;
    g_tx_length = 0U;
    memset(g_tx_bytes, 0, sizeof(g_tx_bytes));
}

static void feed_text(const char *text)
{
    while (*text != '\0') {
        Bluetooth_OnRxByte((uint8_t)*text++);
    }
}

static void terminate_tx_text(void)
{
    assert(g_tx_length < sizeof(g_tx_bytes));
    g_tx_bytes[g_tx_length] = '\0';
}

static void test_master_period_ack_and_timeout(void)
{
    BluetoothLinkStatus status;
    size_t first_length;

    reset_fake_port();
    assert(BluetoothLink_Init(BLUETOOTH_LINK_ROLE_MASTER));
    BluetoothLink_Task(0U);
    terminate_tx_text();
    assert(strcmp((const char *)g_tx_bytes, "@BT:PING:0001\r\n") == 0);
    first_length = g_tx_length;

    BluetoothLink_Task(99U);
    assert(g_tx_length == first_length);
    BluetoothLink_Task(100U);
    terminate_tx_text();
    assert(strstr((const char *)g_tx_bytes, "@BT:PING:0002\r\n") != NULL);
    assert(!BluetoothLink_IsConnected());

    feed_text("@BT:ACK:0002\r\n");
    BluetoothLink_Task(101U);
    assert(BluetoothLink_IsConnected());
    BluetoothLink_GetStatus(&status);
    assert(status.received_heartbeats == 1U);
    assert(status.last_rx_sequence == 2U);

    BluetoothLink_Task(450U);
    assert(BluetoothLink_IsConnected());
    BluetoothLink_Task(451U);
    assert(!BluetoothLink_IsConnected());
}

static void test_master_rejects_stale_or_malformed_ack(void)
{
    reset_fake_port();
    assert(BluetoothLink_Init(BLUETOOTH_LINK_ROLE_MASTER));
    BluetoothLink_Task(0U);
    feed_text("@BT:ACK:FFF0\r\n");
    BluetoothLink_Task(1U);
    assert(!BluetoothLink_IsConnected());
    feed_text("@BT:ACK:XYZ1\r\n");
    BluetoothLink_Task(2U);
    assert(!BluetoothLink_IsConnected());
}

static void test_slave_replies_with_matching_sequence(void)
{
    BluetoothLinkStatus status;

    reset_fake_port();
    assert(BluetoothLink_Init(BLUETOOTH_LINK_ROLE_SLAVE));
    feed_text("@BT:PING:12AF\r\n");
    BluetoothLink_Task(25U);
    terminate_tx_text();
    assert(strcmp((const char *)g_tx_bytes, "@BT:ACK:12AF\r\n") == 0);
    assert(BluetoothLink_IsConnected());
    BluetoothLink_GetStatus(&status);
    assert(status.last_rx_sequence == 0x12AFU);
    assert(status.transmitted_heartbeats == 1U);
}

static void test_master_sends_framed_character_command(void)
{
    reset_fake_port();
    assert(BluetoothLink_Init(BLUETOOTH_LINK_ROLE_MASTER));
    assert(!BluetoothLink_SendCommand(BLUETOOTH_LINK_COMMAND_START));
    BluetoothLink_Task(0U);
    feed_text("@BT:ACK:0001\r\n");
    BluetoothLink_Task(1U);
    g_tx_length = 0U;

    assert(BluetoothLink_SendCommand(BLUETOOTH_LINK_COMMAND_START));
    assert(!BluetoothLink_SendCommand('\n'));
    assert(!BluetoothLink_SendCommand((char)0x7F));
    BluetoothLink_Task(2U);
    terminate_tx_text();
    assert(strcmp((const char *)g_tx_bytes, "@BT:CMD:S\r\n") == 0);
}

static void test_slave_command_fifo_and_overflow(void)
{
    BluetoothLinkStatus status;
    char command;
    size_t index;

    reset_fake_port();
    assert(BluetoothLink_Init(BLUETOOTH_LINK_ROLE_SLAVE));
    assert(!BluetoothLink_SendCommand('S'));
    assert(!BluetoothLink_TakeCommand(&command));
    assert(!BluetoothLink_TakeCommand(NULL));

    feed_text("@BT:CMD:S\r\n@BT:CMD:X\r\n");
    BluetoothLink_Task(10U);
    assert(BluetoothLink_TakeCommand(&command) && (command == 'S'));
    assert(BluetoothLink_TakeCommand(&command) && (command == 'X'));
    assert(!BluetoothLink_TakeCommand(&command));

    for (index = 0U;
         index < BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY + 1U; index++) {
        feed_text("@BT:CMD:A\r\n");
    }
    feed_text("@BT:CMD:\n\r\n");
    BluetoothLink_Task(20U);
    BluetoothLink_GetStatus(&status);
    assert(status.received_commands ==
           BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY + 3U);
    assert(status.command_queue_overflows == 1U);
    for (index = 0U; index < BLUETOOTH_LINK_COMMAND_QUEUE_CAPACITY; index++) {
        assert(BluetoothLink_TakeCommand(&command) && (command == 'A'));
    }
    assert(!BluetoothLink_TakeCommand(&command));
}

int main(void)
{
    test_master_period_ack_and_timeout();
    test_master_rejects_stale_or_malformed_ack();
    test_slave_replies_with_matching_sequence();
    test_master_sends_framed_character_command();
    test_slave_command_fifo_and_overflow();
    puts("bluetooth_link_test: PASS");
    return 0;
}
