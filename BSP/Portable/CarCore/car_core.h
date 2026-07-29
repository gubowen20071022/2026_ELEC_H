#ifndef CAR_CORE_H
#define CAR_CORE_H

#include <stdint.h>

/**
 * @brief 小车系统初始化
 *
 * 包括：
 * - 调试串口初始化
 * - 双路开环底盘初始化
 * - OpenMV UART初始化
 * - OLED初始化
 */
void car_system_init(void);

/**
 * @brief 小车主循环（单次迭代）
 *
 * 执行内容：
 * - 读取灰度传感器
 * - 执行巡线控制
 * - 定期刷新OLED显示
 */
void car_system_loop(void);

/**
 * @brief Return the lap count selected by pressing K1 during startup.
 */
uint8_t car_system_get_target_laps(void);

#endif // CAR_CORE_H
