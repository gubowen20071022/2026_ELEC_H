#include "bsp_port_motor_uart.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_motor_uart.c
 * @brief MSPM0 电机UART接口实现
 *
 * 封装UART1底层操作，提供DMA发送和中断接收接口。
 * 原理：
 *   - TX: DMA加速发送电机控制指令，不阻塞CPU
 *   - RX: 中断接收反馈数据，逐字节喂给协议解析器
 */

// Legacy motor-UART transmit flags. They remain defined while the backend is
// disabled so old source files can still link without touching UART/DMA.
volatile bool motor_uart_tx_done = true;
volatile bool motor_uart_dma_tx_done = true;

#if BSP_USE_LEGACY_MOTOR_UART

/**
 * @brief 初始化电机UART（使能中断）
 */
void bsp_port_motor_uart_init(void)
{
    // 清除UART1之前的中断待处理标志
    NVIC_ClearPendingIRQ(BSP_MOTOR_UART_INT_IRQn);

    // 使能DMA通道（用于TX加速）
    DL_DMA_enableChannel(BSP_MOTOR_DMA_INST, BSP_MOTOR_DMA_CHAN_ID);

    // 使能UART1中断（RX/TX/DMA完成）
    NVIC_EnableIRQ(BSP_MOTOR_UART_INT_IRQn);
}

/**
 * @brief 通过DMA发送数据
 * @param data 待发送数据指针
 * @param len  数据长度
 *
 * DMA工作流程：
 * 1. 设置源地址（data）
 * 2. 设置目标地址（UART1 TXDATA寄存器）
 * 3. 设置传输大小
 * 4. 使能DMA通道，发送完成后会触发DMA_DONE_TX中断
 */
void bsp_port_motor_uart_write(const uint8_t *data, uint16_t len)
{
    // 只有在前一次发送完成后，才能启动新的DMA传输
    if (motor_uart_tx_done)
    {
        // 设置DMA源地址（待发送数据）
        DL_DMA_setSrcAddr(BSP_MOTOR_DMA_INST, BSP_MOTOR_DMA_CHAN_ID, (uint32_t)data);

        // 设置DMA目标地址（UART1的TXDATA寄存器）
        DL_DMA_setDestAddr(BSP_MOTOR_DMA_INST, BSP_MOTOR_DMA_CHAN_ID,
                          (uint32_t)(&BSP_MOTOR_UART_INST->TXDATA));

        // 设置传输大小（字节数）
        DL_DMA_setTransferSize(BSP_MOTOR_DMA_INST, BSP_MOTOR_DMA_CHAN_ID, len);

        // 使能DMA通道，开始传输
        DL_DMA_enableChannel(BSP_MOTOR_DMA_INST, BSP_MOTOR_DMA_CHAN_ID);

        // 置标志，表示发送已启动
        motor_uart_tx_done = false;
        motor_uart_dma_tx_done = false;
    }
}

void bsp_port_motor_uart_write_byte_blocking(uint8_t byte)
{
    while (DL_UART_isBusy(BSP_MOTOR_UART_INST)) {
    }
    DL_UART_Main_transmitData(BSP_MOTOR_UART_INST, byte);
}

/**
 * @brief 喂1个字节给电机协议解析器
 * @param byte 接收到的1个字节
 *
 * 此函数由UART1 RX中断调用。
 * 它将字节转发给电机驱动板协议解析器 Deal_Control_Rxtemp()。
 * 协议解析器会在接收到完整帧（$..#）时置标志位。
 */
void bsp_port_motor_uart_rx_feed(uint8_t byte)
{
    // 外部定义的电机协议解析函数
    extern void Deal_Control_Rxtemp(uint8_t rxtemp);
    Deal_Control_Rxtemp(byte);
}

/**
 * @brief 使能电机UART中断
 *
 * 该函数通常在系统初始化时调用。
 * 也可以在想要暂停接收后重新启用中断时调用。
 */
void bsp_port_motor_uart_enable_irq(void)
{
    NVIC_EnableIRQ(BSP_MOTOR_UART_INT_IRQn);
}

/**
 * @brief 返回电机UART发送完成标志
 * @return true if tx is done, false if tx is in progress
 *
 * 可被上层驱动查询，判断是否可以发送下一条指令。
 */
bool bsp_port_motor_uart_is_tx_done(void)
{
    return motor_uart_tx_done;
}

#else

void bsp_port_motor_uart_init(void)
{
    motor_uart_tx_done = true;
    motor_uart_dma_tx_done = true;
}

void bsp_port_motor_uart_write(const uint8_t *data, uint16_t len)
{
    (void)data;
    (void)len;
    motor_uart_tx_done = true;
    motor_uart_dma_tx_done = true;
}

void bsp_port_motor_uart_write_byte_blocking(uint8_t byte)
{
    (void)byte;
}

void bsp_port_motor_uart_rx_feed(uint8_t byte)
{
    (void)byte;
}

void bsp_port_motor_uart_enable_irq(void)
{
}

bool bsp_port_motor_uart_is_tx_done(void)
{
    return true;
}

#endif
