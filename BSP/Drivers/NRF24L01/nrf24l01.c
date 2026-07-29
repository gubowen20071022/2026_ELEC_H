#include "nrf24l01.h"

#include <stddef.h>
#include <string.h>

#include "../../Port/MSPM0/bsp_port_nrf24l01.h"

#define NRF24L01_CMD_R_REGISTER    0x00U
#define NRF24L01_CMD_W_REGISTER    0x20U
#define NRF24L01_CMD_R_RX_PAYLOAD  0x61U
#define NRF24L01_CMD_W_TX_PAYLOAD  0xA0U
#define NRF24L01_CMD_FLUSH_TX      0xE1U
#define NRF24L01_CMD_FLUSH_RX      0xE2U
#define NRF24L01_CMD_NOP           0xFFU

#define NRF24L01_REG_CONFIG        0x00U
#define NRF24L01_REG_EN_AA         0x01U
#define NRF24L01_REG_EN_RXADDR     0x02U
#define NRF24L01_REG_SETUP_AW      0x03U
#define NRF24L01_REG_SETUP_RETR    0x04U
#define NRF24L01_REG_RF_CH         0x05U
#define NRF24L01_REG_RF_SETUP      0x06U
#define NRF24L01_REG_STATUS        0x07U
#define NRF24L01_REG_RX_ADDR_P0    0x0AU
#define NRF24L01_REG_TX_ADDR       0x10U
#define NRF24L01_REG_RX_PW_P0      0x11U

#define NRF24L01_CONFIG_PWR_UP     0x02U
#define NRF24L01_CONFIG_PRIM_RX    0x01U
#define NRF24L01_STATUS_MAX_RT     0x10U
#define NRF24L01_STATUS_TX_DS      0x20U
#define NRF24L01_STATUS_RX_DR      0x40U
#define NRF24L01_STATUS_ALL_EVENTS 0x70U

typedef struct {
    Nrf24l01Config config;
    bool initialized;
} Nrf24l01State;

static Nrf24l01State g_nrf24l01;

static bool nrf24l01_transfer(uint8_t tx, uint8_t *rx)
{
    return bsp_port_nrf24l01_transfer_byte(tx, rx);
}

static bool nrf24l01_begin(void)
{
    return bsp_port_nrf24l01_set_csn(false);
}

static bool nrf24l01_end(void)
{
    return bsp_port_nrf24l01_set_csn(true);
}

static bool nrf24l01_command(uint8_t command)
{
    uint8_t ignored;
    bool ok = nrf24l01_begin();

    if (ok) {
        ok = nrf24l01_transfer(command, &ignored);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    return ok;
}

static bool nrf24l01_read_register(uint8_t address, uint8_t *value)
{
    uint8_t ignored;
    bool ok;

    if (value == NULL) {
        return false;
    }
    ok = nrf24l01_begin();
    if (ok) {
        ok = nrf24l01_transfer(
            (uint8_t)(NRF24L01_CMD_R_REGISTER | (address & 0x1FU)), &ignored);
    }
    if (ok) {
        ok = nrf24l01_transfer(NRF24L01_CMD_NOP, value);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    return ok;
}

static bool nrf24l01_write_register(uint8_t address, uint8_t value)
{
    uint8_t ignored;
    bool ok = nrf24l01_begin();

    if (ok) {
        ok = nrf24l01_transfer(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | (address & 0x1FU)), &ignored);
    }
    if (ok) {
        ok = nrf24l01_transfer(value, &ignored);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    return ok;
}

static bool nrf24l01_read_bytes(uint8_t command,
                                uint8_t *data,
                                uint8_t count)
{
    uint8_t ignored;
    uint8_t index;
    bool ok;

    if ((data == NULL) || (count == 0U)) {
        return false;
    }
    ok = nrf24l01_begin();
    if (ok) {
        ok = nrf24l01_transfer(command, &ignored);
    }
    for (index = 0U; ok && (index < count); index++) {
        ok = nrf24l01_transfer(NRF24L01_CMD_NOP, &data[index]);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    return ok;
}

static bool nrf24l01_write_bytes(uint8_t command,
                                 const uint8_t *data,
                                 uint8_t count)
{
    uint8_t ignored;
    uint8_t index;
    bool ok;

    if ((data == NULL) || (count == 0U)) {
        return false;
    }
    ok = nrf24l01_begin();
    if (ok) {
        ok = nrf24l01_transfer(command, &ignored);
    }
    for (index = 0U; ok && (index < count); index++) {
        ok = nrf24l01_transfer(data[index], &ignored);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    return ok;
}

static Nrf24l01Status nrf24l01_read_status(uint8_t *status)
{
    bool ok;

    if (status == NULL) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    ok = nrf24l01_begin();
    if (ok) {
        ok = nrf24l01_transfer(NRF24L01_CMD_NOP, status);
    }
    if (!nrf24l01_end()) {
        ok = false;
    }
    if (!ok) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (*status == 0xFFU) {
        return NRF24L01_STATUS_DEVICE_ABSENT;
    }
    return NRF24L01_STATUS_OK;
}

static Nrf24l01Status nrf24l01_set_mode(bool receive, bool powered)
{
    uint8_t config;

    if (!bsp_port_nrf24l01_set_ce(false)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (!nrf24l01_read_register(NRF24L01_REG_CONFIG, &config)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (config == 0xFFU) {
        return NRF24L01_STATUS_DEVICE_ABSENT;
    }

    if (powered) {
        config |= NRF24L01_CONFIG_PWR_UP;
    } else {
        config &= (uint8_t)~NRF24L01_CONFIG_PWR_UP;
    }
    if (receive) {
        config |= NRF24L01_CONFIG_PRIM_RX;
    } else {
        config &= (uint8_t)~NRF24L01_CONFIG_PRIM_RX;
    }
    if (!nrf24l01_write_register(NRF24L01_REG_CONFIG, config)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (powered && !bsp_port_nrf24l01_set_ce(true)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    return NRF24L01_STATUS_OK;
}

static Nrf24l01Status nrf24l01_configure_radio(void)
{
    uint8_t config;
    uint8_t setup_aw;
    uint8_t payload_width;
    Nrf24l01Status status;

    if (!bsp_port_nrf24l01_set_ce(false) ||
        !bsp_port_nrf24l01_set_csn(true) ||
        !nrf24l01_write_register(NRF24L01_REG_CONFIG, 0x08U) ||
        !nrf24l01_write_register(NRF24L01_REG_EN_AA, 0x3FU) ||
        !nrf24l01_write_register(NRF24L01_REG_EN_RXADDR, 0x01U) ||
        !nrf24l01_write_register(NRF24L01_REG_SETUP_AW, 0x03U) ||
        !nrf24l01_write_register(NRF24L01_REG_SETUP_RETR, 0x03U) ||
        !nrf24l01_write_register(NRF24L01_REG_RF_CH, 0x02U) ||
        !nrf24l01_write_register(NRF24L01_REG_RF_SETUP, 0x0EU) ||
        !nrf24l01_write_register(NRF24L01_REG_RX_PW_P0,
                                 g_nrf24l01.config.payload_width) ||
        !nrf24l01_write_bytes(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | NRF24L01_REG_RX_ADDR_P0),
            g_nrf24l01.config.rx_address,
            NRF24L01_ADDRESS_WIDTH) ||
        !nrf24l01_command(NRF24L01_CMD_FLUSH_TX) ||
        !nrf24l01_command(NRF24L01_CMD_FLUSH_RX) ||
        !nrf24l01_write_register(NRF24L01_REG_STATUS,
                                 NRF24L01_STATUS_ALL_EVENTS)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }

    status = nrf24l01_set_mode(true, true);
    if (status != NRF24L01_STATUS_OK) {
        return status;
    }
    if (!nrf24l01_read_register(NRF24L01_REG_CONFIG, &config) ||
        !nrf24l01_read_register(NRF24L01_REG_SETUP_AW, &setup_aw) ||
        !nrf24l01_read_register(NRF24L01_REG_RX_PW_P0, &payload_width)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if ((config == 0xFFU) || (setup_aw == 0xFFU) ||
        (payload_width == 0xFFU)) {
        return NRF24L01_STATUS_DEVICE_ABSENT;
    }
    if (((config & 0x0BU) != 0x0BU) || (setup_aw != 0x03U) ||
        (payload_width != g_nrf24l01.config.payload_width)) {
        return NRF24L01_STATUS_INVALID_DEVICE_STATUS;
    }
    return NRF24L01_STATUS_OK;
}

static void nrf24l01_recover_after_error(void)
{
    if (nrf24l01_configure_radio() != NRF24L01_STATUS_OK) {
        g_nrf24l01.initialized = false;
    }
}

void NRF24L01_GetDefaultConfig(Nrf24l01Config *config)
{
    static const uint8_t address[NRF24L01_ADDRESS_WIDTH] = {
        0x11U, 0x22U, 0x33U, 0x44U, 0x55U
    };

    if (config == NULL) {
        return;
    }
    memcpy(config->tx_address, address, sizeof(address));
    memcpy(config->rx_address, address, sizeof(address));
    config->payload_width = NRF24L01_SOURCE_PAYLOAD_WIDTH;
    config->send_timeout_ms = NRF24L01_DEFAULT_SEND_TIMEOUT_MS;
}

Nrf24l01Status NRF24L01_Init(const Nrf24l01Config *config)
{
    Nrf24l01Status status;

    g_nrf24l01.initialized = false;
    if ((config == NULL) || (config->payload_width == 0U) ||
        (config->payload_width > NRF24L01_MAX_PAYLOAD_WIDTH) ||
        (config->send_timeout_ms == 0U)) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    g_nrf24l01.config = *config;
    if (!bsp_port_nrf24l01_init()) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    status = nrf24l01_configure_radio();
    if (status == NRF24L01_STATUS_OK) {
        g_nrf24l01.initialized = true;
    }
    return status;
}

Nrf24l01Status NRF24L01_Recover(void)
{
    Nrf24l01Status status;

    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    status = nrf24l01_configure_radio();
    if (status != NRF24L01_STATUS_OK) {
        g_nrf24l01.initialized = false;
    }
    return status;
}

Nrf24l01Status NRF24L01_SetTxAddress(
    const uint8_t address[NRF24L01_ADDRESS_WIDTH])
{
    if (address == NULL) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    memcpy(g_nrf24l01.config.tx_address, address, NRF24L01_ADDRESS_WIDTH);
    return NRF24L01_STATUS_OK;
}

Nrf24l01Status NRF24L01_SetRxAddress(
    const uint8_t address[NRF24L01_ADDRESS_WIDTH])
{
    if (address == NULL) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    if (!nrf24l01_write_bytes(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | NRF24L01_REG_RX_ADDR_P0),
            address,
            NRF24L01_ADDRESS_WIDTH)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    memcpy(g_nrf24l01.config.rx_address, address, NRF24L01_ADDRESS_WIDTH);
    return NRF24L01_STATUS_OK;
}

Nrf24l01Status NRF24L01_Send(const uint8_t *payload, uint8_t length)
{
    uint8_t radio_status;
    uint32_t started_ms;
    Nrf24l01Status result;
    Nrf24l01Status cleanup_status;

    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    if ((payload == NULL) || (length != g_nrf24l01.config.payload_width)) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    if (!nrf24l01_write_bytes(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | NRF24L01_REG_TX_ADDR),
            g_nrf24l01.config.tx_address,
            NRF24L01_ADDRESS_WIDTH) ||
        !nrf24l01_write_bytes(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | NRF24L01_REG_RX_ADDR_P0),
            g_nrf24l01.config.tx_address,
            NRF24L01_ADDRESS_WIDTH) ||
        !nrf24l01_write_bytes(NRF24L01_CMD_W_TX_PAYLOAD,
                              payload,
                              length)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    result = nrf24l01_set_mode(false, true);
    if (result != NRF24L01_STATUS_OK) {
        return result;
    }

    started_ms = bsp_port_nrf24l01_time_ms();
    for (;;) {
        result = nrf24l01_read_status(&radio_status);
        if (result != NRF24L01_STATUS_OK) {
            break;
        }
        if ((radio_status & (NRF24L01_STATUS_MAX_RT |
                             NRF24L01_STATUS_TX_DS)) ==
            (NRF24L01_STATUS_MAX_RT | NRF24L01_STATUS_TX_DS)) {
            result = NRF24L01_STATUS_INVALID_DEVICE_STATUS;
            break;
        }
        if ((radio_status & NRF24L01_STATUS_MAX_RT) != 0U) {
            result = NRF24L01_STATUS_MAX_RETRIES;
            break;
        }
        if ((radio_status & NRF24L01_STATUS_TX_DS) != 0U) {
            result = NRF24L01_STATUS_OK;
            break;
        }
        if ((uint32_t)(bsp_port_nrf24l01_time_ms() - started_ms) >=
            g_nrf24l01.config.send_timeout_ms) {
            result = NRF24L01_STATUS_TIMEOUT;
            break;
        }
    }

    cleanup_status = NRF24L01_STATUS_OK;
    if (!nrf24l01_write_register(NRF24L01_REG_STATUS,
                                 (uint8_t)(NRF24L01_STATUS_MAX_RT |
                                           NRF24L01_STATUS_TX_DS)) ||
        !nrf24l01_command(NRF24L01_CMD_FLUSH_TX) ||
        !nrf24l01_write_bytes(
            (uint8_t)(NRF24L01_CMD_W_REGISTER | NRF24L01_REG_RX_ADDR_P0),
            g_nrf24l01.config.rx_address,
            NRF24L01_ADDRESS_WIDTH)) {
        cleanup_status = NRF24L01_STATUS_PORT_ERROR;
    }
    if (nrf24l01_set_mode(true, true) != NRF24L01_STATUS_OK) {
        cleanup_status = NRF24L01_STATUS_PORT_ERROR;
    }
    if ((result != NRF24L01_STATUS_OK) &&
        (result != NRF24L01_STATUS_PORT_ERROR)) {
        nrf24l01_recover_after_error();
    }
    if ((result == NRF24L01_STATUS_OK) &&
        (cleanup_status != NRF24L01_STATUS_OK)) {
        return cleanup_status;
    }
    return result;
}

Nrf24l01Status NRF24L01_Receive(uint8_t *payload,
                                uint8_t capacity,
                                uint8_t *received_length)
{
    uint8_t radio_status;
    uint8_t config;
    Nrf24l01Status status;

    if (received_length != NULL) {
        *received_length = 0U;
    }
    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    if ((payload == NULL) || (received_length == NULL) ||
        (capacity < g_nrf24l01.config.payload_width)) {
        return NRF24L01_STATUS_INVALID_ARGUMENT;
    }
    status = nrf24l01_read_status(&radio_status);
    if (status != NRF24L01_STATUS_OK) {
        return status;
    }
    if (!nrf24l01_read_register(NRF24L01_REG_CONFIG, &config)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (config == 0xFFU) {
        return NRF24L01_STATUS_DEVICE_ABSENT;
    }
    if ((config & NRF24L01_CONFIG_PWR_UP) == 0U) {
        nrf24l01_recover_after_error();
        return NRF24L01_STATUS_POWER_DOWN;
    }
    if ((radio_status & (NRF24L01_STATUS_MAX_RT |
                         NRF24L01_STATUS_TX_DS)) ==
        (NRF24L01_STATUS_MAX_RT | NRF24L01_STATUS_TX_DS)) {
        nrf24l01_recover_after_error();
        return NRF24L01_STATUS_INVALID_DEVICE_STATUS;
    }
    if ((radio_status & NRF24L01_STATUS_RX_DR) == 0U) {
        return NRF24L01_STATUS_NO_DATA;
    }
    if (!nrf24l01_read_bytes(NRF24L01_CMD_R_RX_PAYLOAD,
                             payload,
                             g_nrf24l01.config.payload_width) ||
        !nrf24l01_write_register(NRF24L01_REG_STATUS,
                                 NRF24L01_STATUS_RX_DR) ||
        !nrf24l01_command(NRF24L01_CMD_FLUSH_RX)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    *received_length = g_nrf24l01.config.payload_width;
    return NRF24L01_STATUS_OK;
}

Nrf24l01Status NRF24L01_PowerDown(void)
{
    uint8_t config;

    if (!g_nrf24l01.initialized) {
        return NRF24L01_STATUS_NOT_INITIALIZED;
    }
    if (!bsp_port_nrf24l01_set_ce(false) ||
        !nrf24l01_read_register(NRF24L01_REG_CONFIG, &config)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    if (config == 0xFFU) {
        return NRF24L01_STATUS_DEVICE_ABSENT;
    }
    config &= (uint8_t)~NRF24L01_CONFIG_PWR_UP;
    if (!nrf24l01_write_register(NRF24L01_REG_CONFIG, config)) {
        return NRF24L01_STATUS_PORT_ERROR;
    }
    return NRF24L01_STATUS_OK;
}

bool NRF24L01_IsInitialized(void)
{
    return g_nrf24l01.initialized;
}
