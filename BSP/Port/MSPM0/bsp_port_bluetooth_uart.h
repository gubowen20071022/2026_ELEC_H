#ifndef BSP_PORT_BLUETOOTH_UART_H
#define BSP_PORT_BLUETOOTH_UART_H

#include <stdbool.h>
#include <stdint.h>

bool bsp_port_bluetooth_uart_init(void);
bool bsp_port_bluetooth_uart_try_write(uint8_t byte);
uint32_t bsp_port_bluetooth_uart_get_error_count(void);
void bsp_port_bluetooth_uart_irq_handler(void);

#endif
