#include "bsp_port_gpio.h"
#include "bsp_port_config.h"
#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_gpio.c
 * @brief MSPM0 GPIO接口实现（灰度传感器）
 */

/**
 * @brief 选择灰度传感器通道
 * @param channel 通道号（0-7）
 *
 * 实现原理：
 * 灰度传感器使用3条地址线(AD0, AD1, AD2)进行8通道多路复用
 * channel为3位二进制编码：
 *   - Bit0 -> AD0
 *   - Bit1 -> AD1
 *   - Bit2 -> AD2
 */
void bsp_port_grayscale_select(uint8_t channel)
{
    // 根据channel的各位设置对应的AD引脚
    if (channel & 0x01) {
        DL_GPIO_setPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD0_PIN);
    } else {
        DL_GPIO_clearPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD0_PIN);
    }

    if (channel & 0x02) {
        DL_GPIO_setPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD1_PIN);
    } else {
        DL_GPIO_clearPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD1_PIN);
    }

    if (channel & 0x04) {
        DL_GPIO_setPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD2_PIN);
    } else {
        DL_GPIO_clearPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_AD2_PIN);
    }
}

/**
 * @brief 读取灰度传感器OUT引脚
 * @return 灰度值（0或1）
 *
 * 极性：OUT低电平表示黑线，所以需要取反。
 * 当BSP_GRAYSCALE_ACTIVE_LOW=1时，返回取反值。
 */
// uint8_t bsp_port_grayscale_read_out(void)
// {
//     uint8_t out_level =DL_GPIO_readPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_OUT_PIN);

//     // 如果OUT低电平为黑线（极性为反），则返回取反值
//     if (BSP_GRAYSCALE_ACTIVE_LOW) {
//         return (out_level == 0) ? 1 : 0;
//     } else {
//         return out_level ? 1 : 0;
//     }
// }
uint8_t bsp_port_grayscale_read_out(void)
{
    // ✅ 修复：使用 uint32_t 接收返回值
    uint32_t out_level = DL_GPIO_readPins(BSP_GRAYSENSOR_PORT, BSP_GRAYSENSOR_OUT_PIN);

    /* The complete tracking stack uses one convention:
     * 0 = black, 1 = white. Convert the electrical active level here. */
    if (BSP_GRAYSCALE_ACTIVE_LOW) {
        return (out_level == 0U) ? 1 : 0;
    } else {
        return (out_level != 0U) ? 1 : 0;
    }
}
