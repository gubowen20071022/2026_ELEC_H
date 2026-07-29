#include "bsp_port_nrf24l01.h"

#include <stddef.h>

/*
 * Safe placeholder only. The migrate-feature workflow requires the user to
 * add and generate the five NRF24L01 GPIOs in SysConfig. This port therefore
 * reports unavailable until the generated identifiers have been read back
 * and the real GPIO implementation is added.
 */
bool bsp_port_nrf24l01_init(void)
{
    return false;
}

bool bsp_port_nrf24l01_set_ce(bool high)
{
    (void)high;
    return false;
}

bool bsp_port_nrf24l01_set_csn(bool high)
{
    (void)high;
    return false;
}

bool bsp_port_nrf24l01_transfer_byte(uint8_t tx, uint8_t *rx)
{
    (void)tx;
    if (rx != NULL) {
        *rx = 0xFFU;
    }
    return false;
}

uint32_t bsp_port_nrf24l01_time_ms(void)
{
    return 0U;
}
