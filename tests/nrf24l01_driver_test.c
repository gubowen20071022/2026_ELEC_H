#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Drivers/NRF24L01/nrf24l01.h"

#define TEST_REG_CONFIG     0x00U
#define TEST_REG_EN_AA      0x01U
#define TEST_REG_EN_RXADDR  0x02U
#define TEST_REG_SETUP_AW   0x03U
#define TEST_REG_SETUP_RETR 0x04U
#define TEST_REG_RF_CH      0x05U
#define TEST_REG_RF_SETUP   0x06U
#define TEST_REG_STATUS     0x07U
#define TEST_REG_RX_ADDR_P0 0x0AU
#define TEST_REG_TX_ADDR    0x10U
#define TEST_REG_RX_PW_P0   0x11U

#define TEST_CMD_R_RX_PAYLOAD 0x61U
#define TEST_CMD_W_TX_PAYLOAD 0xA0U
#define TEST_CMD_FLUSH_TX     0xE1U
#define TEST_CMD_FLUSH_RX     0xE2U
#define TEST_CMD_NOP          0xFFU

static bool g_port_init_result;
static bool g_force_transfer_failure;
static bool g_force_miso_high;
static bool g_csn_high;
static bool g_ce_high;
static bool g_first_byte;
static uint8_t g_command;
static uint8_t g_offset;
static uint8_t g_registers[0x20U][NRF24L01_ADDRESS_WIDTH];
static uint8_t g_tx_payload[NRF24L01_MAX_PAYLOAD_WIDTH];
static uint8_t g_tx_payload_length;
static uint8_t g_rx_payload[NRF24L01_MAX_PAYLOAD_WIDTH];
static uint8_t g_status_script[64U];
static size_t g_status_script_length;
static size_t g_status_script_index;
static uint32_t g_now_ms;
static uint32_t g_flush_tx_count;
static uint32_t g_flush_rx_count;

static uint8_t fake_current_status(void)
{
    if (g_status_script_index < g_status_script_length) {
        return g_status_script[g_status_script_index++];
    }
    return g_registers[TEST_REG_STATUS][0];
}

static void fake_set_status_script(const uint8_t *values, size_t length)
{
    assert(length <= sizeof(g_status_script));
    if (length > 0U) {
        assert(values != NULL);
        memcpy(g_status_script, values, length);
    }
    g_status_script_length = length;
    g_status_script_index = 0U;
}

static void fake_reset(void)
{
    g_port_init_result = true;
    g_force_transfer_failure = false;
    g_force_miso_high = false;
    g_csn_high = true;
    g_ce_high = false;
    g_first_byte = false;
    g_command = 0U;
    g_offset = 0U;
    memset(g_registers, 0, sizeof(g_registers));
    memset(g_tx_payload, 0, sizeof(g_tx_payload));
    g_tx_payload_length = 0U;
    memset(g_rx_payload, 0, sizeof(g_rx_payload));
    memset(g_status_script, 0, sizeof(g_status_script));
    g_status_script_length = 0U;
    g_status_script_index = 0U;
    g_now_ms = 0U;
    g_flush_tx_count = 0U;
    g_flush_rx_count = 0U;
}

bool bsp_port_nrf24l01_init(void)
{
    return g_port_init_result;
}

bool bsp_port_nrf24l01_set_ce(bool high)
{
    g_ce_high = high;
    return true;
}

bool bsp_port_nrf24l01_set_csn(bool high)
{
    g_csn_high = high;
    if (!high) {
        g_first_byte = true;
        g_command = 0U;
        g_offset = 0U;
    }
    return true;
}

bool bsp_port_nrf24l01_transfer_byte(uint8_t tx, uint8_t *rx)
{
    uint8_t register_address;
    uint8_t value = 0U;

    if (g_force_transfer_failure || g_csn_high || (rx == NULL)) {
        return false;
    }
    if (g_first_byte) {
        g_first_byte = false;
        g_command = tx;
        if (tx == TEST_CMD_NOP) {
            value = fake_current_status();
        } else {
            value = g_registers[TEST_REG_STATUS][0];
        }
        if (tx == TEST_CMD_FLUSH_TX) {
            g_flush_tx_count++;
            g_tx_payload_length = 0U;
        } else if (tx == TEST_CMD_FLUSH_RX) {
            g_flush_rx_count++;
        }
        *rx = g_force_miso_high ? 0xFFU : value;
        return true;
    }

    if ((g_command & 0xE0U) == 0x20U) {
        register_address = (uint8_t)(g_command & 0x1FU);
        if (register_address == TEST_REG_STATUS) {
            g_registers[register_address][0] &= (uint8_t)~tx;
        } else if (g_offset < NRF24L01_ADDRESS_WIDTH) {
            g_registers[register_address][g_offset] = tx;
        }
        g_offset++;
    } else if ((g_command & 0xE0U) == 0x00U) {
        register_address = (uint8_t)(g_command & 0x1FU);
        if (g_offset < NRF24L01_ADDRESS_WIDTH) {
            value = g_registers[register_address][g_offset];
        }
        g_offset++;
    } else if (g_command == TEST_CMD_W_TX_PAYLOAD) {
        if (g_tx_payload_length < sizeof(g_tx_payload)) {
            g_tx_payload[g_tx_payload_length++] = tx;
        }
    } else if (g_command == TEST_CMD_R_RX_PAYLOAD) {
        if (g_offset < sizeof(g_rx_payload)) {
            value = g_rx_payload[g_offset];
        }
        g_offset++;
    }
    *rx = g_force_miso_high ? 0xFFU : value;
    return true;
}

uint32_t bsp_port_nrf24l01_time_ms(void)
{
    return g_now_ms++;
}

static Nrf24l01Config default_config(void)
{
    Nrf24l01Config config;
    NRF24L01_GetDefaultConfig(&config);
    return config;
}

static void test_default_init_sequence(void)
{
    static const uint8_t expected_address[NRF24L01_ADDRESS_WIDTH] = {
        0x11U, 0x22U, 0x33U, 0x44U, 0x55U
    };
    Nrf24l01Config config = default_config();

    fake_reset();
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    assert(NRF24L01_IsInitialized());
    assert(g_ce_high && g_csn_high);
    assert(g_registers[TEST_REG_CONFIG][0] == 0x0BU);
    assert(g_registers[TEST_REG_EN_AA][0] == 0x3FU);
    assert(g_registers[TEST_REG_EN_RXADDR][0] == 0x01U);
    assert(g_registers[TEST_REG_SETUP_AW][0] == 0x03U);
    assert(g_registers[TEST_REG_SETUP_RETR][0] == 0x03U);
    assert(g_registers[TEST_REG_RF_CH][0] == 0x02U);
    assert(g_registers[TEST_REG_RF_SETUP][0] == 0x0EU);
    assert(g_registers[TEST_REG_RX_PW_P0][0] == 4U);
    assert(memcmp(g_registers[TEST_REG_RX_ADDR_P0],
                  expected_address,
                  sizeof(expected_address)) == 0);
    assert(g_flush_tx_count == 1U);
    assert(g_flush_rx_count == 1U);
}

static void test_send_success_and_address_restore(void)
{
    static const uint8_t tx_address[NRF24L01_ADDRESS_WIDTH] = {
        1U, 2U, 3U, 4U, 5U
    };
    static const uint8_t payload[4U] = {9U, 8U, 7U, 6U};
    static const uint8_t statuses[] = {0U, 0x20U};
    Nrf24l01Config config = default_config();

    fake_reset();
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    assert(NRF24L01_SetTxAddress(tx_address) == NRF24L01_STATUS_OK);
    fake_set_status_script(statuses, sizeof(statuses));
    assert(NRF24L01_Send(payload, sizeof(payload)) == NRF24L01_STATUS_OK);
    assert(memcmp(g_registers[TEST_REG_TX_ADDR],
                  tx_address,
                  sizeof(tx_address)) == 0);
    assert(memcmp(g_registers[TEST_REG_RX_ADDR_P0],
                  config.rx_address,
                  sizeof(config.rx_address)) == 0);
    assert(g_tx_payload_length == 0U);
    assert(g_ce_high);
}

static void test_send_errors_are_bounded_and_recovered(void)
{
    static const uint8_t payload[4U] = {1U, 2U, 3U, 4U};
    static const uint8_t max_rt[] = {0x10U};
    Nrf24l01Config config = default_config();

    fake_reset();
    config.send_timeout_ms = 3U;
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    fake_set_status_script(max_rt, sizeof(max_rt));
    assert(NRF24L01_Send(payload, sizeof(payload)) ==
           NRF24L01_STATUS_MAX_RETRIES);
    assert(g_registers[TEST_REG_CONFIG][0] == 0x0BU);
    assert(g_ce_high);

    g_registers[TEST_REG_STATUS][0] = 0U;
    fake_set_status_script(NULL, 0U);
    assert(NRF24L01_Send(payload, sizeof(payload)) ==
           NRF24L01_STATUS_TIMEOUT);
    assert(g_now_ms >= config.send_timeout_ms);
    assert(g_ce_high);
}

static void test_receive_and_source_fifo_policy(void)
{
    static const uint8_t expected[4U] = {0xA1U, 0xB2U, 0xC3U, 0xD4U};
    uint8_t payload[4U] = {0U};
    uint8_t received_length = 0U;
    Nrf24l01Config config = default_config();

    fake_reset();
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    memcpy(g_rx_payload, expected, sizeof(expected));
    g_registers[TEST_REG_STATUS][0] = 0x40U;
    assert(NRF24L01_Receive(payload, sizeof(payload), &received_length) ==
           NRF24L01_STATUS_OK);
    assert(received_length == sizeof(expected));
    assert(memcmp(payload, expected, sizeof(expected)) == 0);
    assert(g_flush_rx_count == 2U);
    assert(NRF24L01_Receive(payload, sizeof(payload), &received_length) ==
           NRF24L01_STATUS_NO_DATA);
    assert(received_length == 0U);
}

static void test_validation_and_absent_device(void)
{
    uint8_t payload[4U] = {0U};
    uint8_t length = 0U;
    Nrf24l01Config config = default_config();

    fake_reset();
    assert(NRF24L01_Init(NULL) == NRF24L01_STATUS_INVALID_ARGUMENT);
    config.payload_width = 0U;
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_INVALID_ARGUMENT);
    config = default_config();
    g_port_init_result = false;
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_PORT_ERROR);

    fake_reset();
    g_force_miso_high = true;
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_DEVICE_ABSENT);
    assert(!NRF24L01_IsInitialized());

    fake_reset();
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    assert(NRF24L01_Send(NULL, 4U) == NRF24L01_STATUS_INVALID_ARGUMENT);
    assert(NRF24L01_Send(payload, 3U) == NRF24L01_STATUS_INVALID_ARGUMENT);
    assert(NRF24L01_Receive(NULL, 4U, &length) ==
           NRF24L01_STATUS_INVALID_ARGUMENT);
    assert(NRF24L01_Receive(payload, 3U, &length) ==
           NRF24L01_STATUS_INVALID_ARGUMENT);
    assert(NRF24L01_SetTxAddress(NULL) ==
           NRF24L01_STATUS_INVALID_ARGUMENT);
    assert(NRF24L01_SetRxAddress(NULL) ==
           NRF24L01_STATUS_INVALID_ARGUMENT);
}

static void test_power_down_detection_and_recovery(void)
{
    uint8_t payload[4U] = {0U};
    uint8_t length = 0U;
    Nrf24l01Config config = default_config();

    fake_reset();
    assert(NRF24L01_Init(&config) == NRF24L01_STATUS_OK);
    assert(NRF24L01_PowerDown() == NRF24L01_STATUS_OK);
    assert(!g_ce_high);
    assert(g_registers[TEST_REG_CONFIG][0] == 0x09U);
    assert(NRF24L01_Receive(payload, sizeof(payload), &length) ==
           NRF24L01_STATUS_POWER_DOWN);
    assert(g_registers[TEST_REG_CONFIG][0] == 0x0BU);
    assert(g_ce_high);
}

int main(void)
{
    test_default_init_sequence();
    test_send_success_and_address_restore();
    test_send_errors_are_bounded_and_recovered();
    test_receive_and_source_fifo_policy();
    test_validation_and_absent_device();
    test_power_down_detection_and_recovery();
    puts("nrf24l01_driver_test: PASS");
    return 0;
}
