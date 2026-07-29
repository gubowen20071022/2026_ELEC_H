#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Port/MSPM0/bsp_port_motor_uart.h"

int main(void)
{
    const uint8_t frame[] = { '$', 'p', 'w', 'm', '#'};

    bsp_port_motor_uart_init();
    assert(bsp_port_motor_uart_is_tx_done());
    bsp_port_motor_uart_write(frame, (uint16_t)sizeof(frame));
    bsp_port_motor_uart_write_byte_blocking(0xA5U);
    assert(bsp_port_motor_uart_is_tx_done());
    bsp_port_motor_uart_rx_feed(0x55U);
    bsp_port_motor_uart_enable_irq();

    puts("legacy_motor_uart_disabled_test: PASS");
    return 0;
}
