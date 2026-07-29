#ifndef BSP_PORT_MOTOR_UART_H
#define BSP_PORT_MOTOR_UART_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @file bsp_port_motor_uart.h
 * @brief MSPM0 电机UART接口
 *
 * 提供与四路电机驱动板的UART通信接口。
 * 底层使用DMA加速TX，中断接收RX字节。
 * 屏蔽UART1实例、DMA通道等硬件细节。
 */

/**
 * @brief 初始化电机UART（使能中断）
 *
 * 调用此函数后，UART1接收中断会被使能，
 * 每收到1个字节时调用ISR将其喂给电机协议解析器。
 */
void bsp_port_motor_uart_init(void);

/**
 * @brief 通过DMA发送数据到电机驱动板
 * @param data 待发送数据指针
 * @param len  数据长度（字节数）
 *
 * 使用DMA加速发送，无需CPU阻塞在串口发送。
 * 可用于高频控制帧（如速度控制）的快速传输。
 */
void bsp_port_motor_uart_write(const uint8_t *data, uint16_t len);

/** Legacy blocking byte output used only by the compatibility protocol. */
void bsp_port_motor_uart_write_byte_blocking(uint8_t byte);

/**
 * @brief 喂1个字节给电机协议解析器
 * @param byte 接收到的1个字节
 *
 * 此函数由UART1 ISR调用，逐字节将接收到的数据
 * 喂给电机驱动板的协议解析器。
 * 协议解析器负责判定帧完整性和置标志位。
 */
void bsp_port_motor_uart_rx_feed(uint8_t byte);

/**
 * @brief 使能电机UART接收中断
 *
 * 在系统启动时调用，将UART1接收中断加入NVIC。
 */
void bsp_port_motor_uart_enable_irq(void);

/** Return true when the legacy backend is idle or disabled. */
bool bsp_port_motor_uart_is_tx_done(void);

#endif // BSP_PORT_MOTOR_UART_H
