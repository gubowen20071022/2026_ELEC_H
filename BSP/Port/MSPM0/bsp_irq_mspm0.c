#include "bsp_port_config.h"

#if BSP_USE_LEGACY_MOTOR_UART
#include "bsp_port_motor_uart.h"
#endif
#include "bsp_port_openmv_uart.h"
#include "bsp_port_bluetooth_uart.h"
#include "bsp_port_key.h"
#include "bsp_port_time.h"
#include "ti_msp_dl_config.h"


/**
 * @file bsp_irq_mspm0.c
 * @brief MSPM0 所有中断服务函数集中文件
 *
 * 此文件集中管理MSPM0平台的所有ISR，避免分散在各驱动文件中。
 * 新硬件适配时，如果改变UART实例名称，只需修改此文件中的ISR函数名。
 *
 * 当前ISR：
 *   - UART_0_INST_IRQHandler: 调试串口（保留，可选迁移）
 *   - UART_1_INST_IRQHandler: legacy motor UART, compiled only when enabled
 *   - UART_3_INST_IRQHandler: OpenMV串口（RX）
 *   - BLUETOOTH_UART_INST_IRQHandler: Bluetooth UART2 (RX + errors)
 *   - SysTick_Handler: shared 1ms monotonic timebase
 */

#if BSP_USE_LEGACY_MOTOR_UART
// Legacy external motor-board UART state.
extern volatile bool motor_uart_tx_done;
extern volatile bool motor_uart_dma_tx_done;
#endif

void SysTick_Handler(void)
{
    bsp_port_time_systick_irq_handler();
}

/**
 * @brief UART1 legacy external motor-board interrupt handler
 *
 * 功能：
 *   - RX中断：接收电机反馈数据，逐字节喂给协议解析器
 *   - DMA TX完成：置标志位
 *   - EOT (End of Transfer) 完成：置标志位
 *
 * 原理：
 *   TX采用DMA加速，此ISR只负责检测DMA完成和发送完成的中断。
 *   RX采用普通中断接收，每个字节触发一次中断。
 */
#if BSP_USE_LEGACY_MOTOR_UART
void UART_1_INST_IRQHandler(void)
{
    uint8_t rx_byte = 0;

    switch (DL_UART_getPendingInterrupt(BSP_MOTOR_UART_INST))
    {
        case DL_UART_IIDX_RX:
            // 接收中断：从UART1读取1个字节，喂给电机协议解析器
            rx_byte = DL_UART_Main_receiveData(BSP_MOTOR_UART_INST);
            bsp_port_motor_uart_rx_feed(rx_byte);
            break;

        case DL_UART_MAIN_IIDX_EOT_DONE:
            // 发送完成中断（End of Transfer）
            motor_uart_tx_done = true;
            break;

        case DL_UART_MAIN_IIDX_DMA_DONE_TX:
            // DMA传输完成中断
            motor_uart_dma_tx_done = true;
            break;

        default:
            break;
    }
}

#endif

/**
 * @brief UART3 (OpenMV通信) 中断处理
 *
 * 功能：
 *   - RX中断：接收OpenMV发送的距离文本，逐字节处理
 *
 * 原理：
 *   OpenMV发送简单的文本格式距离数据（如"15\n"或"D:15\n"）。
 *   此ISR每收到1个字节就调用字节处理函数，在收到换行符时提交距离。
 */
void UART_3_INST_IRQHandler(void)
{
    uint8_t rx_byte = 0;

    if (DL_UART_getPendingInterrupt(BSP_OPENMV_UART_INST) == DL_UART_IIDX_RX)
    {
        // 从UART3读取1个字节，喂给OpenMV距离解析器
        rx_byte = DL_UART_Main_receiveData(BSP_OPENMV_UART_INST);
        bsp_port_openmv_rx_feed(rx_byte);
    }
}

/**
 * @brief UART2 Bluetooth interrupt dispatcher.
 *
 * The port layer drains RX bytes into the Bluetooth driver's bounded ring and
 * records UART errors. Parsing and telemetry formatting stay in main context.
 */
void BLUETOOTH_UART_INST_IRQHandler(void)
{
    bsp_port_bluetooth_uart_irq_handler();
}

/**
 * @brief UART0 (调试串口) 中断处理
 *
 * 功能：
 *   - RX中断：接收调试数据（可选）
 *   - TX中断：发送printf输出数据
 *
 * 注：此ISR原本在usart.c中，为了集中管理也可迁移到此文件。
 * 目前保留原位置，此处可作为未来扩展点。
 */
// UART_0_INST_IRQHandler 保持在 BSP/usart.c 中，因为它仅处理printf相关逻辑
// 如需集中，可从usart.c移动此处

/**
 * @brief GROUP1 interrupt handler for GPIO events.
 *
 * K1 is routed through GPIOA into GROUP1. The key port layer keeps the ISR
 * short by only recording an event bit for later processing in the main flow.
 */
void GROUP1_IRQHandler(void)
{
    uint32_t group_iidx = DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1);

#if BSP_USE_KEY_INPUT
    bsp_port_key_group1_irq_handler(group_iidx);
#endif
#if !BSP_USE_KEY_INPUT
    (void)group_iidx;
#endif
}
