# MSPM0G3507 官方 SysConfig 资料整理（中文）

> 整理日期：2026-07-24  
> 目标器件：MSPM0G3507（MSPM0G350x 系列）  
> 内容来源：Texas Instruments 官方 SysConfig 指南、数据手册、技术参考手册和 DriverLib API。  
> 使用方式：本文是配置导航和工程检查手册；具体引脚、电气限制、寄存器字段和 API 参数仍以随文下载的官方原文为准。

## 1. 已下载的官方资料

| 阅读顺序 | 资料 | 本地文件 | 当前快照 | 主要用途 |
| --- | --- | --- | --- | --- |
| 1 | MSPM0 SysConfig Guide | [本地 HTML](official_sources/mspm0-sysconfig-guide-1.31.html) | 文档 1.31.00.xx | 学习界面、模块、Clock Tree、PinMux、Event、代码生成 |
| 2 | MSPM0G350x Data Sheet | [本地 PDF](official_sources/mspm0g350x-datasheet-SLASEX6C.pdf) | SLASEX6C，Rev. C | 查器件能力、封装引脚、电气参数和外设限制 |
| 3 | MSPM0 G-Series 80-MHz TRM | [本地 PDF](official_sources/mspm0g-technical-reference-manual-SLAU846D.pdf) | SLAU846D，Rev. D | 查时钟、寄存器、状态机、事件、中断和 DMA 机制 |
| 4 | MSPM0G1X0X/G3X0X DriverLib API | [本地入口](official_sources/driverlib-2.11.00.07/index.html) | DriverLib 2.11.00.07 | 查生成代码和手写驱动使用的 `DL_*` API |

本地文件的来源 URL、大小和 SHA-256 位于 [官方源文件说明](official_sources/README.md)。

官方在线入口：

- [MSPM0 SysConfig Guide](https://software-dl.ti.com/msp430/esd/MSPM0-SDK/latest/docs/english/tools/sysconfig_guide/doc_guide/doc_guide-srcs/sysconfig_guide.html)
- [MSPM0G3507 产品页](https://www.ti.com/product/MSPM0G3507)
- [MSPM0G350x 数据手册](https://www.ti.com/lit/gpn/mspm0g3507)
- [MSPM0 G 系列技术参考手册](https://www.ti.com/lit/pdf/SLAU846)
- [MSPM0G1X0X/G3X0X DriverLib API](https://software-dl.ti.com/msp430/esd/MSPM0-SDK/latest/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/html/index.html)

## 2. 四份资料各解决什么问题

```text
我要实现什么功能
    -> SysConfig Guide：界面中在哪里配置、如何分配资源和生成代码
    -> Data Sheet：这个封装/引脚能否实现，电压、频率和时序是否允许
    -> TRM：外设内部如何工作，事件、状态、寄存器和中断如何配合
    -> DriverLib API：在 C 代码中调用哪个 DL_* 接口、参数代表什么
    -> 生成代码回读 + 编译 + 实物测量
```

不要只读其中一份：

- SysConfig 能解决资源分配问题，但不能替代硬件电气检查；
- 数据手册说明“能不能”，通常不展开完整寄存器流程；
- TRM 说明“硬件如何工作”，但不等于当前工程已经启用；
- DriverLib 提供硬件访问 API，但不负责应用协议、ISR 内容和跨模块时序。

## 3. 官方 SysConfig 指南要点

### 3.1 运行方式

官方指南说明 SysConfig 可以：

- 集成在 CCS 中使用；
- 手工集成到 IAR 或 Keil；
- 使用独立安装版本；
- 通过 `dev.ti.com` 云工具使用。

独立版可以配置和生成代码，但不能代替 IDE 构建、下载和运行示例。

### 3.2 开始配置前

1. 确认工程目标器件和封装与实物一致。
2. 确认工程使用的 SysConfig 版本。
3. 先盘点调试口、晶振、复位、启动、VREF 和已占用引脚。
4. 明确每个外设所需实例、速率、引脚、中断、事件与 DMA。
5. 对已有工程，先保存可回退版本，再进行图形化修改。

### 3.3 软件模块

SysConfig 的外设通常以 Software Module 形式添加。模块配置面板常包含：

- 外设功能参数；
- Clock Configuration；
- Event Configuration；
- PinMux - Peripheral and Pin Configuration；
- 中断、DMA 或其他模块特定配置。

添加模块只说明配置中存在该模块；应用是否真正使用，还要检查生成代码和应用调用路径。

### 3.4 Clock Tree

官方指南要求添加 `SYSCTL` 模块并启用 Clock Tree 后，才能通过图形时钟树生成对应配置。

检查重点：

- SYSOSC、LFOSC、HFXT、LFXT、PLL 等来源是否与硬件一致；
- CPU/MCLK 和外设时钟是否满足目标频率；
- UART、Timer、PWM、ADC 和软件延时是否仍基于正确的时钟；
- 图上出现某个节点不等于已经生成配置，必须确认它确实被启用；
- 修改时钟后要重新检查 Flash、电源策略和低功耗模式。

### 3.5 PinMux

默认的 `Any` 允许 SysConfig 自动选择可用实例和引脚。工程需要固定 PCB 接线时，应选择明确的外设和封装引脚。

必须核对：

- 端口/引脚与 PCB 原理图一致；
- 复用功能正确；
- 输入、输出、模拟和开漏属性正确；
- 上拉/下拉、驱动能力和初始电平满足外部电路；
- SWD、晶振、VREF、NRST、启动脚和其他外设没有冲突。

### 3.6 Event Configuration

MSPM0 Event Manager 可以把 Publisher 事件送到 Subscriber，使外设之间在不经过 CPU 的情况下触发动作。

官方示例流程是：

1. 在 Publisher 模块选择事件及 Event Channel ID；
2. 在 Subscriber 模块选择相同的 Channel ID；
3. 确认 SysConfig 显示的 Publisher/Subscriber 对应关系；
4. 回读生成代码并验证实际触发链。

例如 Timer 事件触发 ADC 时，还需检查 Timer 周期、ADC 采样时间、转换完成处理和 DMA/中断吞吐量。

### 3.7 Reserve Peripheral

Reserve Peripheral 用于告诉资源求解器某个外设或引脚已被其他代码、板级功能或后续设计占用。它是防冲突工具，不会自动初始化被保留资源。

### 3.8 Info、Warning 和 Error

- Error：通常必须解决，否则配置或生成无法成立；
- Warning：需要人工判断，不能因为能够生成就忽略；
- Info：提供依赖、计算结果或使用提示。

配置交付前应保留“每条警告为什么可以接受”的记录。

### 3.9 Code Generation

官方指南提供生成文件视图和代码差异视图，可比较参数修改前后的输出。生成结果可能包括：

- C 头文件和源文件；
- 器件/编译器选项；
- 链接命令文件；
- 启动文件引用；
- SDK 静态库选择信息。

如需手工维护某类 Project Configuration 文件，官方建议先在模块中关闭该文件的自动生成，再由工程自行维护；不要在保持自动生成的同时直接修改输出文件。

### 3.10 `SYSCONFIG_WEAK`

部分生成函数声明为 `SYSCONFIG_WEAK`。应用可以提供同名强符号覆盖弱定义，但必须满足以下条件：

- 明确知道统一初始化函数仍会调用该同名函数；
- 强定义的签名和初始化责任与生成版本兼容；
- 不直接修改生成文件；
- 记录覆盖原因，并在 SDK/SysConfig 更新后重新核对。

## 4. MSPM0G3507 数据手册摘要

以下为当前下载的 SLASEX6C 首页和器件比较信息的快速导航，不替代规格表：

| 类别 | MSPM0G3507/系列信息 | 配置意义 |
| --- | --- | --- |
| CPU | Arm Cortex-M0+，最高 80 MHz | 决定系统性能、时钟和实时预算 |
| 存储 | MSPM0G3507：128 KB Flash、32 KB SRAM | 检查链接布局、缓冲区和栈 |
| 工作范围 | 1.62 V 至 3.6 V；扩展温度 -40°C 至 125°C | 检查供电、电平和环境条件 |
| ADC | 两个同步 12 位 ADC，最高 4 Msps，最多 17 个外部通道（系列能力） | 结合具体封装、通道表和采样条件核对 |
| 模拟 | DAC、OPA、GPAMP、COMP、VREF、温度传感器 | 必须核对模拟引脚和参考配置 |
| 定时器 | 系列共七个定时器，最多 22 路 PWM；类型能力不同 | 先分配实例，再选通道和引脚 |
| 通信 | 4 UART、2 I²C、2 SPI、1 CAN/CAN-FD（系列能力） | 实例与可用引脚受器件/封装约束 |
| GPIO | 最多 60 个 GPIO（系列/封装相关） | 不能把“最多”当作当前封装实有数量 |
| 调试 | 两线 SWD | 调试引脚冲突需在 PinMux 阶段检查 |

数据手册 PDF 导航：

| PDF 页 | 章节 | 用途 |
| --- | --- | --- |
| 6 | Device Comparison | 确认 G3505/G3506/G3507 差异 |
| 7 | Pin Configuration and Functions | 查封装、引脚属性和信号定义 |
| 25 | Specifications | 查绝对最大值、推荐条件、电气和时序 |
| 52 | Detailed Description | 查器件级功能说明 |
| 76 | Applications, Implementation, and Layout | 查连接和布局注意事项 |
| 77 | Device and Documentation Support | 查订货、支持和文档信息 |

PDF 页码是文件页码；印刷页码可能不同。

## 5. 技术参考手册章节索引

当前 SLAU846D 共 2661 个 PDF 页面。与 SysConfig 最相关的章节如下：

| PDF 起始页 | TRM 章节 | 配置问题 |
| --- | --- | --- |
| 14 | 1 Architecture | 地址空间、总线、启动与系统结构 |
| 208 | 2 PMCU | 电源、Clock Module、复位和工作模式 |
| 521 | 5 DMA | 通道、触发、宽度、地址和传输模式 |
| 751 | 7 Events | Publisher/Subscriber 和事件路由 |
| 761 | 8 IOMUX | 引脚复用和引脚控制 |
| 772 | 9 GPIO | 方向、输入输出、中断和滤波 |
| 1127 | 18 ADC | 采样、触发、转换序列、结果和中断 |
| 1223 | 19 COMP | 比较器输入、参考、输出与事件 |
| 1265 | 20 DAC | DAC 数据、触发、输出和缓冲 |
| 1306 | 21 OPA | 运放配置和模拟连接 |
| 1328 | 22 GPAMP | 通用放大器配置 |
| 1333 | 23 VREF | 内部参考电压启动与就绪状态 |
| 1347 | 24 UART | UART 状态机、FIFO、中断和 DMA |
| 1427 | 25 I2C | 控制器/目标模式、时序和错误处理 |
| 1518 | 26 SPI | 时钟相位/极性、帧、FIFO 和 DMA |
| 1850 | 31 CAN-FD | MCAN/CAN-FD 配置和消息 RAM |
| 2203 | 34 Timers (TIMx) | 通用计数、捕获比较、PWM 和事件 |
| 2349 | 35 TIMB | TIMB 特有能力 |
| 2396 | 36 LFSS_B | 低频子系统 |
| 2522 | 37 RTC | RTC 日历、闹钟和中断 |
| 2605 | 38 IWDT | 独立看门狗 |
| 2608 | 39 WWDT | 窗口看门狗 |
| 2632 | 40 Debug | 调试系统 |

## 6. DriverLib API 导航

DriverLib 2.11.00.07 将寄存器访问封装为 `DL_*` API。官方说明明确指出：

- DriverLib 负责配置和控制外设；
- 它不是应用层协议或完整解决方案；
- 它提供中断控制 API，但 ISR 内容由应用编写；
- 模块之间的时钟、事件和依赖关系需要开发者协调。

| 功能 | 本地 API 页 | 代表性 API 类别 |
| --- | --- | --- |
| SYSCTL/Clock | [SYSCTL](official_sources/driverlib-2.11.00.07/group___s_y_s_c_t_l___m_s_p_m0_g1_x0_x___g3_x0_x.html) | 电源策略、MCLK 切换、PLL/时钟状态 |
| GPIO/PinMux | [GPIO](official_sources/driverlib-2.11.00.07/group___g_p_i_o.html) | 数字输入输出、复用、上下拉、引脚操作 |
| NVIC/Group IRQ | [Interrupt](official_sources/driverlib-2.11.00.07/group___i_n_t_e_r_r_u_p_t.html) | 分组状态、待处理中断、注册与清除 |
| UART | [UART](official_sources/driverlib-2.11.00.07/group___u_a_r_t.html) | 初始化、波特率、FIFO、中断和 DMA |
| I²C | [I2C](official_sources/driverlib-2.11.00.07/group___i2_c.html) | 控制器/目标传输、FIFO、状态和错误 |
| SPI | [SPI](official_sources/driverlib-2.11.00.07/group___s_p_i.html) | 模式、帧格式、FIFO、中断和 DMA |
| ADC12 | [ADC12](official_sources/driverlib-2.11.00.07/group___a_d_c12.html) | 采样模式、存储结果、触发、平均和事件 |
| DMA | [DMA](official_sources/driverlib-2.11.00.07/group___d_m_a.html) | 通道初始化、传输配置、宽度和优先级 |
| 通用定时器 | [TIMx](official_sources/driverlib-2.11.00.07/group___t_i_m_x.html) | 时钟、计数、捕获比较、PWM 和事件 |
| TIMA | [TIMA](official_sources/driverlib-2.11.00.07/group___t_i_m_a.html) | 高级定时器能力 |
| TIMG | [TIMG](official_sources/driverlib-2.11.00.07/group___t_i_m_g.html) | 通用定时器能力 |
| VREF | [VREF](official_sources/driverlib-2.11.00.07/group___v_r_e_f.html) | 参考电压配置、启动和就绪状态 |
| MCAN | [MCAN](official_sources/driverlib-2.11.00.07/group___m_c_a_n.html) | CAN/CAN-FD 初始化、中断和消息对象 |
| SysTick | [SysTick](official_sources/driverlib-2.11.00.07/group___s_y_s_t_i_c_k.html) | 内核节拍配置 |
| WWDT | [WWDT](official_sources/driverlib-2.11.00.07/group___w_w_d_t.html) | 窗口看门狗配置和喂狗 |

API 名称和参数会随 SDK 版本变化。项目代码必须使用项目实际 SDK 附带的 API 文档，而不是把本文列出的名称当作跨版本保证。

## 7. 从需求到配置的统一工作流

### 第一步：写清需求

记录接口、速率、引脚、电压、周期、精度、中断、DMA、缓冲和错误恢复要求。

### 第二步：用数据手册筛选资源

确认目标封装确实提供候选引脚和外设实例，并核对推荐工作条件、电气限制与时序上限。

### 第三步：用 TRM 理解硬件链路

确定时钟、复位、触发、事件、FIFO、状态标志、中断和 DMA 的完整顺序。

### 第四步：在 SysConfig 分配

按“Clock Tree -> Module -> PinMux -> Event/IRQ/DMA -> Conflict Review”顺序配置。

### 第五步：生成并回读

至少核对：

- `.syscfg` 中的设计意图；
- `ti_msp_dl_config.h` 中的实例、引脚、IOMUX、IRQ 和参数宏；
- `ti_msp_dl_config.c` 中的有效初始化值与顺序；
- 统一初始化入口是否在应用启动阶段执行；
- 应用是否使用当前生成标识符；
- 已生成但未引用的资源是否为遗留配置。

### 第六步：查 DriverLib 并集成应用

只在手写驱动需要的范围内使用 `DL_*` API，不要重复配置已经由 SysConfig 初始化的同一外设。ISR 保持短小，上层协议、滤波和控制逻辑放在适当的任务或主循环上下文。

### 第七步：验证

编译通过只证明语法、符号和链接满足当前工具链，不证明硬件时序正确。应测量：

- 时钟和 PWM 频率；
- UART/I²C/SPI 波形；
- ADC 输入、参考电压和采样率；
- 中断周期、延迟和执行时间；
- DMA 长度、边界和持续传输；
- 断线、NACK、溢出、超时和复位恢复。

## 8. 常用外设的资料交叉表

| 功能 | SysConfig 中先看 | 数据手册中再看 | TRM 中深入 | DriverLib 中查 |
| --- | --- | --- | --- | --- |
| 系统时钟 | SYSCTL + Clock Tree | Clock Specifications | PMCU/CKM | SYSCTL |
| GPIO | GPIO Module + PinMux | Pin Attributes、Digital IO | IOMUX、GPIO | GPIO |
| UART | UART Module + PinMux | UART Electrical/Timing | UART | UART/UART-Main |
| I²C | I2C Module + PinMux | I2C Timing | I2C | I2C |
| SPI | SPI Module + PinMux | SPI Timing | SPI | SPI |
| ADC | ADC12 + VREF + Event | ADC/VREF Specifications | ADC、VREF、Events | ADC12、VREF |
| PWM | Timer Module + PinMux | TIMx Timing | TIMx/TIMB | TIMx/TIMA/TIMG |
| DMA | DMA + Peripheral DMA | 器件能力 | DMA + 目标外设 | DMA + 目标外设 |
| CAN-FD | MCAN + PinMux | CAN 引脚和能力 | CAN-FD | MCAN |
| 低功耗 | SYSCTL/Clock Tree | Operating Modes/Current | PMCU、LFSS | SYSCTL |

## 9. 生成文件边界

建议把以下文件视为自动生成基线：

- `*.syscfg`：使用图形界面维护的配置输入；
- `ti_msp_dl_config.h`；
- `ti_msp_dl_config.c`；
- 文件头标明由 SysConfig 生成的链接、启动和编译选项文件。

项目规则：

1. 不为“快速修复”直接修改生成文件；
2. 需要修改配置时，由开发者在 SysConfig 中人工操作并重新生成；
3. 如需手工维护某类 Project Configuration 文件，先关闭对应自动生成项；
4. 使用弱函数覆盖时，强定义放在应用源码，并记录覆盖关系；
5. SDK 或 SysConfig 升级后重新回读生成代码和 API 文档。

## 10. 最终检查清单

- [ ] 器件和封装与 PCB 一致；
- [ ] SysConfig/SDK/DriverLib 版本已记录；
- [ ] 时钟源、频率和低功耗假设已核对；
- [ ] PinMux 与原理图一致，特殊引脚无冲突；
- [ ] 每个外设实例、通道、IRQ、事件和 DMA 有唯一所有者；
- [ ] Warning 已逐条解释，Error 已清零；
- [ ] 生成代码差异已审查；
- [ ] 应用调用了正确的统一初始化入口；
- [ ] ISR、DMA 和主循环共享数据有明确同步策略；
- [ ] 关键波形和模拟量已经实测；
- [ ] 编译、下载、运行和异常恢复结果已记录；
- [ ] 未把系列最大能力误写为当前封装的实际资源。

## 11. 版本与版权说明

- 本文整理的是 2026-07-24 下载快照；TI 的 `latest` 在线链接将随 SDK 更新。
- 本文为工程导航和中文摘要，不替代 TI 原始文档，也不复制完整正文。
- 官方 PDF、HTML、商标和版权归 Texas Instruments 所有；使用时遵守原文中的版权、免责声明和许可条款。
