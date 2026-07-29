# MOSFET 驱动模块迁移记录

## 迁移结果

迁移来源为 `feature_extraction_mosfet_driver_module_stm32_to_mspm0g3507.md`。
源代码使用 STM32F103C8 PC13，高电平保持约 5 秒、低电平保持约 5 秒，并以阻塞
延时循环执行。目标实现保留单路主动高开关语义，但改为显式非阻塞 API，不自动
周期通断负载。

## API 映射

| STM32 源操作 | MSPM0 目标实现 |
|---|---|
| `GPIO_Configuration()` 的 PC13 部分 | 人工 SysConfig 初始化 PB2；`MosfetDriver_Init()` 再次安全关闭 |
| `GPIO_SetBits(GPIOC, GPIO_Pin_13)` | `MosfetDriver_On()` -> `DL_GPIO_setPins()` |
| `GPIO_ResetBits(GPIOC, GPIO_Pin_13)` | `MosfetDriver_Off()` -> `DL_GPIO_clearPins()` |
| `IO_control()` | 不直接复制；由应用显式调用开关 API |
| `delay_ms(5000)` | 删除阻塞延时；当前没有自动周期控制 |
| 未使用的 PB6 输入配置 | 不迁移 |

## 目标资源

| 资源 | 分配与状态 |
|---|---|
| GPIO | PB2 / `MOSFET_DRIVER_PIN_10_PIN`，已生成并回读 |
| IOMUX | `IOMUX_PINCM15`，已生成并回读 |
| 初始状态 | 生成代码先清零后使能输出；应用初始化再次关闭 |
| 定时器 / PWM | 不使用 |
| 中断 / DMA | 不使用 |
| 软件状态 | 2 个静态 `bool`，无动态内存 |

本次人工 SysConfig 同步移除了已停用的 PB0/PB1 超声波 GPIO 实例；MosfetDriver
没有复用这两个引脚，而是独占 PB2。PB6/PB7 继续属于电机 UART，PB24 继续属于
蜂鸣器，这些资源未被修改。

## 设计差异与安全边界

- 自动 5 秒开/5 秒关演示被有意删除，避免阻塞车辆控制和意外给负载通电。
- 初始化前的打开和翻转请求会失败；关闭请求始终允许执行。
- 当前只支持源例程的主动高假设。主动低会与现有低电平启动配置冲突，因此编译期拒绝。
- `MosfetDriver_IsOn()` 仅报告软件请求，没有电流、温度、开路或短路反馈。
- 异常处理无法替代硬件保险、限流、续流二极管/TVS 或独立失效安全设计。

## 验证记录

### 已完成的软件验证

- 人工 SysConfig 已生成，且回读到 PB2、`IOMUX_PINCM15` 和真实生成宏。
- 生成 GPIO 初始化顺序已静态确认：配置输出 -> 清零 -> 使能输出。
- GCC 主机测试通过，覆盖初始化前拒绝打开、初始化关闭、开、关、翻转、显式设置和重复初始化关闭。
- 新增 Driver/Port 源文件使用 TI Arm Clang 4.0.4.LTS、当前 `Debug/syscfg/device.opt` 编译通过；除 SDK 2.08 内联函数既有的 `unused-parameter` 外，新增源码按 `-Wall -Wextra -Werror` 检查通过。
- 修改后的 `car_core.c`、`race_controller.c` 使用当前工程参数编译通过。
- 使用 `Debug/ccsObjs.opt` 正式对象清单、替换上述应用对象并加入 MOSFET 对象后，临时整机链接成功。链接器仍报告工程既有的默认 `0x800` 字节 `.sysmem` 提示，没有新增未解析符号。
- 与用户人工生成后的 `Debug/EightWayTrack.map` 基线相比，当前实际入口仅引用安全初始化路径：FLASH 从 `0xAE78` 增至 `0xAEA8`（+48 B），SRAM 从 `0x1669` 增至 `0x166B`（+2 B）。未被应用调用的开关 API 会由链接器移除，未来实际调用后映像会略有增加。
- 未修改的 `race_selection_test` 回归测试通过。未修改的 `square_line_tracker_test` 和 `heading_hold_test` 在当前工作区分别停在原有行为断言 `forward_speed == 0`、`turn_speed == 50`；这两个测试只编译各自模块与 PID，不链接 MOSFET 代码，因此记录为与本迁移隔离的现有工作区测试不一致，未越界修改。

### 待硬件验证

1. 仅接控制端和共地，用示波器确认复位及启动期间 PB2 无高脉冲。
2. 使用限流电源和小型阻性负载，确认低电平关闭、高电平导通。
3. 测量模块输入电平、输出压降、负载启动电流和温升。
4. 若负载为电机、电磁铁或继电器，测量关断尖峰并验证续流/TVS 余量。
5. MCU 复位、掉电、故障和看门狗场景下确认负载回到安全状态。
