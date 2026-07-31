#include "bsp_port_openmv_uart.h"

#include "bsp_port_config.h"
#include "../../Portable/OpenMV/bsp_openmv_usart.h"

void bsp_port_openmv_uart_init(void)
{
    NVIC_ClearPendingIRQ(BSP_OPENMV_UART_INT_IRQn);
    NVIC_EnableIRQ(BSP_OPENMV_UART_INT_IRQn);
}

void bsp_port_openmv_rx_feed(uint8_t byte)
{
    OpenMV_RxByte(byte);
}

void bsp_port_openmv_uart_enable_irq(void)
{
    NVIC_EnableIRQ(BSP_OPENMV_UART_INT_IRQn);
}
