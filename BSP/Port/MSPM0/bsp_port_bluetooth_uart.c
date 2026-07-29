#include "bsp_port_bluetooth_uart.h"

#include "BSP/Drivers/Bluetooth/bluetooth.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

static volatile uint32_t g_bluetooth_uart_errors;

bool bsp_port_bluetooth_uart_init(void)
{
    const uint32_t error_interrupts =
        DL_UART_MAIN_INTERRUPT_OVERRUN_ERROR |
        DL_UART_MAIN_INTERRUPT_BREAK_ERROR |
        DL_UART_MAIN_INTERRUPT_PARITY_ERROR |
        DL_UART_MAIN_INTERRUPT_FRAMING_ERROR |
        DL_UART_MAIN_INTERRUPT_RX_TIMEOUT_ERROR |
        DL_UART_MAIN_INTERRUPT_NOISE_ERROR;

    g_bluetooth_uart_errors = 0U;
    DL_UART_Main_enableInterrupt(BSP_BLUETOOTH_UART_INST, error_interrupts);
    NVIC_ClearPendingIRQ(BSP_BLUETOOTH_UART_INT_IRQn);
    NVIC_SetPriority(BSP_BLUETOOTH_UART_INT_IRQn,
                     BSP_BLUETOOTH_UART_IRQ_PRIORITY);
    NVIC_EnableIRQ(BSP_BLUETOOTH_UART_INT_IRQn);
    return true;
}

bool bsp_port_bluetooth_uart_try_write(uint8_t byte)
{
    if (DL_UART_Main_isTXFIFOFull(BSP_BLUETOOTH_UART_INST)) {
        return false;
    }
    DL_UART_Main_transmitData(BSP_BLUETOOTH_UART_INST, byte);
    return true;
}

uint32_t bsp_port_bluetooth_uart_get_error_count(void)
{
    return g_bluetooth_uart_errors;
}

void bsp_port_bluetooth_uart_irq_handler(void)
{
    for (;;) {
        DL_UART_IIDX interrupt =
            DL_UART_Main_getPendingInterrupt(BSP_BLUETOOTH_UART_INST);

        switch (interrupt) {
            case DL_UART_IIDX_RX:
                Bluetooth_OnRxByte(
                    DL_UART_Main_receiveData(BSP_BLUETOOTH_UART_INST));
                break;
            case DL_UART_IIDX_OVERRUN_ERROR:
            case DL_UART_IIDX_BREAK_ERROR:
            case DL_UART_IIDX_PARITY_ERROR:
            case DL_UART_IIDX_FRAMING_ERROR:
            case DL_UART_IIDX_RX_TIMEOUT_ERROR:
            case DL_UART_IIDX_NOISE_ERROR:
                g_bluetooth_uart_errors++;
                break;
            case DL_UART_IIDX_NO_INTERRUPT:
            default:
                return;
        }
    }
}
