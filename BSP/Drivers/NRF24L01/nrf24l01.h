#ifndef NRF24L01_H
#define NRF24L01_H

#include <stdbool.h>
#include <stdint.h>

#define NRF24L01_ADDRESS_WIDTH            5U
#define NRF24L01_MAX_PAYLOAD_WIDTH       32U
#define NRF24L01_SOURCE_PAYLOAD_WIDTH     4U
#define NRF24L01_DEFAULT_SEND_TIMEOUT_MS 20U

typedef enum {
    NRF24L01_STATUS_OK = 0,
    NRF24L01_STATUS_NO_DATA,
    NRF24L01_STATUS_INVALID_ARGUMENT,
    NRF24L01_STATUS_NOT_INITIALIZED,
    NRF24L01_STATUS_PORT_ERROR,
    NRF24L01_STATUS_DEVICE_ABSENT,
    NRF24L01_STATUS_MAX_RETRIES,
    NRF24L01_STATUS_INVALID_DEVICE_STATUS,
    NRF24L01_STATUS_TIMEOUT,
    NRF24L01_STATUS_POWER_DOWN
} Nrf24l01Status;

typedef struct {
    uint8_t tx_address[NRF24L01_ADDRESS_WIDTH];
    uint8_t rx_address[NRF24L01_ADDRESS_WIDTH];
    uint8_t payload_width;
    uint32_t send_timeout_ms;
} Nrf24l01Config;

void NRF24L01_GetDefaultConfig(Nrf24l01Config *config);
Nrf24l01Status NRF24L01_Init(const Nrf24l01Config *config);
Nrf24l01Status NRF24L01_Recover(void);
Nrf24l01Status NRF24L01_SetTxAddress(
    const uint8_t address[NRF24L01_ADDRESS_WIDTH]);
Nrf24l01Status NRF24L01_SetRxAddress(
    const uint8_t address[NRF24L01_ADDRESS_WIDTH]);
Nrf24l01Status NRF24L01_Send(const uint8_t *payload, uint8_t length);
Nrf24l01Status NRF24L01_Receive(uint8_t *payload,
                                uint8_t capacity,
                                uint8_t *received_length);
Nrf24l01Status NRF24L01_PowerDown(void);
bool NRF24L01_IsInitialized(void);

#endif
