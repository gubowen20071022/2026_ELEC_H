# Feature Extraction: Ball-and-Beam Balance Logic - STM32 to MSPM0G3507

- Extraction date: 2026-07-31
- Source project: WHEELTEC / 球杆平衡控制系统
- Verified source root: `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统`
- Source MCU/framework: STM32F407VET6, STM32Cube HAL, FreeRTOS/CMSIS-RTOS2, Keil MDK-ARM (Arm Compiler 5.06 update 7 build 960)
- Target MCU: MSPM0G3507
- Target project path: Not identified
- MSPM0 SDK evidence root: `D:\ti\mspm0_sdk_2_08_00_03\source`
- Migration readiness: Not ready

> 本文只提取“小球平衡”的控制方案。STP23L、ADC、步进脉冲、按键和 RTOS 的具体驱动仅作为源行为证据，不要求移植；目标工程可使用自己的驱动，只需满足第 7 节的接口契约。当前标记 `Not ready`，原因是目标工程与实际机构参数未提供，且源方案缺少传感器新鲜度超时和机械限位保护。

## 1. Feature Overview and Source Identity

该功能是单轴球杆（Ball and Beam）串级闭环：位置外环根据小球位置误差产生目标杆角，角度内环根据杆角误差产生带符号的执行器速度命令。源实现中位置环为 50 Hz，角度环为 100 Hz。正式模式为 `ROLLBALL_MODE_CASCADE_PID`。

核心信号链：

```text
目标位置 r_x
    |
    v
[位置 PID, 50 Hz] --目标杆角 r_theta--> [角度 PID, 100 Hz] --带符号速度 u--> 执行器驱动
       ^                                      ^
       |                                      |
小球位置 x（距离传感器）                 杆角 theta（角度传感器）
```

| Claim | Evidence file | Exact identifier/value | Classification |
|---|---|---|---|
| 功能入口是 100 Hz 控制任务 | `WHEELTEC_APP/RobotControl_task.c`，绝对路径 `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\RobotControl_task.c` | `void RobotControlTask(void* param)`；`ROLLBALL_CONTROL_FREQUENCY_HZ 100U` | Verified fact |
| 正式控制为串级 PID | 同上 | `ROLLBALL_CONTROL_MODE ROLLBALL_MODE_CASCADE_PID`；位置 PID 输出传给角度 PID 的 `target_angle_adc` | Verified fact |
| 源 MCU | `WHEELTEC.ioc`、`MDK-ARM/WHEELTEC.uvprojx` | `Mcu.CPN=STM32F407VET6`；`<Device>STM32F407VETx</Device>`；`STM32F407xx` | Verified fact |
| 源框架与编译器 | `MDK-ARM/WHEELTEC.uvprojx`、`MDK-ARM/WHEELTEC/WHEELTEC.build_log.htm` | `USE_HAL_DRIVER`、FreeRTOS/CMSIS-RTOS2 include；Armcc V5.06 update 7 build 960 | Verified fact |
| 当前源构建未生成目标文件 | `MDK-ARM/WHEELTEC/WHEELTEC.build_log.htm` | `L6050U`：62032-byte image 超出当前链接器许可限制；`Target not created` | Verified fact |
| 目标工程 | Not identified | 未提供 MSPM0G3507 工程，因此引脚、实例、IRQ、DMA 和已有资源占用未知 | Verified fact |

## 2. Hardware Requirements and Peripheral Mapping

用户将替换驱动，因此应保留“语义要求”，不要照搬 STM32 引脚或外设实例。

| Source resource | Source configuration | Required behavior | MSPM0G3507 candidate | Classification | Resource status |
|---|---|---|---|---|---|
| 小球位置输入 | STP23L，UART5 RX/PD2，230400 8N1，DMA-to-idle；输出 `g_readonly_distance`，mm | 提供带时间戳/年龄、有效标志的连续位置；延迟必须足够低 | 用户自有位置传感器驱动；若仍用串口，可选 MSPM0 UART Main + DMA | Unverified recommendation | Unresolved |
| 杆角输入 | PA1/ADC2_IN1，12 位；80 点循环 DMA 平均 | 每个 10 ms 周期提供杆角反馈；应带范围/故障状态 | MSPM0 ADC12 或用户数字角度传感器驱动 | Unverified recommendation | Unresolved |
| 执行器输出 | PC6 STEP、PC8 DIR、PB14 EN；命令为带符号 STEP Hz | 接受带符号速度/速率命令；支持停止、使能、故障返回 | 用户自有执行器驱动；若为步进，可用 TimerG/TimerA + GPIO | Unverified recommendation | Unresolved |
| 控制时基 | FreeRTOS `vTaskDelayUntil`，10 ms；外环每 2 次执行 | 100 Hz 固定内环，50 Hz 固定外环；应监测超期 | TimerG 周期中断、RTOS 周期任务或主循环调度器 | Unverified recommendation | Unresolved |
| 启停输入 | PE0 按键，长按切换 | 对控制器提供明确的 arm/disable 命令；停机必须令输出为零 | 任意 UI/通信/安全输入 | Engineering inference | Unresolved |
| 安全限位 | 源代码未识别到端点限位输入 | 目标实现应检测机械角度/行程边界并立即停止或退让 | GPIO 限位、角度软限位或驱动器故障输入 | Unverified recommendation | Gap |
| 浮点运算 | 两个 PID 使用 `float`；100/50 Hz | 维持确定性；确认最坏执行时间小于 10 ms | MSPM0G3507 软件浮点或定点重写 | Engineering inference | Unresolved |
| 内存 | 两个 PID 状态、调试快照；源角度缓冲 80 x 16 bit；STP 原始包约 200 byte x 队列 3 | 控制核心本身内存很小；用户驱动缓冲另算 | MSPM0 SRAM；精确占用待目标实现后测量 | Engineering inference | Unresolved |

电气电平、传感器供电、执行器隔离、共地、限位开关电平以及 MSPM0 引脚均未从目标工程确认，不能由本文指定。

## 3. Code, Build Inputs, and Required Assets

```text
球杆平衡控制系统/
+-- WHEELTEC_APP/
|   +-- RobotControl_task.c          # 串级 PID、状态/启停、输出整形
|   +-- Inc/RobotControl_task.h      # 调试状态结构
|   +-- uart_callback.c              # 源位置传感器 DMA/队列入口
+-- WHEELTEC_BSP/
|   +-- bsp_adc.c                    # 源角度采样及 80 点平均
|   +-- Inc/bsp_adc.h
|   +-- bsp_stp23L.c                 # 源位置解析、帧内中值滤波
|   +-- Inc/bsp_stp23L.h
|   +-- bsp_rollball_stepper.c       # 源执行器端口
|   +-- Inc/bsp_rollball_stepper.h
+-- Core/Src/
|   +-- freertos.c                   # 任务/队列创建
|   +-- main.c                       # 初始化顺序
|   +-- adc.c, usart.c, tim.c        # 源外设配置证据
|   +-- stm32f4xx_it.c               # 源执行器中断路径
+-- WHEELTEC.ioc                     # STM32 配置证据（只读）
+-- MDK-ARM/WHEELTEC.uvprojx         # 构建输入与 MCU 证据
+-- MDK-ARM/WHEELTEC/WHEELTEC.build_log.htm
```

| File role | Source-relative path | Verified absolute path | Exact identifiers or build evidence | Classification |
|---|---|---|---|---|
| 控制算法与状态机 | `WHEELTEC_APP/RobotControl_task.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\RobotControl_task.c` | `RollBall_PID_Update`、`RollBall_PID_Reset`、`RobotControlTask` | Verified fact |
| 控制观测接口 | `WHEELTEC_APP/Inc/RobotControl_task.h` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\Inc\RobotControl_task.h` | `RollBallDebug_t` | Verified fact |
| 位置数据处理证据 | `WHEELTEC_BSP/bsp_stp23L.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_stp23L.c` | `STP23L_UpdateFilteredDistance`、`g_readonly_distance` | Verified fact |
| 角度数据处理证据 | `WHEELTEC_BSP/bsp_adc.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_adc.c` | `USER_ADC2_Get_AdcBufValue`、80 点平均 | Verified fact |
| 执行器语义证据 | `WHEELTEC_BSP/bsp_rollball_stepper.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_rollball_stepper.c` | `RollBallStepper_SetFrequency`、`SetEnabled`、`Stop` | Verified fact |
| 任务集成 | `Core/Src/freertos.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\Core\Src\freertos.c` | `xTaskCreate(RobotControlTask, ..., osPriorityAboveNormal1, ...)` | Verified fact |
| 构建输入 | `MDK-ARM/WHEELTEC.uvprojx` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\MDK-ARM\WHEELTEC.uvprojx` | 上述 `.c` 文件均列入工程 | Verified fact |

### Required Source-Asset Loading Manifest

下表文件均已读取且可访问。它们仅是迁移证据；用户自有驱动无需复制这些 STM32 驱动文件。

| Required file | Relative path | Verified absolute path | Exact purpose | Size/identifier | Load/read status | Appendix disposition |
|---|---|---|---|---|---|---|
| 控制实现 | `WHEELTEC_APP/RobotControl_task.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\RobotControl_task.c` | 完整串级控制、参数、调试模式与启停流程 | 66223 bytes | Loaded and readable | Referenced by verified absolute path |
| 控制头 | `WHEELTEC_APP/Inc/RobotControl_task.h` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\Inc\RobotControl_task.h` | `RollBallDebug_t` 与公共状态 | 3321 bytes | Loaded and readable | Referenced by verified absolute path |
| 位置处理 | `WHEELTEC_BSP/bsp_stp23L.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_stp23L.c` | 帧解析、有效点筛选、中值滤波 | 11773 bytes | Loaded and readable | Referenced by verified absolute path |
| 位置协议头 | `WHEELTEC_BSP/Inc/bsp_stp23L.h` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\Inc\bsp_stp23L.h` | 195-byte 帧结构与结果接口 | 4730 bytes | Loaded and readable | Referenced by verified absolute path |
| 角度处理 | `WHEELTEC_BSP/bsp_adc.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_adc.c` | 80 点 DMA 缓冲平均 | 3172 bytes | Loaded and readable | Referenced by verified absolute path |
| 源执行器实现 | `WHEELTEC_BSP/bsp_rollball_stepper.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_rollball_stepper.c` | 输出命令语义与安全停止行为 | 14224 bytes | Loaded and readable | Referenced by verified absolute path |
| 源执行器接口 | `WHEELTEC_BSP/Inc/bsp_rollball_stepper.h` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\Inc\bsp_rollball_stepper.h` | 频率范围、使能与停止接口 | 5389 bytes | Loaded and readable | Referenced by verified absolute path |
| 位置接收入口 | `WHEELTEC_APP/uart_callback.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\uart_callback.c` | ISR 到队列的数据路径 | 2792 bytes | Loaded and readable | Referenced by verified absolute path |
| RTOS 集成 | `Core/Src/freertos.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\Core\Src\freertos.c` | 控制任务和传感器任务创建 | 11090 bytes | Loaded and readable | Referenced by verified absolute path |
| 初始化顺序 | `Core/Src/main.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\Core\Src\main.c` | ADC/UART/TIM 与 RTOS 初始化顺序 | 9117 bytes | Loaded and readable | Referenced by verified absolute path |
| STM32 配置 | `WHEELTEC.ioc` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC.ioc` | MCU、引脚、DMA、IRQ、波特率证据 | 20667 bytes | Loaded and readable | Referenced by verified absolute path |
| Keil 工程 | `MDK-ARM/WHEELTEC.uvprojx` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\MDK-ARM\WHEELTEC.uvprojx` | 构建输入、设备与宏定义证据 | 72313 bytes | Loaded and readable | Referenced by verified absolute path |
| 构建日志 | `MDK-ARM/WHEELTEC/WHEELTEC.build_log.htm` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\MDK-ARM\WHEELTEC\WHEELTEC.build_log.htm` | 编译器版本与当前链接失败证据 | 5281 bytes | Loaded and readable | Referenced by verified absolute path |

## 4. Interfaces, State, and Execution Context

| Kind | Exact source identifier/signature | Inputs/outputs and status semantics | State/buffer ownership | Execution context and callers | Evidence | Classification |
|---|---|---|---|---|---|---|
| task | `void RobotControlTask(void* param)` | 每轮读取位置/角度，计算并下发执行器命令 | 独占两个 PID 状态和局部模式状态 | FreeRTOS task，优先级 `osPriorityAboveNormal1`，10 ms 周期 | `WHEELTEC_APP/RobotControl_task.c`；`Core/Src/freertos.c` | Verified fact |
| algorithm | `static float RollBall_PID_Update(RollBallPID_t*, float target, float feedback, float dt, float output_limit)` | 返回限幅后的 PID 输出 | 调用者提供 PID 状态；函数更新积分、上次误差、滤波微分 | 仅控制任务调用 | `WHEELTEC_APP/RobotControl_task.c` | Verified fact |
| state reset | `static void RollBall_PID_Reset(RollBallPID_t *pid)` | 清积分、误差、初始化标志和 D 滤波状态 | 对指定 PID 状态原地修改 | 启停、目标变更、稳定期调用 | 同上 | Verified fact |
| source actuator adapter | `static int32_t RollBall_SetStepperCommand(float command_hz)` | 死区内返回 0；否则限幅/取整后下发，失败则停止并返回 0 | 无持久状态 | 控制任务调用 | 同上 | Verified fact |
| position value | `volatile float g_readonly_distance` | 最近一次通过帧内筛选的距离，mm；没有“新数据”标志或时间戳 | `bsp_stp23L.c` 写，控制任务读 | 传感器任务写；控制任务异步读 | `WHEELTEC_BSP/bsp_stp23L.c` | Verified fact |
| angle API | `uint16_t USER_ADC2_Get_AdcBufValue(void)` | 80 个 12-bit ADC 样本平均值，0..4095 | DMA 写静态缓冲；函数遍历读取 | 控制任务每 10 ms 调用 | `WHEELTEC_BSP/bsp_adc.c` | Verified fact |
| control flag | `volatile uint8_t g_rollball_control_enabled` | 0 停止，1 运行 | 控制任务写；显示/调试读 | task context | `WHEELTEC_APP/RobotControl_task.c/.h` | Verified fact |
| debug snapshot | `volatile RollBallDebug_t g_rollball_debug` | 位置、速度、角度、目标、输出、有效性 | 控制任务写；显示/调试读 | 无快照锁；字段可能跨周期混合读取 | `WHEELTEC_APP/Inc/RobotControl_task.h` | Verified fact |

### 驱动无关目标接口契约

以下是迁移方案，不是源代码中的现成 API：

| Interface | Contract | Failure behavior | Classification |
|---|---|---|---|
| `PositionSensor_Get(PositionSample *s)` | 返回 `position_mm`、`valid`、`sample_time_ms` 或 `age_ms` | 无效或超龄时控制器进入 `FAULT`，禁止继续保持旧值闭环 | Unverified recommendation |
| `AngleSensor_Get(AngleSample *s)` | 返回与目标角同单位的 `angle`、`valid`、时间戳 | 越界、无效或超龄时立即停止 | Unverified recommendation |
| `Actuator_Enable(bool)` | 明确上电/释放；返回成功/失败 | 失败进入 `FAULT` | Unverified recommendation |
| `Actuator_ApplySignedRate(float u)` | `u>0` 增大定义的正向杆角，`u<0` 减小；单位由驱动声明 | 失败立即 `Actuator_Stop()` 并进入 `FAULT` | Unverified recommendation |
| `Actuator_Stop(void)` | 同步或有界时间内令运动命令为零 | 必须可从所有状态调用 | Unverified recommendation |
| `Safety_GetStatus()` | 返回限位、驱动故障、急停等 | 任一严重故障进入 `FAULT` | Unverified recommendation |

## 5. Behavior and Portability Classification

### 源算法的精确行为

1. 每 10 ms 读取角度与位置。
2. 角度反馈：`angle_feedback = (angle_raw - 2470) * (-1)`，单位为 ADC count。
3. 位置反馈：`ball_position = (distance_mm - 160.0) * (+1)`，单位为 mm。
4. 启动后等待 1000 ms；期间停止输出并反复清 PID。
5. 串级模式下每 20 ms 运行位置 PID，输出保持到下一次外环；每 10 ms 运行角度 PID。
6. PID 误差统一为 `target - feedback`；第一轮 D 项为 0。
7. 微分低通：`alpha = (2*pi*fc*dt) / (1 + 2*pi*fc*dt)`；`d_f += alpha*(d_raw-d_f)`。
8. 输出命令在 `|u| <= 5 Hz` 时停止；运行时强制到 `20..1500 Hz`。
9. 停止、重新启动和改变位置目标时清 PID 历史。

### 建议目标状态机

```text
DISABLED --arm--> ARMING --1 s 且位置/角度新鲜有效--> RUNNING
    ^                 |                              |
    |                 +--故障-----------------------+
    |                                                v
    +--------------显式清故障/disable------------- FAULT

任意状态收到 disable/急停：先 Stop，再 Disable，回到 DISABLED。
FAULT 不允许自动恢复，避免传感器间歇性恢复后机构突然重新动作。
```

| Source unit | Exact source role and behavior | Dependencies and constraints | Portability classification | Reason and evidence |
|---|---|---|---|---|
| `RollBall_PID_Update` | 位置/角度环共享的位置式 PID、D 低通、积分/输出限幅 | `float`、固定正确的 `dt`、`PI` | Portable | 数学逻辑无 STM32 API；`WHEELTEC_APP/RobotControl_task.c`，Verified fact |
| `RollBall_PID_Reset` | 清除跨周期状态 | 无平台依赖 | Portable | 纯状态操作；同上，Verified fact |
| 串级调度 | 100 Hz 内环、2 分频得到 50 Hz 外环 | 稳定周期和任务优先级 | Port required | `vTaskDelayUntil` 必须换成目标调度器；同上，Verified fact |
| 零点/符号换算 | 原始传感器值转换为控制坐标 | 依赖安装方向和实际标定 | Portable | 公式可移植，常数不可盲目复用；同上，Verified fact |
| 位置有效值保持 | 超范围时继续使用上次有效距离 | 没有新鲜度时间戳 | Redesign required | 断线后可能无限期使用旧值；源 `g_readonly_distance` 和 lines 565-583，Engineering inference |
| 输出死区/最小速度 | `<=5` 停止，否则至少 `20`，最大 `1500` | 仅适合当前步进驱动/机构 | Port required | Verified fact：源整形行为；Engineering inference：换执行器后必须由驱动能力重新定义 |
| 1000 ms 稳定期 | 启动后固定等待再闭环 | 只按时间，不要求收到新样本 | Redesign required | Verified fact：源只按时间等待；Unverified recommendation：目标应同时要求连续新鲜有效样本 |
| 按键逻辑 | 长按启停、单/双击改目标 | 源按键驱动和 UI 策略 | Port required | 可替换成任意命令源，不属于平衡数学核心 |
| STP23L/ADC/步进驱动 | 获取位置/角度并执行速率 | STM32 HAL、DMA、UART、TIM8、GPIO | Port required | 用户明确使用自有驱动；只保留接口语义 |

## 6. Configuration Parameters

| Exact identifier | Default/value | Units and range | Owner/source | Behavioral effect | Evidence | Classification |
|---|---|---|---|---|---|---|
| `ROLLBALL_CONTROL_FREQUENCY_HZ` | 100 | Hz | 控制任务 | 角度内环周期 0.01 s | `WHEELTEC_APP/RobotControl_task.c` | Verified fact |
| `ROLLBALL_POSITION_LOOP_DIVIDER` | 2 | count | 控制任务 | 位置外环周期 0.02 s，即 50 Hz | 同上 | Verified fact |
| `ROLLBALL_ANGLE_ADC_ZERO` | 2470 | ADC count | 机构标定 | 水平杆角零点 | 同上 | Verified fact |
| `ROLLBALL_BALL_DISTANCE_ZERO_MM` | 160.0 | mm | 机构标定 | 导轨中心位置零点 | 同上 | Verified fact |
| `ROLLBALL_POSITION_SENSOR_SIGN` | +1.0 | +1/-1 | 安装方向 | 定义位置正方向 | 同上 | Verified fact |
| `ROLLBALL_ANGLE_SENSOR_SIGN` | -1.0 | +1/-1 | 安装方向 | 定义杆角正方向 | 同上 | Verified fact |
| `ROLLBALL_TARGET_POSITION_MM` | 0.0 | mm | 位置目标 | 开机默认中心 | 同上 | Verified fact |
| `ROLLBALL_TARGET_POSITION_STEP_MM` | 50.0 | mm | UI | 每次目标调整量 | 同上 | Verified fact |
| `ROLLBALL_TARGET_POSITION_MIN_MM/MAX_MM` | -300.0 / +300.0 | mm | 目标限幅 | 源允许的目标范围；与实际可测范围冲突 | 同上 | Verified fact |
| `ROLLBALL_POSITION_KP/KI/KD` | 0.2 / 0.0 / 0.20 | 输出 ADC-count；输入 mm、s | 位置 PID | P + 速度阻尼，无积分 | 同上 | Verified fact |
| `ROLLBALL_POSITION_INTEGRAL_LIMIT` | 500.0 | mm*s（源未显式标注） | 位置 PID | 积分状态限幅；当前 `Ki=0` | 同上 | Verified fact |
| `ROLLBALL_POSITION_D_FILTER_HZ` | 2.0 | Hz | 位置 PID | 误差微分低通截止频率 | 同上 | Verified fact |
| `ROLLBALL_ANGLE_KP/KI/KD` | 8.0 / 0.0 / 0.0 | Hz per ADC-count 等源单位 | 角度 PID | 纯 P 角度环 | 同上 | Verified fact |
| `ROLLBALL_ANGLE_TARGET_LIMIT_ADC` | 300.0 | ADC count | 外环输出 | 最大目标倾角，但没有角度物理量标定 | 同上 | Verified fact |
| `ROLLBALL_STEPPER_DEADBAND_HZ` | 5.0 | Hz | 输出整形 | 小指令停止 | 同上 | Verified fact |
| `ROLLBALL_STEPPER_MIN_RUN_HZ` | 20.0 | Hz | 输出整形 | 非零命令至少 20 Hz | 同上 | Verified fact |
| `ROLLBALL_STEPPER_MAX_COMMAND_HZ` | 1500.0 | Hz | 输出整形 | 角度环/执行器命令限幅 | 同上 | Verified fact |
| `ROLLBALL_DISTANCE_VALID_MIN_MM/MAX_MM` | 1.0 / 300.0 | mm | 位置有效性 | 仅范围校验，没有时间校验 | 同上 | Verified fact |
| 启动稳定期 | 1000 | ms | 控制任务内字面量 | 启动后保持输出为零 | 同上 lines 781-805 | Verified fact |

### 换成自有驱动时的参数换算

- 若角度驱动直接返回度数，外环输出和内环反馈必须统一改成 degree；源 `0.2 ADC-count/mm`、`300 ADC-count`、`8 Hz/ADC-count` 不可原样照抄。
- 若执行器接口不是步进频率，角度环输出单位改为该驱动的“有符号速率/力矩/电压”单位，并重新确定死区、最小有效输出和最大安全输出。
- 目标位置上下限必须取三者交集：机械安全范围、位置传感器有效范围、控制器可恢复范围，并保留端部安全裕量。
- 初始调参顺序：先固定目标角为 0 调内环，再接入位置外环；先 P 后 D，保持位置 `Ki=0`，只有确认存在可消除的静态偏差且有抗饱和策略时才考虑 I。

## 7. MSPM0G3507 Integration Blueprint

### Suggested Target-Compatible Layering

| Suggested layer/path | Responsibility | Source units mapped here | Classification | Confidence |
|---|---|---|---|---|
| `BSP/Portable/BallBalance/ball_balance_controller.h/.c` | PID、串级调度、状态机、参数、故障策略 | `RollBall_PID_*`、`RobotControlTask` 的算法部分 | Unverified recommendation | High |
| `BSP/Drivers/PositionSensor/` | 用户自己的位置驱动，输出位置/有效性/时间戳 | `g_readonly_distance` 数据角色 | Unverified recommendation | High |
| `BSP/Drivers/AngleSensor/` | 用户自己的角度驱动，输出角度/有效性/时间戳 | `USER_ADC2_Get_AdcBufValue` 数据角色 | Unverified recommendation | High |
| `BSP/Drivers/Actuator/` | 用户自己的执行器驱动，执行 signed-rate、stop、enable | `RollBallStepper_*` 数据角色 | Unverified recommendation | High |
| `BSP/Port/MSPM0/bsp_port_control_tick.*` | 提供 10 ms 确定性调度与超期检测 | `vTaskDelayUntil` | Unverified recommendation | Medium |

### 建议控制器数据模型与每周期流程

这不是具体驱动代码，而是模块边界：

```text
BallBalance_Step(now_ms):
  1. 获取 position、angle、actuator/safety 状态
  2. 校验 valid、age、数值范围、限位与上周期是否超期
  3. DISABLED/ARMING/FAULT: command=0，并按状态复位 PID
  4. RUNNING:
       每 2 次: target_angle = PositionPID(target_position, position, 0.02)
       每 1 次: command = AnglePID(target_angle, angle, 0.01)
       command = actuator_specific_shape(command)
  5. 下发命令；失败则 Stop 并进入 FAULT
  6. 发布一次一致的调试快照
```

推荐把 `BallBalance_Step` 的输入作为同一周期的快照传入，避免控制算法直接读取多个异步全局变量。

### STM32-to-DriverLib Mapping

| Source operation | Required semantics | MSPM0 proposal | Exact SDK evidence path/identifier | Classification | Confidence |
|---|---|---|---|---|---|
| `USER_ADC2_Get_AdcBufValue()` | 获取 12-bit 杆角样本/滤波结果 | 若用户采用模拟角传感器，使用 ADC12；滤波可在驱动层完成 | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_adc12.h`：`DL_ADC12_enableConversions`、`DL_ADC12_startConversion`、`DL_ADC12_getMemResult` | Unverified recommendation | High |
| ADC DMA 循环缓冲 | 连续搬运采样并降低 CPU 占用 | 可选 MSPM0 DMA；是否需要取决于采样率和用户驱动 | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_dma.h`：`DL_DMA_setSrcAddr`、`DL_DMA_setDestAddr`、`DL_DMA_setTransferSize`、`DL_DMA_enableChannel` | Unverified recommendation | Medium |
| `vTaskDelayUntil(..., 10ms)` | 100 Hz 固定周期调度 | 可用 TimerG 周期中断或目标 RTOS；实例未指定 | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_timerg.h`：`DL_TimerG_setLoadValue`、`DL_TimerG_enableInterrupt`、`DL_TimerG_startCounter`、`DL_TimerG_getPendingInterrupt` | Unverified recommendation | High |
| UART5 RX + DMA-to-idle | 异步获得带边界的位置数据 | 若仍使用串口传感器，可用 UART Main 接收/中断/DMA事件；帧边界策略由用户驱动决定 | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_uart_main.h`：`DL_UART_Main_receiveData`、`DL_UART_Main_enableInterrupt`、`DL_UART_Main_getPendingInterrupt`、`DL_UART_Main_enableDMAReceiveEvent` | Unverified recommendation | Medium |
| TIM8 输出比较生成 STEP | 连续可变频、可停止、换向安全的执行器动作 | 由用户 Actuator 驱动实现；若用 TimerG 可参考 compare/start/stop API | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_timerg.h`：`DL_TimerG_setCaptureCompareValue`、`DL_TimerG_startCounter`、`DL_TimerG_stopCounter` | Unverified recommendation | Medium |

上述只是 SDK 能力证据，不代表已为 MSPM0G3507 选择了可用实例、引脚或事件路由。

### Target Resource and Conflict Check

| Target resource or requirement | Existing owner/configuration | Proposed use | Conflict/status | Evidence and required decision |
|---|---|---|---|---|
| 100 Hz 控制定时源 | Not identified | 控制节拍与 deadline 检测 | Unresolved | 需要目标工程后选择 TimerG/RTOS tick |
| 角度输入外设/引脚 | Not identified | ADC12 或用户数字总线 | Unresolved | 由实际角度传感器决定 |
| 位置输入外设/引脚 | Not identified | 用户位置传感器 | Unresolved | 由实际传感器协议决定 |
| 执行器 timer/GPIO/通信 | Not identified | 用户执行器驱动 | Unresolved | 由驱动器接口决定 |
| DMA 通道 | Not identified | 仅在传感器驱动需要时使用 | Unresolved | 需和目标工程现有 DMA 事件检查冲突 |
| 限位/急停输入 | Not identified | 安全停机 | Unresolved | 必须确定硬件方案和有效电平 |
| RAM/Flash | Not identified | 控制器状态、驱动缓冲、日志 | Unresolved | 目标链接后测量 |

### Manual SysConfig Request

以下均由人手工应用；本文未修改任何 `.syscfg` 或生成文件。

| Human SysConfig action | Required setting/behavior | Evidence basis | Unresolved choice or conflict |
|---|---|---|---|
| 配置一个 100 Hz 周期源 | 10 ms 固定周期；中断/任务优先级高于显示和日志；提供超期计数 | 源内环 100 Hz | TimerG 实例、时钟和 IRQ 未定 |
| 若角度传感器为模拟量，配置 ADC12 | 12-bit，输入范围不超器件供电/参考，采样频率足以在 10 ms 内得到稳定新样本 | 源 ADC 12-bit + 80 点平均 | ADC 引脚、参考源、采样率、DMA 是否使用未定 |
| 配置位置传感器所需外设 | 必须输出位置、有效性和采样时间戳 | 源缺少新鲜度导致安全风险 | 用户传感器协议与引脚未定 |
| 配置执行器所需外设 | 支持 signed-rate、stop、enable、fault；停止优先于新命令 | 源步进驱动语义 | 执行器类型、单位、实例和引脚未定 |
| 配置限位/急停 | 发生时能抢占正常控制并停止 | 源工程未提供此保护 | 硬件输入和有效电平未定 |
| 配置调试输出（可选） | 不允许阻塞 10 ms 控制路径；使用低优先级队列/后台发送 | 源阻塞 `printf` 可能侵占周期 | UART 实例与带宽未定 |

### Initialization and Call Order

| Order | Exact call or integration action | Preconditions | Execution context | Failure/status handling | Classification |
|---|---|---|---|---|---|
| 1 | 初始化位置、角度、执行器和安全输入驱动 | 时钟/引脚已由人配置 | startup/main | 任一失败保持执行器 disabled | Unverified recommendation |
| 2 | `Actuator_Stop()`，随后 `Actuator_Enable(false)` | 执行器驱动可调用 | startup/main | 失败锁定 `FAULT` | Unverified recommendation |
| 3 | 初始化两个 PID 和参数，状态设 `DISABLED` | 标定/限幅参数已装载 | startup/main | 参数自检失败进入 `FAULT` | Unverified recommendation |
| 4 | 启动传感器采样与 100 Hz 调度 | 驱动初始化成功 | main/ISR/task | 未出现新样本不得 arm | Unverified recommendation |
| 5 | 收到 arm 后进入 `ARMING` | 无急停/限位/驱动故障 | command context | 输出保持 0，清 PID | Unverified recommendation |
| 6 | 连续 1 s 且样本均新鲜有效后进入 `RUNNING` | 实际零点和方向已验证 | 100 Hz context | 任一异常立即 stop + `FAULT` | Unverified recommendation |
| 7 | disable/fault | 任意状态 | 最高可用优先级 | 先 Stop，再 Disable，清 PID | Unverified recommendation |

## 8. Testing and Verification

| Verification level | Scenario and expected behavior | Method and exact inputs | Evidence/result | Status |
|---|---|---|---|---|
| Source behavior | 位置 PID 每两轮一次、角度 PID 每轮一次 | 静态追踪 `position_loop_count` 与 `vTaskDelayUntil` | `WHEELTEC_APP/RobotControl_task.c` lines 513-526, 821-853 | Verified |
| Source behavior | 传感器断线后的行为 | 追踪 `g_readonly_distance` 更新与范围判断 | 旧值可无限保持，没有时间戳；风险已确认 | Verified |
| Source behavior | 源工程构建 | Keil build log | 各源文件编译，最终因 62032-byte 镜像超许可限制链接失败 | Verified |
| Host/unit | PID 首轮 D=0；第二轮按公式；输出/积分限幅 | 用精确输入序列测试 `dt=0.01/0.02`、边界和 NaN/Inf 策略 | Not run；目标便携模块尚未实现 | Not run |
| Host/unit | 外环 2:1 分频，目标变更后复位 | 模拟 100 个 10 ms tick；检查外环调用 50 次 | Not run | Not run |
| Host/unit | stale/invalid/limit/driver fault 都在一周期内令输出 0 并进入 FAULT | 注入 `age > max_age`、`valid=false`、limit=true、apply failure | Not run | Not run |
| MSPM0 compile | 便携控制器与用户三个驱动接口可链接 | 使用目标编译器和实际 target project | 目标工程未提供 | Not run |
| Bench | 符号方向检查 | 手推球到正方向，位置必须增加；正执行命令必须使杆角反馈增加 | Not run | Not run |
| Bench | 内环验证 | 禁用外环，目标角 0；小扰动后快速回零且不持续抖动 | Not run | Not run |
| Hardware | 串级平衡与目标阶跃 | 从中心 arm；再给小幅目标阶跃，记录位置、速度、角度、输出和周期 | Not run | Not run |
| Hardware | 断传感器/急停/端部保护 | 运行时断开位置/角度传感器并触发限位；要求一个控制周期内 stop，且不自动恢复 | Not run | Not run |

建议验收记录至少包含：实际控制周期最大/最小值、位置数据最大年龄、角度噪声峰峰值、内环阶跃响应、外环超调/稳定时间、最大杆角、最大执行器命令和所有 fault code。

## 9. Known Issues, Risks, and Gaps

| Type | Issue, risk, or gap | Evidence | Impact | Required decision/action | Classification |
|---|---|---|---|---|---|
| Source defect | 位置数据无时间戳/序号；无效帧或断线时保持旧值，控制层范围判断仍可能为真 | `g_readonly_distance` 仅在有效帧更新；控制任务 lines 565-583 | 传感器失联后继续按冻结位置闭环，可能冲向端部 | 目标接口必须带 sample time/age；超时进入 FAULT | Verified fact |
| Source defect | 目标 `±300 mm` 超出当前可测位置范围 | 有效距离 1..300 mm，中心 160 mm，符号 +1，故可测位置约 -159..+140 mm | 可设置永远无法达到的目标，输出长期饱和 | 目标范围取实际安全交集并留裕量 | Verified fact |
| Migration risk | 没有角度传感器有效范围、断线或新鲜度检查 | 控制任务无对应判断 | 错误杆角反馈会直接驱动内环 | 为角度样本增加 valid/age/range/plausibility | Verified fact |
| Migration risk | 没有机械端点/杆角限位闭环保护 | 未识别到限位检查 | 机构碰撞或小球掉落 | 增加硬限位/软限位和故障锁存 | Engineering inference |
| Migration risk | 源仅 2:1 内外环频率比，而注释自身建议 3..5 倍 | 100 Hz / 50 Hz | 串级环带宽分离可能不足，调参裕量小 | 实测内环带宽后选择外环频率；必要时改为 100/20..25 Hz | Engineering inference |
| Migration risk | 源 PID 的“角度”是 ADC count，不是度 | `angle_feedback_adc`、`target_angle_adc` | 换角度传感器后所有增益与限幅失去量纲意义 | 标定为物理角度并重算/重调增益 | Verified fact |
| Migration risk | `printf` 在控制任务中阻塞发送 | 每 200 ms 直接 `printf`；注释承认一行需要数 ms | 可能造成 10 ms deadline 抖动/超期 | 日志放入低优先级队列，控制任务只写快照 | Verified fact |
| Migration risk | 固定 `dt` 不检查 missed deadline | `dt=0.01/0.02` 常数；`vTaskDelayUntil` 无超期检测 | 任务超期时 I/D 计算与真实时间不一致 | 监测周期；超期进入降级/FAULT，或使用实测受限 dt | Engineering inference |
| Migration risk | 源积分抗饱和仅限制积分状态，没有条件积分/回算 | `integral += error*dt` 后 clamp | 将来启用 Ki 时，输出饱和期间仍可能积累 | 当前保持 Ki=0；启用前实现抗饱和并测试 | Verified fact |
| Extraction gap | 目标项目、执行器类型、机构角度换算、导轨安全范围未提供 | Not identified | 无法确定最终单位、资源和初始增益 | 提供目标工程与机构/驱动参数后完成迁移设计 | Verified fact |
| Unmeasured claim | 当前 `Kp/Kd`、1500 Hz、300 ADC 等参数没有台架测量记录 | 仅源宏和注释 | 不能证明对新硬件稳定或安全 | 从内环开始重新辨识和整定 | Verified fact |
| Source defect | 最近构建因 Keil 链接器许可上限失败 | `WHEELTEC.build_log.htm` 的 `L6050U` | 当前日志不能证明完整源固件可链接 | 使用无此限制的工具链/许可重新构建 | Verified fact |

## 10. Appendix and Readiness Checklist

### A. 便携控制数学

源 PID：

```text
e[k] = target[k] - feedback[k]
I[k] = clamp(I[k-1] + e[k]*dt, -I_limit, +I_limit)
d_raw[k] = (e[k] - e[k-1]) / dt                 # 首轮为 0
alpha = (2*pi*fc*dt) / (1 + 2*pi*fc*dt)         # fc > 0
d[k] = d[k-1] + alpha*(d_raw[k] - d[k-1])       # fc=0 时 d=d_raw
u[k] = clamp(Kp*e[k] + Ki*I[k] + Kd*d[k], -u_limit, +u_limit)
```

在固定位置目标下，`d(error)/dt = -ball_velocity`，所以正 `Kd` 产生与球速相反的阻尼项。这是源方案能够抑制球来回振荡的核心。

### B. 三个必须先验证的方向约定

1. 小球向定义的正方向移动时，`position` 必须增大。
2. 杆向能让球正向加速的方向倾斜时，`angle` 必须增大。
3. 正执行器命令必须使 `angle` 增大。

任意一项相反都会把负反馈变成正反馈。首次测试必须限制角度、速度和持续时间，并准备硬件急停。

### C. 最小迁移交付物

| Appendix item | Exact identifier/scope | Source-relative path | Verified absolute path | Inclusion/reference status | Notes |
|---|---|---|---|---|---|
| 控制核心 | `RollBall_PID_t`、`RollBall_PID_Update`、`RollBall_PID_Reset`、`RobotControlTask` lines 513-940 | `WHEELTEC_APP/RobotControl_task.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\RobotControl_task.c` | Referenced | Verified fact；迁移时只提取数学和状态，不复制 STM32 调用 |
| 参数 | `ROLLBALL_*` lines 82-195 | `WHEELTEC_APP/RobotControl_task.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_APP\RobotControl_task.c` | Referenced | Verified fact；硬件相关值必须重标定 |
| 位置滤波证据 | `STP23L_Median`、`STP23L_UpdateFilteredDistance` | `WHEELTEC_BSP/bsp_stp23L.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_stp23L.c` | Referenced | 用户驱动可用自己的滤波，但必须控制延迟并提供时间戳 |
| 角度滤波证据 | `USER_ADC2_Get_AdcBufValue` | `WHEELTEC_BSP/bsp_adc.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_adc.c` | Referenced | 80 点平均不可机械照搬；按新采样率设计 |
| 执行器语义 | `RollBallStepper_SetEnabled/SetFrequency/Stop` | `WHEELTEC_BSP/bsp_rollball_stepper.c` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\WHEELTEC_BSP\bsp_rollball_stepper.c` | Referenced | 仅接口语义，不迁移寄存器/引脚代码 |
| 构建状态 | 完整最近构建日志 | `MDK-ARM/WHEELTEC/WHEELTEC.build_log.htm` | `D:\desktop\百度网盘\B站 球杆平衡系统2026.07.29\球杆平衡控制系统\MDK-ARM\WHEELTEC\WHEELTEC.build_log.htm` | Referenced | 链接失败，不能作为固件成功证据 |

### Readiness Checklist

- [x] Source identity and conflicts are verified and recorded.
- [x] Every required source asset is loaded, readable, and present in the manifest.
- [x] Entry points, interfaces, callbacks, ISRs, tasks, state, and execution paths are traced.
- [x] Hardware, electrical, clock, interrupt, DMA, memory, and timing requirements are captured; unknown target values are explicit.
- [x] Proposed DriverLib mappings have exact evidence from the live MSPM0 SDK root.
- [x] Target resources and choices are confirmed, or each unresolved item is explicitly recorded.（未提供目标工程，所有未决项已显式记录）
- [x] A human-applied Manual SysConfig Request is complete, and generated files remain untouched.
- [x] Source defects, migration risks, gaps, and unmeasured claims are separated and labeled.
- [x] Source, host/unit, MSPM0 compile, bench, and hardware tests are specified with honest status.
- [x] Every claim uses `Verified fact`, `Engineering inference`, or `Unverified recommendation` as appropriate.
- [x] Every target snippet is labeled `Uncompiled target snippet` unless actual compilation evidence is included.（本文没有目标代码片段）

Migration readiness remains `Not ready` until the target project, actual sensor/actuator units, mechanical safe range, freshness limits, limit-switch strategy, target resource selections, target compilation, and bench validation are supplied and verified.
