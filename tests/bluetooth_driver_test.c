#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Drivers/Bluetooth/bluetooth.h"

static bool g_init_result;
static bool g_tx_ready;
static uint32_t g_uart_errors;
static uint8_t g_tx_bytes[1024];
static size_t g_tx_length;

bool bsp_port_bluetooth_uart_init(void)
{
    return g_init_result;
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
    return g_uart_errors;
}

void bsp_port_bluetooth_uart_irq_handler(void)
{
}

static void reset_fake_port(void)
{
    g_init_result = true;
    g_tx_ready = true;
    g_uart_errors = 0U;
    g_tx_length = 0U;
    memset(g_tx_bytes, 0, sizeof(g_tx_bytes));
}

static void feed_text(const char *text)
{
    while (*text != '\0') {
        Bluetooth_OnRxByte((uint8_t)*text);
        text++;
    }
}

static void test_init_and_rx_task(void)
{
    BluetoothCommandState state;

    reset_fake_port();
    assert(Bluetooth_Init());
    feed_text("KCA{2#600}");
    Bluetooth_Task(25U);
    assert(Bluetooth_GetState(&state));
    assert(state.interface_mode == BLUETOOTH_INTERFACE_STEERING);
    assert(state.direction == 1U);
    assert(state.speed_mm_s == 600U);
    assert(state.last_valid_control_ms == 25U);
    assert(!Bluetooth_GetState(NULL));

    g_init_result = false;
    assert(!Bluetooth_Init());
    assert(!Bluetooth_GetState(&state));
    Bluetooth_OnRxByte((uint8_t)'A');
}

static void test_rx_overflow_and_stats(void)
{
    BluetoothStats stats;
    size_t index;

    reset_fake_port();
    assert(Bluetooth_Init());
    for (index = 0U; index < BLUETOOTH_RX_QUEUE_CAPACITY + 1U; index++) {
        Bluetooth_OnRxByte((uint8_t)'A');
    }
    Bluetooth_GetStats(&stats);
    assert(stats.rx_bytes == BLUETOOTH_RX_QUEUE_CAPACITY + 1U);
    assert(stats.rx_queue_overflows == 1U);
    Bluetooth_Task(100U);
    Bluetooth_GetStats(&stats);
    assert(stats.rx_bytes == BLUETOOTH_RX_QUEUE_CAPACITY + 1U);
    assert(stats.rx_queue_overflows == 1U);
}

static void test_tx_queue_is_atomic_and_nonblocking(void)
{
    BluetoothTelemetry telemetry = {-12, 34};
    BluetoothCommandState state;
    BluetoothStats stats;
    unsigned int queued = 0U;

    reset_fake_port();
    assert(Bluetooth_Init());
    assert(!Bluetooth_SendTelemetry(NULL));
    g_tx_ready = false;
    while (Bluetooth_SendTelemetry(&telemetry)) {
        queued++;
    }
    assert(queued > 0U);
    Bluetooth_GetStats(&stats);
    assert(stats.tx_queue_overflows == 1U);

    feed_text("{0#P}");
    Bluetooth_Task(10U);
    assert(!Bluetooth_SendTelemetry(&telemetry));
    assert(Bluetooth_GetState(&state));
    assert(state.parameter_reply_requested);

    g_tx_ready = true;
    Bluetooth_Task(11U);
    assert(g_tx_length > 0U);
    assert(Bluetooth_SendTelemetry(&telemetry));
    assert(Bluetooth_GetState(&state));
    assert(!state.parameter_reply_requested);
    Bluetooth_Task(12U);
    assert(strstr((const char *)g_tx_bytes,
                  "{C400:300:200:0:0:0:0:0:0}$") != NULL);
}

static void test_aggregate_stats_and_timeout(void)
{
    BluetoothCommandState state;
    BluetoothStats stats;

    reset_fake_port();
    assert(Bluetooth_Init());
    feed_text("A{9#1}{0-2}");
    Bluetooth_Task(100U);
    g_uart_errors = 7U;
    Bluetooth_Task(600U);
    assert(Bluetooth_GetState(&state));
    assert(!state.link_alive && state.direction == 0U);
    Bluetooth_GetStats(&stats);
    assert(stats.rejected_values == 1U);
    assert(stats.malformed_frames == 1U);
    assert(stats.uart_errors == 7U);
    Bluetooth_GetStats(NULL);
}

int main(void)
{
    test_init_and_rx_task();
    test_rx_overflow_and_stats();
    test_tx_queue_is_atomic_and_nonblocking();
    test_aggregate_stats_and_timeout();
    puts("bluetooth_driver_test: PASS");
    return 0;
}
