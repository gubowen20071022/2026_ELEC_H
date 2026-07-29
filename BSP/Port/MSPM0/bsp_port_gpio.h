#ifndef BSP_PORT_GPIO_H
#define BSP_PORT_GPIO_H

#include <stdint.h>

/**
 * @file bsp_port_gpio.h
 * @brief MSPM0 GPIO接口（灰度传感器）
 *
 * 提供灰度传感器模拟多路复用器的GPIO操作接口。
 * 屏蔽掉具体的引脚和端口细节，上层驱动只需调用逻辑接口。
 */

/**
 * @brief 选择灰度传感器通道（AD0/AD1/AD2）
 * @param channel 通道号（0-7）
 *
 * 通过设置AD0/AD1/AD2引脚的组合来选择8个通道之一。
 * 实现：使用二进制编码
 *   - channel & 0x01 -> AD0
 *   - channel & 0x02 -> AD1
 *   - channel & 0x04 -> AD2
 */
void bsp_port_grayscale_select(uint8_t channel);

/**
 * @brief 读取灰度传感器的OUT引脚电平
 * @return 灰度值（0或1）
 *
 * 返回值：
 *   - 1：黑线（OUT低电平，取反后）
 *   - 0：白线（OUT高电平，取反后）
 */
uint8_t bsp_port_grayscale_read_out(void);

#endif // BSP_PORT_GPIO_H
