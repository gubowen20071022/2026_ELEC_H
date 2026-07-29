#include "bsp_port_i2c.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_i2c.c
 * @brief MSPM0 I2C接口实现
 *
 * 封装现有的iic_driver.c，隐藏I2C_1_INST实例细节。
 * 对上层（如OLED驱动）只暴露简洁的端口接口。
 */

// 声明现有的I2C驱动函数（来自iic_driver.c）
extern int I2C_WriteByte(I2C_Regs *i2c, uint32_t I2C_TARGET_ADDRESS,
                         uint8_t addr, uint8_t data);
extern int I2C_WriteMultiBytes(I2C_Regs *i2c, uint32_t I2C_TARGET_ADDRESS,
                               uint8_t *data, uint8_t length);

/**
 * @brief I2C写单个字节
 * @param dev_addr  从设备地址
 * @param reg_addr  寄存器地址
 * @param data      数据字节
 * @return 0 if success, non-zero if error
 *
 * 实现：直接调用iic_driver.c的I2C_WriteByte，传入固定的I2C_1_INST实例。
 */
int bsp_port_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    return I2C_WriteByte(BSP_OLED_I2C_INST, dev_addr, reg_addr, data);
}

/**
 * @brief I2C写多个字节
 * @param dev_addr  从设备地址
 * @param reg_addr  起始寄存器地址（暂未使用）
 * @param data      数据缓冲区
 * @param len       数据长度
 * @return 0 if success, non-zero if error
 *
 * 实现：调用iic_driver.c的I2C_WriteMultiBytes。
 * 注：reg_addr参数暂未使用，因为I2C_WriteMultiBytes只支持从指定地址开始的批量写。
 */
int bsp_port_i2c_write_multi(uint8_t dev_addr, uint8_t reg_addr,
                              const uint8_t *data, uint8_t len)
{
    // 注：I2C_WriteMultiBytes的签名中data不是const，需要强制转换
    return I2C_WriteMultiBytes(BSP_OLED_I2C_INST, dev_addr,
                              (uint8_t *)data, len);
}
