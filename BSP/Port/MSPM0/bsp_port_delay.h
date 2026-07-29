#ifndef BSP_PORT_DELAY_H
#define BSP_PORT_DELAY_H

#include <stdint.h>

/**
 * @file bsp_port_delay.h
 * @brief MSPM0 延时接口（SysTick实现）
 *
 * 提供精确的微秒和毫秒级延时功能。
 * 实现依赖MSPM0的SysTick定时器，32MHz系统时钟。
 */

/**
 * @brief 微秒延时
 * @param us 延时时间（微秒）
 */
void bsp_port_delay_us(uint32_t us);

/**
 * @brief 毫秒延时
 * @param ms 延时时间（毫秒）
 */
void bsp_port_delay_ms(uint32_t ms);

#endif // BSP_PORT_DELAY_H
