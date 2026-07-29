# Feature Extraction: l520_encoder_motor

> **Extraction / Adaptation Date:** 2026-07-29
> **Source Project:** `empty_LP_MSPM0G3507_nortos_ticlang`  
> **Source Project Root:** `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang`  
> **Target Project:** `EightWayTrack`  
> **Target Project Root:** `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack`  
> **Source MCU / Framework:** TI MSPM0G3507（MSPM0 DriverLib / bare-metal no-RTOS / TI Arm Clang）  
> **Target Motor:** L 型 520 永磁有刷编码器减速电机，12 V，1:28，13 PPR，额定转速 300 ± 12 RPM，空载转速 370 ± 12 RPM
> **Document Status:** 已按 EightWayTrack 当前 `empty.syscfg` 和只读生成文件更新引脚/时钟；静态审查发现的集成问题尚未修复，未上板验证  
> **Feature Version:** v1.3
> **Extractor:** AI-assisted extraction

---

## 1. Feature Overview

### 1.1 Feature Name

`l520_encoder_motor`：L520 12 V 有刷减速电机的大电流 H 桥驱动、AB 霍尔编码器测速与双路速度闭环。

### 1.2 Feature Description

该特性以源工程已有的双路电机控制链为软件基线，并把硬件资源映射到 EightWayTrack 当前 SysConfig：

```text
两路有符号 PWM 命令
  -> 方向 GPIO + TIMA1 双通道 PWM
  -> 外部 H 桥
  -> L520 直流减速电机
  -> AB 霍尔编码器 GPIO 中断计数
  -> 每 10 ms 换算输出轴 RPM
  -> A/B 两套独立速度 PI
  -> 限幅后更新方向和 PWM
```

本适配的关键变化不是控制拓扑，而是以下硬件和参数边界：

1. L520 电机额定 12 V、额定电流 0.36 A、堵转电流 3.2 A，普通 TB6612 级功率桥不应直接承担该负载。
2. 减速比由源代码的 30:1 改为 28:1。
3. 定稿参数明确编码器为 13 PPR；按当前双相上升沿 2 倍频算法，名义输出轴分辨率为 `13*2*28=728 counts/rev`。
4. 目标驱动器必须提供足够的电流能力、3.3 V 逻辑兼容性和硬件过流/过温保护。
5. 现有 PI 参数、方向负号和停机方式属于原电机/原接线经验值，不能未经验证直接用于 L520。

### 1.3 Target Motor Evidence

下表来自用户在2026-07-29当前会话提供的定稿参数，以本表替代此前截图中的冲突参数。仓库内没有对应 PDF 数据手册、接线图或可持久加载的图片文件。

| Parameter | User-Provided Value | Confirmation State |
|---|---:|---|
| Motor model | L 型 520 电机 | 定稿参数图 |
| Rated voltage | 12 V | 定稿参数图 |
| Rated current | 0.36 A | 定稿参数图；额定负载工作点，不是空载电流或过流阈值 |
| Gear ratio | 1:28 | 定稿参数图 |
| Encoder resolution | 13 PPR | 用户补充确认 |
| No-load speed | 370 ± 12 RPM | 定稿参数图 |
| Rated torque | 1.02 kg·cm | 定稿参数图 |
| Rated speed | 300 ± 12 RPM | 定稿参数图 |
| Stall current | 3.2 A | 定稿参数图；必须用于驱动和电源选型 |
| Stall torque | 4.5 kg·cm | 定稿参数图 |
| Rated power | 4.1 W | 定稿参数图 |
| Weight | 0.17 kg | 定稿参数图 |

定稿表没有列出编码器输出类型、供电范围、连接器或线序。本文继续以现有代码所需的 AB 增量接口为适配前提，但这些电气信息在通电前仍需向供应商或通过实物确认。

### 1.4 Main Characteristics

- 保留两路独立速度闭环和 10 ms/100 Hz 控制节拍。
- 使用当前 EightWayTrack 的 TIMA1 CC0/CC1、32 MHz/3200 counts，形成 10 kHz PWM 基线。
- 支持两种功率接口：`IN1/IN2/PWM` 或 `DIR/PWM`。
- 编码器供电和输出电平确认兼容后，A/B 两相进入 MSPM0 GPIO 中断。
- 13 PPR、2倍频、1:28时，名义每输出轴一圈为728 counts。
- 推荐加入使能、故障、硬件电流限制、目标斜坡、堵转检测和 PI 复位。
- 源码的人机接口仍可用按键启停、LED 心跳和 UART RPM 输出，但它们不是电机驱动必需项。

### 1.5 Use Cases and Scope

适用于一台或两台 L520 电机的轮式底盘、执行机构或台架速度控制。单电机可以只保留 A 通道；双电机继续使用 A/B 两路独立闭环。

本文覆盖：

- MCU 侧引脚、PWM、编码器和 10 ms 调度；
- 功率驱动器最低选型条件和两种接口适配方法；
- 1:28减速箱和13 PPR编码器的728 CPR名义测速参数；
- 目标侧推荐的软件接口、状态机、安全策略和测试步骤。

本文不证明：

- 用户实际购买批次的编码器供电、输出类型、连接器和线序；
- “13 PPR”是否按每电机轴每相13脉冲定义，以及实测输出轴计数是否为728；
- 某一具体 H 桥模块在实际散热条件下的持续电流；
- 物理正方向、制动/滑行状态、闭环 PI 性能和堵转安全性。

---

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Purpose | Required/Optional |
|---|---:|---|---|
| PWM timer | 1 timer / 2 CC channels | TIMA1 CC0/CC1，A/B 两路调速 | Required；当前已配置 |
| Direction GPIO output | 4 | AIN1/AIN2/BIN1/BIN2 | Required；当前已配置 |
| Driver enable GPIO | 1 shared | PB18/STBY，上电保持功率级关闭 | Required for current profile；当前已配置 |
| Driver fault GPIO input | 1 or 2 | 过流/过温/欠压故障快速停机 | Recommended |
| Current-sense ADC | 1 or 2 | 运行电流、堵转趋势和诊断 | Optional but recommended |
| Encoder GPIO input | 2 per motor | AB 霍尔编码器 | Required for closed loop |
| GPIO interrupt | GROUP1 / GPIOA+GPIOB | A/B 编码器边沿计数；与 K1 共用 GROUP1 | Required；当前 ISR 尚未接入编码器处理 |
| Periodic timer | 1 | 10 ms 测速和闭环调度 | Required for closed loop |
| UART | 1 | 限速打印目标、RPM、PWM 和故障 | Optional |
| Key / LED | 2 GPIO | 启停与状态指示 | Optional |
| DMA | 0 | 当前控制链不需要 | - |

### 2.2 Power Driver Requirements

L520 电机的 3.2 A 堵转电流决定了功率级选型。每个电机通道至少应满足：

| Requirement | Minimum / Recommendation | Reason |
|---|---|---|
| Motor supply | 支持 12 V，建议留有电压裕量 | 电机额定 12 V |
| Logic input | 3.3 V compatible | MSPM0G3507 GPIO 电平 |
| Continuous current | 覆盖 0.36 A 额定工作点和实测连续负载电流，并留有热裕量 | 额定电流不是空载电流或绝对上限 |
| Peak current | 至少承受 3.2 A/channel 堵转瞬态并留有裕量 | 启动、换向和机械冲击 |
| Hardware current limiting | Required or strongly recommended | 10 ms 软件保护不够快 |
| Thermal / undervoltage protection | Recommended | 防止模块过热或电源异常 |
| Fault output | Recommended | 形成可诊断的 FAULT 状态 |
| Interface | `IN1/IN2/PWM` or `DIR/PWM` | 由底层 port 层适配 |

普通 TB6612 类模块通常不适合直接驱动 3.2 A 堵转的 L520。可选择 VNH5019 类 `IN1/IN2/PWM` 大电流驱动，或 MDD10A 类 `DIR/PWM` 双路模块；具体型号和额定值必须以所购模块数据手册及散热条件为准。

双电机电源按最坏堵转 6.4 A 评估，并在电源、线材、连接器和保护设计中保留瞬态裕量。若将驱动器限流设为低于 3.2 A，堵转扭矩也会相应降低。

新规格未提供启动电压和空载电流，不能据此推导固定启动占空比或空载电流上限。应在电流受限条件下从低占空比逐级增加，并记录每台电机的最小可靠启动占空比、空载电流和母线压降。

### 2.3 Pin Requirements

#### 2.3.1 EightWayTrack Current Pin Baseline

下表来自目标工程 `empty.syscfg`，并与 `Debug/syscfg/ti_msp_dl_config.h` 的现有宏交叉核对。生成文件时间早于 `.syscfg`，因此宏名和引脚一致只表示当前静态证据一致，不等于最新 `.syscfg` 已重新生成。

| Logical Signal | Current MSPM0 Pin | Generated Identifier | Current Function / State |
|---|---|---|---|
| PWMA | PB2 / TIMA1_CCP0 | `GPIO_TB6612_PWM_C0_*` | A 路 PWM，10 kHz |
| AIN1 | PA7 | `TB6612_DIR_AIN1_*` | A 路方向 1，初始低 |
| AIN2 | PA18 | `TB6612_DIR_AIN2_*` | A 路方向 2，初始低 |
| PWMB | PB3 / TIMA1_CCP1 | `GPIO_TB6612_PWM_C1_*` | B 路 PWM，10 kHz |
| BIN1 | PA24 | `TB6612_DIR_BIN1_*` | B 路方向 1，初始低 |
| BIN2 | PA27 | `TB6612_DIR_BIN2_*` | B 路方向 2，初始低 |
| STBY | PB18 | `TB6612_STBY_PIN_4_*` | 驱动总使能，初始低/禁用 |
| E1A | PB6 | `ENCODER_A_E1A_*` | A 编码器 A 相，上升沿，no pull |
| E1B | PB7 | `ENCODER_A_E1B_*` | A 编码器 B 相，上升沿，no pull |
| E2A | PA28 | `ENCODER_B_E2A_*` | B 编码器 A 相，上升沿，no pull |
| E2B | PA31 | `ENCODER_B_E2B_*` | B 编码器 B 相，上升沿，no pull |

#### 2.3.2 Driver Interface Profile A — `IN1/IN2/PWM`

该接口与源 `Set_PWM()` 最接近：

```text
PB2 -> driver A PWM
PA7 -> driver A IN1
PA18 -> driver A IN2
PB3 -> driver B PWM
PA24 -> driver B IN1
PA27 -> driver B IN2
PB18 -> driver STBY
```

这是当前实际配置。`PB18/STBY` 由生成初始化明确拉低，源码必须在 PWM 和方向进入安全状态后显式拉高才能驱动电机。若实际功率板另有 `EN`/`nFAULT`，仍需按数据手册增加硬件使能和故障链。

#### 2.3.3 Driver Interface Profile B — `DIR/PWM`

推荐把硬件差异封装在 MSPM0 port 层：

```text
PB2 -> driver A PWM
PA7 -> driver A DIR
PB3 -> driver B PWM
PA24 -> driver B DIR
```

该 Profile B 只是改用 `DIR/PWM` 驱动器时的候选重设计，不是当前 SysConfig。PA18/PA27 只有在用户通过 SysConfig 人工解除 AIN2/BIN2 后才可重新分配，不能直接修改生成文件。

#### 2.3.4 Encoder Electrical Interface

定稿参数表没有给出编码器供电范围和输出类型。只有在供应商确认编码器支持 3.3 V 后，才按以下方式接线：

```text
Encoder VCC -> MSPM0 3.3 V
Encoder GND -> system GND
Encoder A/B -> configured GPIO inputs
```

若输出为开漏，每相增加约 4.7–10 kΩ 上拉到 3.3 V；若为 3.3 V 推挽，可直接输入。若编码器只能以 5 V 供电，还必须先确认 A/B 输出高电平是否需要电平转换。当前 SysConfig 没有内部上下拉，不能让开漏信号悬空。

连接器型号和实际引脚顺序未出现在定稿参数表中，必须依据卖家线序图或万用表/示波器确认，不能按线色推断。

### 2.4 Clock and Timing Requirements

| Clock / Resource | Source Baseline | L520 Adaptation Decision |
|---|---|---|
| CPUCLK | 32 MHz | 当前生成宏 `CPUCLK_FREQ=32000000` |
| TIMA1 PWM clock | 32 MHz | 当前生成宏 `TB6612_PWM_INST_CLK_FREQ=32000000` |
| PWM period | 3200 counts | 当前 `empty.syscfg` 和生成初始化一致 |
| PWM frequency | 10 kHz | `32 MHz / 3200`；首轮上板保持 |
| TIMG0 clock | 1 MHz after prescaler | 32 MHz / (31+1) |
| TIMG0 load | 9999 | 10 ms / 100 Hz 周期 |

如果改成 20 kHz PWM，当前 32 MHz 时钟下周期应改为 1600，并同步修改所有 PWM 限幅和占空比计算；不得保留旧的 `3200` 量程后只改定时器周期。

### 2.5 Interrupt Requirements and Edge Rate

当前算法只检测 A、B 两相上升沿，即 2 倍频。

| Operating Point | Counts / Output Rev | Counts / 10 ms | Total Edge Rate per Motor |
|---|---:|---:|---:|
| 13 PPR ×2 ×28, rated 300 RPM | 728 | 36.4 | 3640 counts/s |
| 13 PPR ×2 ×28, no-load 370 RPM | 728 | 44.9 | 4489 counts/s |

若改成完整4倍频，370 RPM空载点的事件速率约为8979 counts/s。MSPM0G3507 通常具备处理该量级的性能，但必须以修正后的 ISR、明确的优先级和实测最坏延迟为准。

当前目标工程的静态状态不是“编码器中断已可用”：

- GPIOA 上的 K1、E2A、E2B 被合并为 `GPIO_MULTIPLE_GPIOA_INT_*`；GPIOB 上的 E1A/E1B 使用 `ENCODER_A_INT_*`，二者都进入 `GROUP1_IRQHandler()`。
- 新的 GPIOA 合并宏使 `bsp_port_key.c` 原先检查的 `KEY_K1_INT_IRQN/KEY_K1_INT_IIDX` 不再生成，现有 `#if defined(...)` 分支会静默跳过 K1 的 NVIC 使能和事件处理。
- `GROUP1_IRQHandler()` 当前只调用按键端口处理函数，没有读取/清除 `ENCODER_A` 或 `ENCODER_B` pending 位，也没有编码器计数实现。
- 编码器优先级在 `.syscfg` 中设为 0（最高）。在 ISR 完成前不应启用该 IRQ；完成后也应结合 Bluetooth、10 ms 控制和 SysTick 制定显式优先级，而不是直接沿用 0。

### 2.6 DMA Requirements

无 DMA 要求。

### 2.7 Electrical, Protection and Power Requirements

- MCU、编码器、驱动逻辑和 12 V 电源必须共地。
- 电机不能由 LaunchPad/核心板的 3.3 V 或 5 V 电源供电。
- 驱动板 VM 附近应按模块手册配置电解和陶瓷去耦；长电源线、机械换向和急停需考虑再生能量与浪涌。
- 每个电机支路建议增加保险丝、电子保险或驱动器硬件限流。
- 初期每次只测试一台电机，架空负载，使用限流电源。
- 软件 PWM 限幅不能替代硬件过流保护。
- 若有 EN/STBY，推荐上电默认关闭，完成 GPIO/PWM 安全初始化后再使能。
- 若有 nFAULT，推荐在故障 ISR 中立即关闭 EN/PWM，只把诊断处理交给后台状态机。

### 2.8 Estimated Resource Usage

当前历史 Debug map（2026-07-26，非本次重编译）记录：

- `motor.o`：756 B code、24 B RAM；
- `encoder.o`：442 B code、16 B RAM；
- 最小双路输出：2 个 PWM 通道和 2–4 个方向 GPIO；
- 双路闭环：再增加 4 个编码器输入、1 个 grouped GPIO IRQ 和 1 个 10 ms 周期定时器；
- 推荐状态机、故障、滤波和电流采样会增加少量 Flash/RAM，尚未实现和测量。

### 2.9 EightWayTrack SysConfig Static Review

本次只读检查结论如下。这里的“通过”仅表示配置和现有生成证据没有静态引脚冲突，不代表对应功能已经由应用代码驱动。

| Check | Result | Evidence / Required Action |
|---|---|---|
| Physical pin duplication | Pass | 电机 PWM、DIR、STBY、两组编码器与当前其他外设未重复占用；原 I2C2 的 PA28/PA31 已删除后才用于 ENCODER_B |
| PWM pinmux | Pass | PB2/PB3 -> TIMA1_CCP0/CCP1，生成宏一致 |
| PWM frequency | Pass | 32 MHz / 3200 = 10 kHz |
| PWM startup intent | Needs regeneration check | `.syscfg` 要求 `timerStartTimer=true`，现有生成 `.c` 仍为 `DL_TIMER_STOP` 且没有 `DL_TimerA_startCounter()`；生成文件时间也早于 `.syscfg` |
| Direction/STBY safe level | Pass for reset safety | AIN1/AIN2/BIN1/BIN2 和 PB18/STBY 均初始化为低；但当前普通源码没有拉高 STBY 或更新 PWM 的实现 |
| Encoder pin electrical mode | Conditional | 四路均为 input/rising-edge/no-pull/no-hysteresis；只适用于已确认的 3.3 V 推挽输出，开漏编码器必须外加上拉或人工调整配置 |
| GPIO GROUP1 integration | Fail | GPIOA 的 K1+ENCODER_B 生成合并宏，现有按键代码宏检查失效；GROUP1 ISR 也不处理两组编码器 |
| Encoder IRQ priority | Needs change | 当前优先级 0；完成 ISR 后应按全局中断预算设定，不建议直接占用最高优先级 |
| 10 ms TIMER_0 peripheral | Configured, not integrated | TIMG0 为 1 MHz、load 9999、ZERO interrupt、自动启动；工程中没有 `TIMG0_IRQHandler()`，也没有 NVIC enable |
| SysTick timebase | Conditional | SysConfig 先按 32 cycles = 1 us 启动但不使能中断；`bsp_port_time_init()` 会重配为 32000 cycles = 1 ms 并使能中断。所有毫秒超时使用前必须调用该初始化 |
| DMA | Pass | 直接 PWM/编码器方案不需要 DMA；旧 UART1/DMA 电机板配置已从 `.syscfg` 删除 |
| Direct motor feature code | Missing | 当前 `empty.c` 只执行 `SYSCFG_DL_init()` 后 `__WFI()`；仓库未找到 TB6612/L520 PWM、方向、STBY、编码器计数驱动 |
| Power-stage suitability | Fail if hardware is TB6612 | L520 定稿堵转电流为3.2 A，不能仅因 SysConfig 实例名为 `TB6612_*` 就认为功率级满足要求；必须按实际驱动板额定值和散热重新确认 |

因此，当前 `.syscfg` 的主要问题不是引脚冲突，而是生成产物可能落后于最新保存，以及中断/驱动源码未与新增资源对接。在这些项完成前不要接 12 V 电机电源进行闭环测试。

---

## 3. Code File List

### 3.1 Source File Structure

```text
empty_LP_MSPM0G3507_nortos_ticlang/
+-- Hardware/
|   +-- motor.h                 # 源有符号PWM、限幅和两路PI接口
|   +-- motor.c                 # GPIO/PWM硬件访问和源PI实现
|   +-- encoder.h               # 编码器计数/RPM接口
|   +-- encoder.c               # 双相GPIO ISR和源13×2×30公式
|   +-- key.c                   # Flag_Stop按键启停
|   +-- led.c                   # 心跳指示
|   +-- board.h                 # ABS和聚合include
+-- empty.c                     # 初始化和10 ms闭环调度
+-- empty.syscfg                # 只读SysConfig输入
+-- Debug/
|   +-- ti_msp_dl_config.h      # 只读生成标识符
|   +-- ti_msp_dl_config.c      # 只读生成初始化
+-- motor_drive_logic.md        # 当前代码的自底向上逻辑说明
+-- feature_extraction_tb6612_motor.md
```

### 3.2 Recommended Target Layer Mapping

| Source Logic | Target Responsibility | Suggested Target Path |
|---|---|---|
| DriverLib GPIO/PWM calls in `Set_PWM()` | MSPM0 port layer | `BSP/Port/MSPM0/bsp_port_l520_motor.c/.h` |
| L520 power-driver semantics | Device driver | `BSP/Drivers/L520Motor/l520_motor.c/.h` |
| `Velocity_A/B()` | Portable PI instances | `BSP/Portable/MotorSpeedControl/motor_speed_control.c/.h` |
| `encoder.c` GPIO access | MSPM0 encoder port | `BSP/Port/MSPM0/bsp_port_encoder.c/.h` |
| Quadrature decode and RPM conversion | Encoder driver | `BSP/Drivers/Encoder/encoder.c/.h` |
| 10 ms branch in `empty.c` | Application scheduler/state machine | Application control module |

迁移时不建议继续复制 `Velocity_A()`、`Velocity_B()` 两个函数。应使用两个控制器实例，共享同一套实现，并把 PWM 周期、极性、CPR、目标速度和限流值放入显式配置。

### 3.3 External Dependencies

源实现依赖：

```c
#include "ti_msp_dl_config.h"
#include "board.h"
```

实际使用的 DriverLib API 包括：

```c
DL_GPIO_setPins();
DL_GPIO_clearPins();
DL_GPIO_readPins();
DL_GPIO_getEnabledInterruptStatus();
DL_GPIO_clearInterruptStatus();
DL_Timer_setCaptureCompareValue();
DL_Timer_startCounter();
DL_Timer_getPendingInterrupt();
```

目标实现应以 `<stdint.h>`、`<stdbool.h>` 和小型 port 接口替代 `board.h` 的循环聚合 include。

### 3.4 Required Source-Asset Loading Manifest

以下文件在 2026-07-26 已验证可读。未在附录全文复制的实现必须由迁移方从这些路径加载。`empty.syscfg` 和 `Debug/ti_msp_dl_config.*` 仅可作为证据读取，禁止编辑、复制为目标配置或由自动化工具重新生成。

| File | Source-Relative Path | Verified Absolute Path | Purpose | Size / SHA-256 | Appendix Status |
|---|---|---|---|---|---|
| `motor.h` | `Hardware/motor.h` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.h` | Exact source interfaces | 289 B / `6D3361C25B4B55A1C009CAC2A1D8991B3B1F4AF3C59AF22956C5065778C2EE67` | Declarations embedded |
| `motor.c` | `Hardware/motor.c` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.c` | Direction/PWM and PI source | 3874 B / `8999A3177DC398E821AAB75994598B9F1A9CD25096F650353BDE02A416A52151` | Listed, not fully embedded |
| `encoder.h` | `Hardware/encoder.h` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.h` | Counter/RPM declarations | 219 B / `2D2957AB9F5F69AAEBFAF26756E762C0270EEF87D54DE7CED257C9F7075C249F` | Declarations embedded |
| `encoder.c` | `Hardware/encoder.c` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.c` | GPIO decode and source RPM formula | 2896 B / `FE485412D0ED935D804CF05D70C3C390945EB3FA976ABDCD5C22F21997E6FCCC` | Listed, not fully embedded |
| `board.h` | `Hardware/board.h` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\board.h` | `ABS`, `Flag_Stop`, include topology | 1744 B / `0C46F711FC6DB9EC3FA49A5D03772FD7E51C7C49CE9E2A4F8D60343BBEEC84F8` | Listed |
| `key.c` | `Hardware/key.c` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\key.c` | Source start/stop behavior | 2683 B / `D8C256E1A7F40449D54EB51476F27176992C0C0DDB700DCE24DB736A4FAE12F1` | Listed |
| `empty.c` | `empty.c` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\empty.c` | Exact initialization and 10 ms chain | 3197 B / `08AF9954B214793800EC06B6AD4105D191DF1ECB20A99BEDC2783163141A2E8C` | Core shown as pseudocode |
| `empty.syscfg` | `empty.syscfg` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\empty.syscfg` | Read-only pin/timer intent | 5859 B / `6FBF0BB4C52EC4F4936B7E368CB9F3F3D31B36A1E1763F389EBB6579EC6B3544` | Evidence only |
| generated header | `Debug/ti_msp_dl_config.h` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Debug\ti_msp_dl_config.h` | Exact generated identifiers | 9953 B / `3338E59394133F89230705D2A758F516ECBA9CE510B31C0E650EE2F269D98AE1` | Evidence only |
| generated source | `Debug/ti_msp_dl_config.c` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\Debug\ti_msp_dl_config.c` | Exact generated initialization | 11954 B / `9A7352D6EBFE75428A1730466BA2802CA5D4A11F0CF1A94A638F90F8E19D6AC9` | Evidence only |
| logic document | `motor_drive_logic.md` | `C:\Users\Lenovo\workspace_ccstheia\empty_LP_MSPM0G3507_nortos_ticlang\motor_drive_logic.md` | Source chain explanation | 20559 B / `651C5AFB6DE4CB4D84CEDA365E18BEBB8208448F1FB18605A5D67542DC2373D5` | Related evidence |

没有固件 blob 或二进制算法资源。用户参数截图未保存为仓库文件；关键数值已完整转录到 1.3，但 powered migration 仍需正式接线图或实物核对。

### 3.5 Target Configuration Evidence Manifest

以下 EightWayTrack 文件在 2026-07-27 只读检查时可直接加载。`.syscfg` 和生成文件只用于证据核对，禁止由提取流程修改或重新生成。

| File | Target-Relative Path | Verified Absolute Path | Purpose | Size / SHA-256 |
|---|---|---|---|---|
| target SysConfig | `empty.syscfg` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\empty.syscfg` | 当前引脚、PWM、编码器、TIMG0 配置意图 | 15228 B / `D4CB424411A633A6ED52EA9E99BD27F1F6ABF987E12382C59908705E1F72AA48` |
| generated header | `Debug/syscfg/ti_msp_dl_config.h` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\Debug\syscfg\ti_msp_dl_config.h` | 当前可见生成宏 | 19056 B / `A49E5E208D6560BE8E2B8F4D487E6FB3D4F05F5F7FD6C391C373ACB46FA4F531` |
| generated source | `Debug/syscfg/ti_msp_dl_config.c` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\Debug\syscfg\ti_msp_dl_config.c` | 当前可见初始化及安全电平 | 22780 B / `234087EC7FF4D506E2D1C3E04DE19D1261592E08270DB087B69DD139A8FFD80C` |
| IRQ dispatcher | `BSP/Port/MSPM0/bsp_irq_mspm0.c` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\BSP\Port\MSPM0\bsp_irq_mspm0.c` | GROUP1/UART/SysTick ISR 集中入口 | 4237 B / `1017736BC774B34475A1EC8F7CBCC9D9F71190A00BB6CB2C7F522C651FE7827B` |
| key GPIO port | `BSP/Port/MSPM0/bsp_port_key.c` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\BSP\Port\MSPM0\bsp_port_key.c` | 证明 GPIOA 合并宏与现有 K1 处理不兼容 | 2864 B / `DF8C3BA3EFDA384E4766FAE13EB73FCFB50C521751F56344628C886994DD82F0` |
| target entry point | `empty.c` | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\empty.c` | 证明当前只初始化并休眠，未集成电机闭环 | 111 B / `B9DF7F5A1AA551AA4F686E0B816CB7C37775CCB5257ADD999C52C2AEF2D4C367` |

---

## 4. Interface Function Documentation

### 4.1 Exact Source Interfaces

来自 `Hardware/motor.h` 和 `Hardware/encoder.h`：

```c
int Velocity_A(int TargetVelocity, int CurrentVelocity);
int Velocity_B(int TargetVelocity, int CurrentVelocity);
void Set_PWM(int pwma,int pwmb);
int limit_PWM(int value,int low,int high);

extern int Get_Encoder_countA,Get_Encoder_countB;
float Calculate_Motor_RPM(int encoder_count, int sample_time_ms);
```

这些接口描述当前源代码，不是推荐的新接口。尤其 `Velocity_A/B()` 没有 reset，`Set_PWM()` 没有内部限幅，`Calculate_Motor_RPM()` 把 13、2、30 写死在函数中。

### 4.2 Recommended L520 Driver Interface

```c
typedef enum {
    L520_MOTOR_A = 0,
    L520_MOTOR_B = 1
} L520_MotorId;

typedef enum {
    L520_MOTOR_STOP = 0,
    L520_MOTOR_STARTING,
    L520_MOTOR_RUNNING,
    L520_MOTOR_FAULT
} L520_MotorState;

typedef struct {
    uint16_t pwm_period_counts;
    uint16_t pwm_run_limit_counts;
    int8_t motor_polarity;
    int8_t encoder_polarity;
} L520_MotorConfig;

void L520_Motor_Init(void);
void L520_Motor_Enable(L520_MotorId id, bool enable);
void L520_Motor_SetSignedPwm(L520_MotorId id, int32_t pwm_counts);
void L520_Motor_Stop(L520_MotorId id);
bool L520_Motor_FaultActive(L520_MotorId id);
```

`L520_Motor_SetSignedPwm()` 应在最低公开层完成：

- 饱和到 `[-pwm_run_limit, +pwm_run_limit]`；
- 安全处理 `INT32_MIN`；
- 根据驱动器类型映射 `IN1/IN2/PWM` 或 `DIR/PWM`；
- 在符号变化时执行归零/斜坡策略；
- 在 fault 或 disabled 状态下拒绝非零输出。

### 4.3 Recommended Encoder Interface

```c
typedef struct {
    uint32_t counts_per_output_rev;
    uint16_t sample_period_ms;
    int8_t polarity;
} EncoderSpeedConfig;

void Encoder_Init(void);
void Encoder_Reset(L520_MotorId id);
int32_t Encoder_SnapshotAndClear(L520_MotorId id);
float Encoder_CountsToRpm(int32_t counts,
                          uint32_t counts_per_output_rev,
                          uint16_t sample_period_ms);
```

根据定稿参数，`counts_per_output_rev` 的名义值为728。仍应通过输出轴整圈计数确认供应商“13 PPR”的定义和实际解码倍频。

### 4.4 Recommended Controller Interface

```c
typedef struct {
    float kp;
    float ki_per_second;
    float integral;
    float previous_error;
    float output_limit;
} MotorSpeedPI;

void MotorSpeedPI_Init(MotorSpeedPI *pi,
                       float kp,
                       float ki_per_second,
                       float output_limit);
void MotorSpeedPI_Reset(MotorSpeedPI *pi);
float MotorSpeedPI_Update(MotorSpeedPI *pi,
                          float target_rpm,
                          float measured_rpm,
                          float dt_seconds);
```

A/B 两路分别持有一个 `MotorSpeedPI` 实例。停止、故障、方向模式变化和重新启动前必须 reset。

### 4.5 Global State and Ownership

| State | Producer | Consumer | Required Type / Rule |
|---|---|---|---|
| raw encoder counts A/B | GPIO ISR | 10 ms controller | `volatile int32_t` + atomic snapshot/reset |
| measured RPM A/B | 10 ms controller | PI, telemetry, fault logic | `float`; main-loop共享时明确同步 |
| target RPM A/B | command/state machine | target ramp | 有上限和命令超时 |
| ramped target RPM | ramp generator | PI | 每 10 ms 更新 |
| signed PWM A/B | PI + limit | motor port | `int32_t`, lowest-layer clamp |
| PI instances | controller task | next 10 ms tick | stop/fault resets |
| driver fault | fault ISR/port | state machine | `volatile bool` or event flag |
| motor state | state machine | command/output/telemetry | STOP/STARTING/RUNNING/FAULT |

---

## 5. Implementation Details

### 5.1 Initialization and End-to-End Data Flow

以下是目标实现应达到的流程，不是 EightWayTrack 当前已实现状态。当前 `empty.c` 只调用 `SYSCFG_DL_init()` 后进入 `__WFI()`；STBY 保持低，编码器和 10 ms 控制 ISR 均未接入。

```text
Human-generated SysConfig initialization
  -> direction/PWM/encoder/timer GPIO reach safe state
  -> PWM compare = 0
  -> driver EN remains disabled

L520_Motor_Init()
  -> clear signed PWM
  -> clear encoder counts
  -> reset A/B PI state
  -> clear software fault latch
  -> enable encoder and 10 ms IRQ

Start command
  -> enable H bridge
  -> target ramp from 0 RPM

Encoder edge
  -> quadrature decode
  -> increment/decrement volatile counter

Every 10 ms
  -> compare actual pending ID with ZERO
  -> atomic snapshot and clear both counters
  -> convert counts to output RPM
  -> filter/validate feedback
  -> update fault/state machine
  -> ramp target
  -> update A/B PI
  -> saturate signed PWM
  -> write driver direction/PWM
```

### 5.2 Power Driver Mapping

#### Profile A: `IN1/IN2/PWM`

推荐把正负命令和电气方向的关系配置化。以下只复现源逻辑，不代表物理正转：

| Signed Command | IN1 | IN2 | PWM Compare |
|---|---:|---:|---:|
| `> 0` | 0 | 1 | magnitude |
| `< 0` | 1 | 0 | magnitude |
| `= 0` | driver-specific safe state | driver-specific safe state | 0 |

与源代码不同，目标 `=0` 分支不应自动沿用负方向组合；应根据驱动器真值表明确选择 coast、brake 或 disable。

#### Profile B: `DIR/PWM`

```c
if (signed_pwm > 0) {
    port_set_dir(id, configured_positive_level);
    port_set_pwm(id, magnitude);
} else if (signed_pwm < 0) {
    port_set_dir(id, !configured_positive_level);
    port_set_pwm(id, magnitude);
} else {
    port_set_pwm(id, 0);
}
```

硬换向必须先把 PWM 拉到 0，等待电流衰减或通过斜坡跨过 0，再翻转 DIR。

### 5.3 Encoder Decode and RPM Formula

推荐使用直接的输出轴 counts-per-revolution：

```c
float Encoder_CountsToRpm(int32_t counts,
                          uint32_t counts_per_output_rev,
                          uint16_t sample_ms)
{
    if ((counts_per_output_rev == 0U) || (sample_ms == 0U)) {
        return 0.0f;
    }
    return ((float) counts * 60000.0f) /
           ((float) counts_per_output_rev * (float) sample_ms);
}
```

2 倍频名义值：

```text
13 PPR: 13 * 2 * 28 = 728 counts/output-rev
```

10 ms 下的速度量化：

| Output CPR | RPM per Count | Counts at 60 RPM | Counts at Rated 300 RPM | Counts at No-Load 370 RPM |
|---|---:|---:|---:|---:|
| 728 | 8.2418 RPM | 7.28 | 36.4 | 44.9 |

当前源代码按 `13*2*30=780` CPR 计算。如果直接驱动新电机却不改常数，控制器显示60 RPM时，实际速度约为：

```text
60 * 780 / 728 = 64.29 RPM  (实际728 CPR)
```

### 5.4 Encoder Calibration Procedure

在闭环前完成：

1. 禁止 PI，使用低占空比开环或手动转轴。
2. 不在 10 ms ISR 中清零累计计数，启用独立校准计数器。
3. 在输出轴做标记，沿一个方向准确旋转 10 圈。
4. 记录有符号总计数，计算 `abs(total_counts)/10`。
5. 结果应接近728；若接近1456，说明实际使用4倍频；若均不接近，确认“13 PPR”定义、齿轮比或漏计。
6. 反向旋转重复一次，验证绝对值一致、符号相反。
7. 把实测值写入普通源码配置，而不是生成文件。

### 5.5 Speed Controller

源控制器的实际式子是：

```text
u[k] = u[k-1] + Velcity_Ki*(e[k]-e[k-1]) + Velcity_Kp*e[k]
```

变量名与标准增量式 PI 作用位置相反，而且 float 结果存回 int。L520 适配建议改为明确的 PI：

```text
e = target_rpm - measured_rpm
integral += Ki_per_second * dt * e
u = Kp * e + integral
u = clamp(u, -output_limit, output_limit)
```

饱和时应冻结或反算积分，避免持续 windup。首轮台架可从 `Kp=5–10 PWM-count/RPM`、`Ki=10–50 PWM-count/(RPM·s)` 的保守范围起步，但这只是起调范围，不是交付参数。流程是先 `Ki=0` 调 Kp，再缓慢增加 Ki，并记录电流、上升时间、超调和稳态误差。

### 5.6 Target Ramp and State Machine

```text
              start
STOP ----------------------> STARTING
 ^                              |
 | stop                         | ramp reaches target
 |                              v
 +---------------------------- RUNNING
                                  |
                                  | overcurrent / nFAULT /
                                  | stall / encoder invalid
                                  v
                                FAULT
                                  |
                                  | explicit clear with command=0
                                  v
                                STOP
```

推荐行为：

- STOP：PWM=0、EN关闭、PI reset。
- STARTING：EN打开，目标按约100 RPM/s从0上升；若低速目标无法克服静摩擦，可加入受限且有超时的启动boost，但新规格没有启动电压，幅值和持续时间必须从低占空比限流实测。
- RUNNING：100 Hz闭环；连续负载目标初期不超过额定300 RPM，370 RPM只作为空载上限验证。
- FAULT：立即 PWM=0、EN关闭、锁存原因，禁止自动重启。

### 5.7 Stall and Feedback Protection

软件初始判据可从以下范围开始，必须通过台架调整：

```text
abs(target) > 30 RPM
AND abs(pwm) > 50% full scale
AND abs(measured_rpm) < 5 RPM
持续 300 ms
=> stall_or_encoder_fault
```

硬件电流限制必须比软件更快。若驱动器提供 current sense，可同时根据实测安全电流建立过流阈值；定稿给出的0.36 A是额定工作点电流，3.2 A是堵转电流，二者都不能直接当作软件过流阈值。

### 5.8 10 ms Scheduling Pattern

```c
on_control_tick_10ms:
    if pending_id != TIMER_ZERO:
        return

    count_a, count_b = encoder_atomic_snapshot_and_clear()
    rpm_a = counts_to_rpm(count_a * encoder_polarity_a)
    rpm_b = counts_to_rpm(count_b * encoder_polarity_b)

    update_driver_faults()
    update_stall_detection()
    update_motor_state_machine()

    if state is STARTING or RUNNING:
        target_a = slew_limit(command_a)
        target_b = slew_limit(command_b)
        pwm_a = pi_update(target_a, rpm_a, 0.010)
        pwm_b = pi_update(target_b, rpm_b, 0.010)
        motor_set_signed_pwm(A, pwm_a * motor_polarity_a)
        motor_set_signed_pwm(B, pwm_b * motor_polarity_b)
    else:
        motor_stop(A)
        motor_stop(B)
```

---

## 6. Configuration Parameter Table

### 6.1 Motor and Power Parameters

| Parameter | Proposed Symbol | Value / Candidate | Unit | Ownership / Consequence |
|---|---|---:|---|---|
| rated voltage | `L520_RATED_VOLTAGE_V` | 12 | V | 定稿值 |
| rated current | `L520_RATED_CURRENT_A` | 0.36 | A | 额定工作点，不是空载电流或软件过流阈值 |
| stall current | `L520_STALL_CURRENT_A` | 3.2 | A | driver, supply and protection sizing |
| no-load speed | `L520_NO_LOAD_SPEED_RPM` | 370 ± 12 | RPM | 仅空载测试点；范围 358-382 RPM |
| rated speed | `L520_RATED_SPEED_RPM` | 300 ± 12 | RPM | 连续负载闭环的主要设计点；范围 288-312 RPM |
| rated torque | `L520_RATED_TORQUE_KGCM` | 1.02 | kg·cm | 定稿值 |
| stall torque | `L520_STALL_TORQUE_KGCM` | 4.5 | kg·cm | 定稿值；禁止长时间堵转验证 |
| rated power | `L520_RATED_POWER_W` | 4.1 | W | 定稿值 |
| mass | `L520_MASS_KG` | 0.17 | kg | 定稿值 |
| gear ratio | `L520_GEAR_RATIO` | 28 | motor:output | 定稿值 |
| driver run current limit | hardware-specific | pending measurement | A | 结合驱动器、散热和实测负载设定 |
| dual-motor supply transient | system design | at least 6.4, margin recommended | A | two 3.2 A stalls |

### 6.2 Encoder Parameters

| Parameter | Proposed Symbol | Value | State / Consequence |
|---|---|---:|---|
| encoder supply | hardware | pending | 定稿未给出；接线前确认，若支持则优先3.3 V |
| decode multiplier | `L520_ENCODER_DECODE_X` | 2 | matches current rising-edge-on-both-phases ISR |
| encoder PPR | `L520_ENCODER_PPR` | 13 | 用户补充确认 |
| output CPR | `L520_ENCODER_OUTPUT_CPR` | 728 | `13*2*28`；仍需整圈实测确认语义 |
| sample period | `L520_CONTROL_PERIOD_MS` | 10 ms | must match scheduler |
| encoder polarity A/B | config | +1 or -1 | determine per installation |

### 6.3 PWM and Control Parameters

| Parameter | Source | L520 Initial Value | Adjustable Range / Note |
|---|---:|---:|---|
| PWM frequency | 10 kHz | 10 kHz | confirm driver; 20 kHz requires full rescale |
| target TIMA1 clock | 80 MHz | 32 MHz | current EightWayTrack generated fact |
| PWM period | 8000 | 3200 counts | current EightWayTrack `.syscfg` and generated fact |
| source PI limit | ±7000 | replace | source-specific |
| initial run limit | - | ±2560 counts | 80% initial ceiling after open-loop validation |
| bring-up limit | - | ±160/±320/±640 | 5%/10%/20% staged tests |
| startup boost | none | pending measurement | 新规格没有启动电压；从低占空比限流实测，不可长期保持 |
| target speed | 60 RPM | begin30–60 RPM | 低于额定300 RPM |
| continuous target limit | - | 300 RPM initially | 按额定转速限制；负载验证后再决定 |
| no-load test ceiling | - | 370 ± 12 RPM | 只用于空载转速核对 |
| target slew rate | none | about 100 RPM/s | tune to mechanical system |
| Kp | source 2.6 in mismatched formula | 5–10 starting range | retune |
| Ki | source 1.3 in mismatched formula | 10–50 per second starting range | with `dt=0.01`, retune |

### 6.4 Performance Expectations

| Metric | Derived / Required Value | Verification State |
|---|---:|---|
| PWM update rate | 10 kHz carrier | static config only |
| speed-loop rate | 100 Hz | source/config verified, not scope-measured in this turn |
| raw speed resolution, 728 CPR | 8.242 RPM/count at 10 ms | derived |
| rated-point 2x edge rate | 3.640 kcounts/s per motor | derived at 300 RPM |
| max no-load 2x edge rate | 4.489 kcounts/s per motor | derived at 370 RPM |
| settling time / overshoot | pending | requires PI tuning logs |
| safe continuous torque/current | pending | requires load, driver and thermal tests |

若 60 RPM 附近原始测速抖动过大，可使用 3–5 个样本的一阶低通或滑动窗口，但加入滤波后必须重新评估闭环相位延迟和 PI 参数。

---

## 7. Integration Steps

### 7.1 Decisions Required Before Code Migration

1. 确定是一台还是两台 L520。
2. 确定功率驱动板型号和接口：`IN1/IN2/PWM` 或 `DIR/PWM`。
3. 获取实际连接器型号和精确线序。
4. 确认编码器供电范围、输出类型以及是否需要上拉或电平转换。
5. 通过10圈法确认名义728 CPR，并识别是否实际采用4倍频或其他定义。
6. 确定安全停机是 coast、brake 还是 EN=0。
7. 确定允许的硬件电流限制和机械最大目标速度。

### 7.2 Manual SysConfig Change Request

所有 `.syscfg` 和 SysConfig 生成文件保持只读。当前物理引脚分配可以保留，但在接电机前需要用户在 IDE 中人工确认/处理以下现有配置：

1. 重新打开 `empty.syscfg`，确认 `TB6612_PWM` 的 Start Timer 和两路初始 duty 均为预期安全值；人工生成后确认 `.c` 中出现与 Start Timer 选择一致的 `DL_TimerA_startCounter()` 或等效生成结果。
2. 将 ENCODER_A/ENCODER_B 的 GROUP1 优先级纳入全局规划；不建议继续使用 0。GPIOA/GPIOB 共用 GROUP1 向量，因此两端口必须采用一致且可接受的优先级。
3. 根据编码器输出类型确认四路输入的电阻设置。3.3 V 推挽可保持 no pull；开漏必须使用可靠的 3.3 V 上拉，不能悬空。
4. 保持 TIMG0 的 1 MHz、10 ms、ZERO interrupt 配置；其 NVIC enable 和 ISR 在普通源码中实现，不能只靠 SysConfig 实例存在。
5. 人工重新生成后，只读比对 `ti_msp_dl_config.h/.c` 的宏、时钟、初始电平和时间戳，再开始普通源码集成。

若增加推荐的 nFAULT/ADC 或改用非 TB6612 大电流驱动器，则继续由用户在 IDE 中人工完成：

```text
Manual SysConfig Change Request
- Feature: L520 high-current motor driver enable, fault and optional current sense
- Peripheral instance:
  - 1 or 2 GPIO outputs for MOTOR_EN
  - 1 or 2 GPIO inputs for MOTOR_nFAULT
  - 1 or 2 ADC channels for current sense, optional
- Clock source and target frequency:
  - retain TIMA1 PWM at 10 kHz initially
  - retain TIMG0 periodic control at 10 ms
- Pin mux and package pins:
  - select from actual PCB-routed unused pins
  - do not reuse current motor pins PB2/PB3, PA7/PA18/PA24/PA27, PB18, PB6/PB7, PA28/PA31
- GPIO electrical configuration:
  - MOTOR_EN output, startup low
  - MOTOR_nFAULT input with pull matching driver, active-edge interrupt
- Interrupt source and priority:
  - nFAULT should preempt or immediately inhibit motor output
  - explicit encoder/control/fault priority plan required
- DMA: none
- Conflicts: verify debug, oscillator, reset, boot and existing peripherals
- Expected generated identifiers:
  - MOTOR_EN port/pin
  - MOTOR_FAULT port/pin/IRQ/IIDX
  - MOTOR_CURRENT ADC instance/channel if used
- Confirmation state: pending manual generation and readback
```

完成后必须重新读取人工生成的 `ti_msp_dl_config.h/.c`，以实际标识符实现 port 层；不能预先发明引脚或宏名。

### 7.3 Hardware Wiring Sequence

1. 电机先不接驱动输出，核对 12 V 极性、共地、逻辑电压和 EN 默认状态。
2. 先确认编码器额定供电；若支持 3.3 V则优先使用3.3 V，并测量 A/B 静态高电平不超过 MCU 允许范围。
3. 核对电机两根功率线和编码器信号线，记录连接器每个 pin 的定义。
4. 驱动板 VM 使用独立 12 V 电源，MCU 只提供逻辑信号。
5. 接入保险/限流和驱动器附近的去耦。
6. 第一次只连接一台电机并架空输出轴。

### 7.4 Suggested Initialization Order

```c
int main(void)
{
    SYSCFG_DL_init();       /* Human-generated configuration only. */
    bsp_port_time_init();   /* Reconfigure SysTick to the project's 1 ms timebase. */

    L520_Motor_Init();      /* PWM=0, EN=off, state=STOP. */
    Encoder_Init();
    MotorSpeedPI_Init(&pi_a, kp, ki, pwm_limit);
    MotorSpeedPI_Init(&pi_b, kp, ki, pwm_limit);

    clear_and_enable_encoder_irqs();
    clear_and_enable_control_timer_irq();

    for (;;) {
        process_commands_and_telemetry();
        process_latched_faults();
    }
}
```

PWM 是否由 SysConfig 自动启动必须以重新生成后的 `.c` 为准；当前 `.syscfg` 与现有生成 `.c` 在这一点上不一致。STBY 在方向和 compare 进入安全状态之前必须保持低。

### 7.5 Source Changes Required

普通源码改造清单：

1. 新增 TB6612/L520 port 层，绑定 `TB6612_DIR_*`、`TB6612_STBY_*`、`TB6612_PWM_INST` 和两个 CC index；当前仓库没有该实现。
2. 重写 GROUP1 dispatcher：按 group IIDX 分发 GPIOA/GPIOB，再分别读取并清除 K1、ENCODER_A、ENCODER_B 的 enabled status；不要依赖已经消失的 `KEY_K1_INT_*` 独占宏。
3. 新增 `TIMG0_IRQHandler()`，先读取一次 pending ID、仅在 ZERO 时执行 10 ms 控制，并清除/消费正确事件；初始化时再显式清 pending 和 enable NVIC。
4. 根据实际驱动器实现 Profile A 或 Profile B；若实物确为 TB6612，不得用其直接承受 L520 的3.2 A堵转边界。
5. 把源工程 `13/2/30` 对应的780 CPR替换为名义 `counts_per_output_rev=728`，并通过整圈实测确认。
6. 独立处理每个 encoder pending bit，避免 `if ... else if` 漏边沿；ISR 共享计数使用 `volatile` 和 atomic snapshot/reset。
7. 将两份静态 PI 改成两个可 reset 实例，按 3200 counts 量程重新调参。
8. 在 stop/start/fault/reversal 时清理 PI 状态。
9. 增加状态机、目标斜坡、stall/encoder fault 和 driver nFAULT。
10. 降低 UART 输出频率，记录 target/RPM/PWM/current/fault 用于调参。

### 7.6 Minimum-Change Variant

如果目标是先复现源逻辑且暂不重构：

- 选择支持 `IN1/IN2/PWM` 的大电流驱动；
- 保持现有引脚、10 kHz PWM 和 10 ms控制周期；
- `GEAR_RATIO` 改为28；
- 编码器使用定稿值13 PPR、`GEAR_RATIO` 使用28，并通过输出轴整圈计数验证728 CPR；
- PI 初期只允许低占空比，不能直接沿用旧增益；
- 至少补上低层限幅、PI reset、pending判断、编码器漏边沿和堵转停机。

该变体可以快速上板，但不应作为最终安全版本。

---

## 8. Testing and Verification

### 8.1 Extraction-Time Verification

| Check | Result |
|---|---|
| Source/config files readable | Pass; absolute paths, sizes and hashes recorded in 3.4 |
| Source motor/encoder call chain traced | Pass |
| Target pin allocation checked read-only | Pass; no duplicate motor pin assignment found |
| Target generated identifiers checked read-only | Partial pass; pin/clock macros match, but generated files predate `.syscfg` |
| PWM auto-start consistency | Fail static check; `.syscfg` says start, generated `.c` remains stopped |
| GPIO GROUP1/K1/encoder integration | Fail; generated grouped macros and current ISR/port code do not match |
| TIMG0 control-loop integration | Fail; peripheral configured, ISR and NVIC enable absent |
| L520 parameters transcribed | Pass; user screenshots, not a local datasheet |
| Final encoder resolution | Pass; user confirmed13 PPR |
| Nominal output CPR | 728 derived; hardware verification pending |
| High-current driver selected | No; requirements defined only |
| Code adapted for L520 | Not performed; target currently has configuration resources only |
| Build after adaptation | Not run; extraction workflow must not invoke SysConfig regeneration |
| Hardware waveform/current/tachometer tests | Not performed |

### 8.2 Power-Off and Logic-Only Tests

**Test 1 — Wiring audit**

- Verify actual connector pinout against seller documentation and continuity.
- Confirm encoder supply rating; if powered at 3.3 V, verify A/B levels, otherwise provide verified level compatibility/conversion.
- Verify MCU/encoder/driver/power supply common ground.
- Verify motor power cannot back-feed MCU rails.

**Test 2 — Driver safe startup**

- Motor power disconnected.
- Reset MCU repeatedly.
- Expected: EN remains disabled or PWM remains zero until initialization completes.
- Inject nFAULT if available; expected immediate EN/PWM shutdown.

**Test 3 — PWM and direction**

Apply one channel at a time:

```text
0%, +5%, +10%, +20%, 0%, -5%, -10%, -20%, 0%
```

Expected: approximately 10 kHz carrier, correct compare ratio, no unexpected pulse during sign change, inactive motor channel unchanged.

### 8.3 Low-Energy Open-Loop Tests

1. 架空电机，只接一台。
2. 12 V限流电源先用5–20%命令验证PWM和方向；新规格没有启动电压，是否起转以实测为准。
3. 记录启动电流、空载电流、方向和停止行为。
4. 在电流受限条件下逐级提高占空比，测出最小可靠启动占空比；调整限流前先确认驱动和接线正确，不得直接允许3.2 A堵转。
5. 对第二台电机重复，确认通道互不串扰。

### 8.4 Encoder Tests

**Test 4 — Electrical waveform**

- 示波器/逻辑分析仪观察 A/B，确认 90° 相位关系、电平与 MSPM0兼容、无悬空和严重毛刺。
- 正反旋转时相序应交换。

**Test 5 — Output CPR calibration**

- 输出轴同方向旋转 10 圈。
- 当前2倍频下 `abs(total_counts)/10` 应接近728；若接近1456，应检查是否实际为4倍频。
- 反向重复，绝对值误差应在可解释范围内。

**Test 6 — Maximum edge-rate margin**

- 开环逐步提高到接近370 RPM空载点，但不得超过驱动、电源和机械测试条件。
- 对比逻辑分析仪边沿和软件计数，确认额定300 RPM时约3.640 kcounts/s、空载370 RPM时约4.489 kcounts/s下无漏计。

### 8.5 Closed-Loop Tests

**Test 7 — Feedback polarity**

- 正低占空比必须产生被定义为正的 RPM。
- 若符号错误，只修改 `motor_polarity` 或 `encoder_polarity`，不要叠加无说明的一元负号。

**Test 8 — PI tuning**

- 先30 RPM，再60、100、200、300 RPM。
- 记录每 10 ms 的 target、measured、PWM、driver current、state。
- 报告 rise time、settling time、overshoot、steady-state error 和 peak current。

**Test 9 — Load and thermal**

- 12 V空载时核对转速是否在358–382 RPM，并记录稳定空载电流；新规格没有给出空载电流上限。
- 在可控测功/负载条件下，以 1.02 kg·cm 额定转矩、300 ± 12 RPM 额定转速和 0.36 A 额定电流为主要验证点。
- 在代表性负载下至少运行 30 min。
- 记录电机、驱动器和电源温升；确认无热保护和持续限流。
- 额定负载主要验证288–312 RPM；358–382 RPM只在空载、电源和驱动器允许时核对。
- 不以长时间堵转方式验证4.5 kg·cm堵转转矩；任何堵转测试都必须受硬件限流和严格时间限制。

### 8.6 Fault and Recovery Tests

- 编码器断开：应在设定时间内进入 FAULT，而不是持续积分到满 PWM。
- 短时机械阻挡：硬件限流先动作，软件 stall timer 随后锁存故障。
- nFAULT：应立即 PWM=0/EN关闭。
- stop/restart：PWM 从 0 按斜坡启动，不能继承旧 PI 输出跳变。
- reversal：先跨过 0，再改变方向，无大电流硬换向。
- MCU reset with 12 V present：驱动保持安全关闭。

### 8.7 Acceptance Criteria

| Item | Initial Acceptance |
|---|---|
| PWM | 10 kHz within configured tolerance; duty tracks command |
| Encoder CPR | Measured and recorded; forward/reverse absolute error explainable |
| Direction | Software polarity constants match physical convention |
| 60 RPM control | Stable without sustained oscillation; raw quantization documented |
| No-load point | 12 V,358–382 RPM; steady current measured and recorded |
| Rated point | 1.02 kg·cm,288–312 RPM and nominal0.36 A validated on controlled load |
| Stall response | Hardware current limited and software enters FAULT |
| Stop/restart | No retained-PI PWM jump |
| Dual motor | Independent channels; supply remains within voltage/current limits |
| Long run | No thermal shutdown or unsafe temperature rise |

---

## 9. Notes and Known Issues

### 9.1 Usage Notes

1. 12 V是额定电压，0.36 A是额定工作点电流，不是空载电流或软件过流阈值；功率级必须按3.2 A堵转边界设计。
2. 双电机最坏可能同时请求约6.4 A，电源压降会直接影响闭环和 MCU 稳定性。
3. 300 ± 12 RPM 是额定转速，370 ± 12 RPM 是空载转速。负载闭环不能把 370 RPM 当作连续额定目标，避免 PI 因不可达目标长期饱和。
4. 定稿未给编码器供电范围；确认支持3.3 V后可优先使用3.3 V，否则必须验证输出电平或增加转换。
5. 新规格没有启动电压；启动boost必须从低占空比实测，并设置幅值限制、时间限制和硬件电流保护。
6. `Set_PWM(0,0)` 的 coast/brake 语义必须由新驱动器决定，不能沿用源代码猜测。
7. 如果更改采样周期、解码倍频或 PWM 周期，RPM公式、速度分辨率和 PI 参数都要一起调整。
8. 所有 `.syscfg` 和生成配置文件保持只读；任何新 EN/FAULT/ADC 必须由用户人工配置并生成。

### 9.2 Known Issues and Migration Actions

1. **定稿确认13 PPR，但PPR的计数语义尚未上板验证。**
   - Action：当前2倍频按728 CPR实现，并通过输出轴10圈计数确认；若接近1456，检查实际解码倍频。

2. **功率驱动器尚未选定。**
   - Action：选择 12 V、3.3 V逻辑、满足实际限流/散热要求且有硬件保护的驱动。

3. **编码器供电、连接器和线序未包含在定稿参数表。**
   - Action：获取卖家接线资料或实测，严禁试错把12 V送入编码器。

4. **源 TB6612 风格功率级不足以证明可承受3.2 A。**
   - Action：不直接复用低电流模块；按2.2重新选型。

5. **源 PI 参数和公式命名不一致。**
   - Action：使用显式 PI实例和秒制 Ki，从低速低电流重新调参。

6. **源 PI 状态无法复位。**
   - Action：增加 reset，在 STOP/FAULT/restart/reversal 调用。

7. **源 encoder ISR 可能丢同时挂起的相位边沿。**
   - Action：独立处理每个 pending bit，或改用四状态解码/QEI。

8. **ISR共享变量未声明 volatile。**
   - Action：使用 `volatile` 和正确的 atomic snapshot/reset。

9. **源 TIMG0 pending 判断错误。**
   - Action：保存 pending ID，并比较 `pending == ZERO`。

10. **源代码硬换向。**
    - Action：零 PWM、等待/斜坡、再改变方向。

11. **没有驱动器故障、电流、堵转和命令超时保护。**
    - Action：优先硬件限流，增加 nFAULT、stall/encoder plausibility 和 FAULT状态。

12. **低速测速量化明显。**
    - Action：可增加短窗口滤波、4倍频或周期测量；修改后重调 PI。

13. **源主循环持续阻塞打印。**
    - Action：把遥测降到10–20 Hz，避免日志干扰扩展后的后台任务。

14. **没有模型专用数据手册和接线资料文件。**
    - Action：将卖家 PDF/线序图保存到目标工程硬件文档目录，并记录版本。

15. **目标 `.syscfg` 与现有生成 PWM 启动状态不一致。**
    - Action：用户在 SysConfig GUI 中确认 Start Timer 和 0% 初始 duty，人工生成后只读确认生成 `.c`；不要手改生成文件。

16. **新增 ENCODER_B 后，K1 的独占中断宏已变为 GPIOA 合并宏。**
    - Action：普通源码改用 `GPIO_MULTIPLE_GPIOA_INT_*`/group IIDX 分发，并同时处理 K1、E2A、E2B；现有条件编译会静默跳过 K1 IRQ 初始化。

17. **目标 GROUP1 ISR 没有编码器分支。**
    - Action：在统一 dispatcher 中处理 GPIOA 和 GPIOB，分别读取并清除四路 encoder pending 位；实现完成前不要 enable 编码器 IRQ。

18. **目标 TIMG0 已配置并自动计数，但没有控制 ISR。**
    - Action：增加 `TIMG0_IRQHandler()` 和显式 NVIC 初始化；否则 10 ms 闭环不会运行。

19. **目标普通源码没有直驱电机实现。**
    - Action：新增 port/driver/encoder/control 层；当前 `empty.c` 只初始化后休眠，PB18/STBY 保持低是安全但不可运行的状态。

---

## 10. Appendix

### 10.1 Exact Source Header Declarations

```c
int Velocity_A(int TargetVelocity, int CurrentVelocity);
int Velocity_B(int TargetVelocity, int CurrentVelocity);
void Set_PWM(int pwma,int pwmb);
int limit_PWM(int value,int low,int high);

extern int Get_Encoder_countA,Get_Encoder_countB;
float Calculate_Motor_RPM(int encoder_count, int sample_time_ms);
```

### 10.2 Proposed L520 Configuration Example

该片段是迁移建议，不是当前已编译源码：

```c
#define L520_PWM_CLOCK_HZ               (32000000U)
#define L520_PWM_PERIOD_COUNTS          (3200U)
#define L520_PWM_BRINGUP_LIMIT_COUNTS   (640U)   /* 20% */
#define L520_PWM_RUN_LIMIT_COUNTS       (2560U)  /* 80% initial */
#define L520_CONTROL_PERIOD_MS          (10U)
#define L520_GEAR_RATIO                 (28U)
#define L520_ENCODER_DECODE_X           (2U)

#define L520_RATED_VOLTAGE_V            (12U)
#define L520_RATED_CURRENT_MA           (360U)
#define L520_STALL_CURRENT_MA           (3200U)
#define L520_RATED_SPEED_RPM            (300U)
#define L520_RATED_SPEED_TOLERANCE_RPM  (12U)
#define L520_NO_LOAD_SPEED_RPM          (370U)
#define L520_NO_LOAD_SPEED_TOLERANCE_RPM (12U)
#define L520_ENCODER_PPR                (13U)
#define L520_OUTPUT_CPR                 (728U)  /* 13 * 2 * 28; verify on shaft. */
```

### 10.3 Proposed Safe Signed-PWM Skeleton

```c
static int32_t clamp_signed_pwm(int32_t value, int32_t limit)
{
    if (value > limit) {
        return limit;
    }
    if (value < -limit) {
        return -limit;
    }
    return value;
}

void L520_Motor_SetSignedPwm(L520_MotorId id, int32_t command)
{
    if (!port_motor_enabled(id) || port_motor_fault_active(id)) {
        port_motor_set_pwm(id, 0U);
        return;
    }

    command = clamp_signed_pwm(command, configured_pwm_limit(id));

    if (command == 0) {
        port_motor_set_pwm(id, 0U);
        port_motor_apply_safe_stop(id);
        return;
    }

    port_motor_set_direction(id, command > 0);
    port_motor_set_pwm(id, (uint32_t)(command > 0 ? command : -command));
}
```

调用者必须通过状态机/斜坡避免从大正值直接跳到大负值；如接口可能接收 `INT32_MIN`，应在取绝对值前先饱和。

### 10.4 Proposed RPM Conversion

```c
float Encoder_CountsToRpm(int32_t counts,
                          uint32_t counts_per_output_rev,
                          uint16_t sample_time_ms)
{
    if ((counts_per_output_rev == 0U) || (sample_time_ms == 0U)) {
        return 0.0f;
    }

    return ((float)counts * 60000.0f) /
           ((float)counts_per_output_rev * (float)sample_time_ms);
}
```

### 10.5 Related Evidence

- Target configuration: [`empty.syscfg`](empty.syscfg), read-only.
- Target generated identifiers and initialization: `Debug/syscfg/ti_msp_dl_config.h/.c`, read-only and older than the current `.syscfg` save.
- Target IRQ integration evidence: [`BSP/Port/MSPM0/bsp_irq_mspm0.c`](BSP/Port/MSPM0/bsp_irq_mspm0.c) and [`BSP/Port/MSPM0/bsp_port_key.c`](BSP/Port/MSPM0/bsp_port_key.c).
- Target project hardware/resource overview: [`README.md`](README.md).
- Source project configuration and source-chain files are listed by verified absolute path in 3.4.
- L520 final parameter evidence: user-provided finalized table in the 2026-07-27 conversation; no local datasheet asset.

### 10.6 License / Redistribution Note

`empty.c` 和 SysConfig 生成配置带有 Texas Instruments 的 BSD 风格声明。`Hardware/motor.c` 包含 WHEELTEC 品牌信息和 `All rights reserved`，但仓库未提供统一 `LICENSE`。本文只引用接口、公式和迁移结构，不建立重新分发 WHEELTEC 源代码的授权；发布或复用完整文件前应保留原声明并确认许可。

### 10.7 Handoff Status for `$migrate-feature`

**Documentation handoff:** 条件就绪。源代码资产、源硬件资源、L520 参数候选、目标接口和测试计划已记录，可用于后续 MSPM0G3507 迁移实现。

**Blocking decisions before powered migration:**

1. 确定驱动板型号及 `IN1/IN2/PWM` 或 `DIR/PWM` 接口；
2. 确定编码器供电、实际连接器和线序；
3. 实测确认定稿13 PPR在当前2倍频下对应728输出 CPR；
4. 确定单/双电机、电源/限流、EN/nFAULT 和安全停机方式；
5. 用户人工重新生成当前 `.syscfg`，消除 PWM Start Timer 与生成 `.c` 的不一致；
6. 完成 GROUP1 编码器/K1 分发、TIMG0 ISR、STBY/PWM/方向 port 层和 3200-count 控制参数；
7. 如果需要新 nFAULT/ADC 资源，由用户人工配置、生成并确认后重新回读。

在这些条件完成前，不能声称 L520 驱动已编译、已接线或已通过硬件验证。

---

**End of document**
