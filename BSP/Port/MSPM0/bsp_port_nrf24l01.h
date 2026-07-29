#ifndef BSP_PORT_NRF24L01_H
#define BSP_PORT_NRF24L01_H

#include <stdbool.h>
#include <stdint.h>

bool bsp_port_nrf24l01_init(void);
bool bsp_port_nrf24l01_set_ce(bool high);
bool bsp_port_nrf24l01_set_csn(bool high);
bool bsp_port_nrf24l01_transfer_byte(uint8_t tx, uint8_t *rx);
uint32_t bsp_port_nrf24l01_time_ms(void);

#endif
