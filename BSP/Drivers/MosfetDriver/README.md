# 大功率 MOSFET 驱动模块

本目录提供从 STM32 PC13 开关示例迁移而来的安全 GPIO 控制 API。目标硬件使用
MSPM0G3507 PB2 连接模块 `IO/PWM`，启动默认保持低电平；负载电源不由 MCU GPIO
供电。

## API

- `MosfetDriver_Init()`：初始化软件状态并再次强制输出关闭。
- `MosfetDriver_On()`：初始化完成后将 PB2 置高。
- `MosfetDriver_Off()`：将 PB2 置低；初始化前也允许调用。
- `MosfetDriver_SetEnabled()`：按布尔值开关。
- `MosfetDriver_Toggle()`：初始化完成后翻转请求状态。
- `MosfetDriver_IsOn()`：返回最后请求状态，不代表真实负载反馈。
- `MosfetDriver_IsInitialized()`：查询驱动初始化状态。

当前按源例程采用高电平导通、低电平关闭。模块手册没有独立确认极性，因此真实
负载接入前必须用限流电源和小负载测量。代码不会自动运行 5 秒开、5 秒关的演示，
也没有 PWM、过流、过温或负载检测功能。

硬件映射集中在 `BSP/Port/MSPM0/bsp_port_config.h`，DriverLib 调用只存在于
`BSP/Port/MSPM0/bsp_port_mosfet_driver.c`。配置和验证状态见
`MIGRATION_REPORT.md`。
