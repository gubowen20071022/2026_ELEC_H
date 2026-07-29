#ifndef BSP_PORT_OPENMV_UART_H
#define BSP_PORT_OPENMV_UART_H

#include <stdint.h>

/**
 * @file bsp_port_openmv_uart.h
 * @brief MSPM0 OpenMV UART接口
 *
 * 提供与OpenMV模块的UART通信接口。
 * 底层使用中断接收OpenMV发送的距离数据（文本格式）。
 * 屏蔽UART3实例等硬件细节。
 */

/**
 * @brief 初始化OpenMV UART（使能中断）
 *
 * 调用此函数后，UART3接收中断会被使能。
 * 每收到1个字节时，ISR将调用 bsp_port_openmv_rx_feed() 处理。
 */
void bsp_port_openmv_uart_init(void);

/**
 * @brief 喂1个字节给OpenMV距离解析器
 * @param byte 接收到的1个字节
 *
 * 此函数由UART3 RX中断调用。
 * 它将字节转发给OpenMV距离解析器。
 * 解析器识别换行符后，会提取数字并更新全局距离值。
 */
void bsp_port_openmv_rx_feed(uint8_t byte);

/**
 * @brief 使能OpenMV UART中断
 *
 * 该函数通常在系统初始化时调用。
 */
void bsp_port_openmv_uart_enable_irq(void);

#endif // BSP_PORT_OPENMV_UART_H
