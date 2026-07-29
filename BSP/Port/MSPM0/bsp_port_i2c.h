#ifndef BSP_PORT_I2C_H
#define BSP_PORT_I2C_H

#include <stdint.h>

/**
 * @file bsp_port_i2c.h
 * @brief MSPM0 I2C接口
 *
 * 提供I2C通信接口，主要用于OLED SSD1306显示屏的命令和数据写入。
 * 屏蔽I2C1实例等硬件细节。
 */

/**
 * @brief I2C写单个字节
 * @param dev_addr 从设备I2C地址
 * @param reg_addr 寄存器/控制字节地址
 * @param data     待写入的数据字节
 * @return 0 if success, non-zero if error
 *
 * 用于向I2C设备的指定寄存器写入1个字节。
 * 对于OLED：
 *   - reg_addr = 0x00: 写命令字节
 *   - reg_addr = 0x40: 写数据字节
 */
int bsp_port_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);

/**
 * @brief I2C写多个字节
 * @param dev_addr 从设备I2C地址
 * @param reg_addr 起始寄存器地址
 * @param data     待写入的数据缓冲区
 * @param len      数据长度（字节数）
 * @return 0 if success, non-zero if error
 *
 * 用于批量写入多个字节（可选实现，先支持逐字节写入）。
 */
int bsp_port_i2c_write_multi(uint8_t dev_addr, uint8_t reg_addr,
                              const uint8_t *data, uint8_t len);

#endif // BSP_PORT_I2C_H
