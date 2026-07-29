#include "bsp_port_openmv_uart.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_openmv_uart.c
 * @brief MSPM0 OpenMV UART接口实现
 *
 * 封装UART3底层操作，提供接收字节的接口。
 * OpenMV通常发送简单的文本格式距离数据，如 "15\n" 或 "D:15\n"。
 */

/**
 * @brief 初始化OpenMV UART（使能中断）
 */
void bsp_port_openmv_uart_init(void)
{
    // 清除UART3之前的中断待处理标志
    NVIC_ClearPendingIRQ(BSP_OPENMV_UART_INT_IRQn);

    // 使能UART3中断（RX）
    NVIC_EnableIRQ(BSP_OPENMV_UART_INT_IRQn);
}

/**
 * @brief 喂1个字节给OpenMV距离解析器
 * @param byte 接收到的1个字节
 *
 * 此函数由UART3 RX中断调用。
 * 它内部调用OpenMV协议层的字节处理函数。
 */
void bsp_port_openmv_rx_feed(uint8_t byte)
{
    // 外部定义的OpenMV距离字节处理函数
    // 该函数会逐字节解析距离数据，在接收到完整行时更新全局距离值
    extern void OpenMV_RxByte(uint8_t byte);
    OpenMV_RxByte(byte);
}

/**
 * @brief 使能OpenMV UART中断
 */
void bsp_port_openmv_uart_enable_irq(void)
{
    NVIC_EnableIRQ(BSP_OPENMV_UART_INT_IRQn);
}
