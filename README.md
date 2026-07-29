# EightWayTrack MSPM0G3507 八路灰度巡线小车项目说明

本文档面向后续开发维护，说明当前工程的实际运行逻辑、硬件外设、软件模块、通信协议、调参入口和已知维护注意点。

## 项目概述

EightWayTrack 是基于 TI MSPM0G3507 的小车固件工程。当前 `empty.c` 入口运行
`RaceController` 比赛状态机，通过 `ChassisDrive` 和 L520 双路开环 PWM 驱动车辆。
上电后底盘保持关闭，K1选择目标圈数，K2选择圆弧、正方形或定航向模式；选择窗口
结束并通过 MPU/底盘检查后才使能电机。

当前代码的主入口是 `empty.c`。工程由 CCS / SysConfig 管理硬件配置，主要业务代码集中在 `BSP/` 目录。

> **当前入口变更（2026-07-28）：** `empty.c` 已接入 `RaceController_Init()` 和
> `RaceController_Loop()`。直连编码器 GPIO、IRQ 和 TIMG0 速度闭环资源已移除；实际运动
> 使用 `LineWalking`、`SquareLineTracker` 或 `HeadingHold` 生成命令，再由
> `ChassisDrive -> DifferentialDrive -> L520Motor` 输出双路开环 PWM。

## 当前运行功能

当前 `main()` 实际启用的功能如下：

| 功能 | 状态 | 说明 |
| --- | --- | --- |
| RaceController | 已启用 | 5秒选择、三种模式、MPU判圈、完成和故障停车 |
| L520 双路开环输出 | 运行时启用 | 仅进入 `RACE_STATE_RUNNING` 前使能 |
| 8 路灰度循迹 | 圆弧/正方形启用 | `LineWalking`负责普通直线段，端口约定为 `1=黑线` |
| K1/K2选择 | 已启用 | K1选择0~9圈，K2循环选择圆弧、正方形、定航向 |
| MPU6050 DMP | 已启用 | 判圈、正方形90度转向和定航向控制 |
| PWM 蜂鸣器 | 已启用 | 选择窗口和完成提示 |
| 编码器与 L520 速度 PI | 已移除 | 当前固件只保留开环 PWM 电机控制 |
| SSD1306 OLED | 已启用 | 显示选择、运行状态、完成和故障页面 |
| 旧UART电机板 | 已隔离 | `BSP_USE_LEGACY_MOTOR_UART=0`，保留源码但不初始化UART/DMA、不发送电机帧 |

已写好但当前未接入主循环的扩展能力：

| 功能 | 位置 | 当前状态 |
| --- | --- | --- |
| OpenMV 完整视觉协议 | `BSP/openmv/yb_protocol.c` | 已实现解析框架，但 `Car_Auto_Drive = 0` 时不执行协议动作 |
| 二维码 / AprilTag / 人脸 / 人体 / 手势 / OCR / 路标 / 障碍处理 | `BSP/Motor/app_motor.c`、`BSP/openmv/yb_protocol.c` | 处理函数存在，当前主流程未调用 `Pto_Loop()` |
| 轻量任务调度器 | `BSP/scheduler.c` | 已实现任务注册和 1ms tick，但 `main()` 未使用 |
| WHEELTEC APP蓝牙模块 | `BSP/Drivers/Bluetooth/` | 主机每100 ms发送PING；支持`@BT:CMD:<字符>`向从机FIFO发送应用自定义字符命令 |

## 硬件与外设连接

硬件配置由 `empty.syscfg` 生成，主要宏定义在 `Debug/syscfg/ti_msp_dl_config.h`。如果重新生成 SysConfig，请以生成文件中的实例名和引脚宏为准。

### 主控与时钟

| 项目 | 当前配置 | 说明 |
| --- | --- | --- |
| MCU | MSPM0G3507 | SysConfig 目标器件为 `MSPM0G3507` |
| 封装 | LQFP-64(PM) | 见 `empty.syscfg` 头部配置 |
| SDK | mspm0_sdk 2.08.00.03 | 见 `empty.syscfg` 生成参数 |
| CPUCLK | 32 MHz | `CPUCLK_FREQ = 32000000` |
| SYSOSC | Base frequency | `SYSCFG_DL_SYSCTL_init()` 中设置 |
| MFCLK | 已使能，4 MHz | 三路 UART 均使用 MFCLK |
| HFXT / SYSPLL | 关闭 | 生成代码中调用 `DL_SYSCTL_disableHFXT()`、`DL_SYSCTL_disableSYSPLL()` |
| SysTick | 启动后重配为 1 ms 周期 | SysConfig 初始为 1 us，`bsp_port_time_init()` 建立单调毫秒时基 |
| 低功耗模式 | SLEEP0 | 生成代码注释标明 |

`delay_us/delay_ms` 按实际 `SysTick->LOAD` 处理回卷，因此运行时 1 ms 重载仍可用于阻塞延时。`SysTick_Handler()` 只累加毫秒计数。

### 引脚分配

#### 开发板全部排针资源

以下清单按开发板排针从左到右记录全部可引出资源，仅表示排针的物理位置与丝印，**不区分引脚是否已被当前工程使用、配置或占用**。实际使用状态请以后一节“当前工程已配置/使用的引脚”、`empty.syscfg`、生成配置和源码调用关系为准。

| 排针位置 | 从左到右的全部资源 |
| --- | --- |
| 上排 | `3.3V`、`GND`、`5V`、`PA13`、`PA12`、`PB9`、`PB8`、`PB7`、`PB6`、`PA9`、`PA8`、`PB3`、`PB2`、`PA7`、`PA2`、`PA31`、`RST`、`PA28`、`PA1`、`PA0` |
| 下排 | `+5V`、`PA14`、`PA15`、`PA16`、`PA17`、`PA18`、`PB18`、`PB19`、`PA21`、`PA22`、`PB20`、`PB24`、`PA23`、`PA24`、`PA25`、`PA26`、`PA27`、`3.3V`、`GND`、`GND` |

> 注意：`3.3V`、`5V` / `+5V`、`GND` 和 `RST` 是电源、地或复位资源，不是普通 GPIO。连接外设前还需核对电压、电流、复用功能以及当前工程的资源冲突。

#### 当前工程已配置/使用的引脚

| 模块 | SysConfig 实例 / 宏 | MSPM0 引脚 | 方向 | 用途 |
| --- | --- | --- | --- | --- |
| 调试串口 | `UART_0_INST` / UART0 TX | PA10 | 输出 | RaceController输出状态和故障日志 |
| 调试串口 | `UART_0_INST` / UART0 RX | PA11 | 输入 | USART接收缓冲，比赛逻辑不消费 |
| OpenMV 串口 | `UART_3_INST` / UART3 TX | PA26 | 输出 | 预留发送到 OpenMV，当前主流程基本不用 |
| OpenMV 串口 | `UART_3_INST` / UART3 RX | PA25 | 输入 | 接收 OpenMV 距离文本 |
| 蓝牙串口 | `BLUETOOTH_UART_INST` / UART2 TX | PA21 | 输出 | 连接蓝牙模块RXD，模块当前未接入主循环 |
| 蓝牙串口 | `BLUETOOTH_UART_INST` / UART2 RX | PA22 | 输入 | 连接蓝牙模块TXD，RX中断接收 |
| OLED I2C | `I2C_1_INST` / I2C1 SDA | PA16 | 开漏复用 | SSD1306 OLED 数据线 |
| OLED I2C | `I2C_1_INST` / I2C1 SCL | PA15 | 开漏复用 | SSD1306 OLED 时钟线 |
| MPU6050 软件 I2C | `I2C_SDA_PIN` | PA0 | 开漏双向 | MPU6050 SDA，地址 `0x68` |
| MPU6050 软件 I2C | `I2C_SCL_PIN` | PA1 | 开漏双向 | MPU6050 SCL |
| YbImu 软件 I2C | `I2C_SDA_PIN` | PA0 | 开漏双向 | 与 MPU6050 共用 SDA，地址 `0x23` |
| YbImu 软件 I2C | `I2C_SCL_PIN` | PA1 | 开漏双向 | 与 MPU6050 共用 SCL，由调用者保证串行访问 |
| 灰度传感器 | `GrayS_PIN_0` | PA17 | 输出 | 通道选择 AD0 |
| 灰度传感器 | `GrayS_PIN_1` | PA14 | 输出 | 通道选择 AD1 |
| 灰度传感器 | `GrayS_PIN_2` | PA13 | 输出 | 通道选择 AD2 |
| 灰度传感器 | `GrayS_PIN_3` | PA12 | 输入 | 传感器 OUT 读取 |
| 自定义按键 | `KEY_K1` | PA2 | 输入 | 5秒窗口内选择目标圈数，软件50 ms消抖 |
| 自定义按键 | `KEY_K2` | PB19 | 输入 | 选择圆弧、正方形或定航向模式 |
| 自定义按键 | `KEY_K3` | PB20 | 输入 | SysConfig 保留，当前入口不使用 |
| 自定义按键 | `KEY_K4` | PA23 | 输入 | SysConfig 保留，当前入口不使用 |
| TM1650 软件总线 | `TM1650_GPIO_I2C1_SDA0_PIN` | PA8 | 开漏双向 | 数码管 SDA，释放时由外部电阻上拉到 3.3 V |
| TM1650 软件总线 | `TM1650_GPIO_I2C1_SCL0_PIN` | PA9 | 开漏双向 | 数码管 SCL，半周期初值 5 us |
| **舵机PWM** | **PWM_Servo_INST / TIMA0 CCP0** | **PB8** | **输出** | **180° 舵机控制信号（50Hz PWM）** |
| **舵机PWM** | **PWM_Servo_INST / TIMA0 CCP1** | **PB9** | **输出** | **270° 舵机控制信号（50Hz PWM）** |
| **蜂鸣器PWM** | **BUZZER_INST / TIMG12 CCP1** | **PB24** | **输出** | **约2.46kHz PWM蜂鸣器信号** |
| L520 双路PWM | `TB6612_PWM_INST` / TIMA1 CCP0/1 | PB2 / PB3 | PWM 输出 | 10 kHz，3200 counts；名称为历史标签 |
| L520 方向GPIO | `TB6612_DIR_*` | PA7 / PA18 / PA24 / PA27 | 输出 | `IN1/IN2/PWM` Profile A，停止时全部拉低 |
| L520 共享使能 | `TB6612_STBY_PIN_4_PIN` | PB18 | 输出 | 复位和初始化默认低；仅显式 Start 后拉高 |
| 调试接口 | SWCLK | PA20 | 调试 | CCS 下载与调试 |
| 调试接口 | SWDIO | PA19 | 调试 | CCS 下载与调试 |

#### 已释放的闭环资源

直连编码器输入 PB6/PB7、PA28/PA31 以及原 100 Hz TIMG0 控制定时器已从
`empty.syscfg` 和运行代码中删除。GROUP1 当前只分发 K1 按键事件。

### 外设参数

| 外设 | 参数 | 当前值 | 说明 |
| --- | --- | --- | --- |
| UART0 | 波特率 | 115200 bps | 8N1，无硬件流控，使用 MFCLK |
| UART3 | 波特率 | 115200 bps | 8N1，无硬件流控，RX 中断 |
| UART2蓝牙 | 波特率 | 9600 bps | 实际9598.08 bps，8N1，MFCLK 4 MHz，RX中断，无DMA |
| I2C1 | 总线速度 | 400 kHz | Fast mode，控制器模式，OLED 地址为 `0x3C` |
| I2C1 | 时钟源 | BUSCLK / 1 | 生成代码中 `DL_I2C_CLOCK_BUSCLK` |
| MPU6050 软件 I2C | 位周期 | 5 us 高 + 5 us 低及软件开销 | GPIO模拟，不占用 I2C0/I2C1 |
| YbImu 软件 I2C | 时序 / 地址 | 1 us 边沿延时、5 us 时钟延时 / `0x23` | 独立位操作实现，复用 PA0/PA1，不自动轮询 |
| MPU6050 DMP | 输出率 / 包长 | 100 Hz / 32 bytes | 主循环每 10 ms 轮询并清空积压包 |
| L520 TIMA1 | PWM | 32 MHz / 3200 = 10 kHz | CCP0=PB2、CCP1=PB3，软件运行限幅为 2560 counts (80%) |
| 灰度读取 | 通道数 | 8 | AD0/AD1/AD2 三位选通 |
| 灰度读取 | 选通延时 | 50 us | 每次切换通道后延时再读 OUT |

### 中断与 DMA

| 中断 / 资源 | 使能位置 | 用途 |
| --- | --- | --- |
| `UART_0_INST_INT_IRQN` | `USART_Init()` | UART0调试输出和接收缓冲 |
| `UART_3_INST_INT_IRQN` | `bsp_port_openmv_uart_init()` | OpenMV文本接收和启动停止事件 |
| `BLUETOOTH_UART_INST_INT_IRQN` | `Bluetooth_Init()` | UART2 RX和错误中断，运行时优先级2 |
| SysTick | `bsp_port_time_init()` | 1 ms 单调时基，用于比赛状态机、MPU时效和显示调度；优先级 3 |

旧 UART1 电机板发送路径已由 `BSP_USE_LEGACY_MOTOR_UART=0` 隔离；
生成配置中已无 UART1 和 DMA_CH0，不会初始化或发送旧电机帧。

Bluetooth 配置由 SysConfig 保留，当前入口以主机模式启用。运行时主动使用
UART0、UART3、GrayS GPIO、K1/K2、MPU6050软件I2C、TIMA1电机
PWM/方向/共享使能、蜂鸣器PWM、OLED I2C1 和 SysTick。

### L520 双路开环循迹电机

当前实现面向 `IN1/IN2/PWM` 大电流 H 桥。生成宏保留 `TB6612_*` 历史名称，
不表示 TB6612 功率模块满足要求；L520 的 3.2 A 堵转电流要求每通道驱动、电源、
限流和散热按实际硬件重新核对。普通 TB6612 模块不得直接用于该负载。

当前电机规格为 12 V、1:28、13 PPR，减速后额定转速 300 ± 12 RPM、空载转速
370 ± 12 RPM。按当前 2 倍频约定，名义输出轴分辨率为 728 counts/rev，但必须用
输出轴整圈计数验证；这些机械和编码器参数不参与当前千分比到 PWM 计数的开环换算。

保留的 `BasicLineFollower` 独立入口参数位于
`BSP/Portable/OpenLoopLineTracker/open_loop_line_tracker_config.h`：

```c
#define OPEN_LOOP_LINE_CONTROL_PERIOD_MS            5U
#define OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE        225
#define OPEN_LOOP_LINE_KP_PERMILLE                   25
#define OPEN_LOOP_LINE_KD_PERMILLE                    2
#define OPEN_LOOP_LINE_LOST_SEARCH_UPDATES         100U
```

正常循迹时，黑线越靠左，左轮 PWM 越小、右轮越大；越靠右则相反。全部检测为
黑线时按路口处理并保持基础 PWM 直行。丢线后沿最后偏差方向搜索 100 个周期
（500 ms），仍未捕获则输出零 PWM，同时继续读取灰度以便重新捕获。当前没有编码器
速度闭环、堵转检测或电流反馈，首次通电必须架空车轮并使用限流电源。

上述 `OpenLoopLineTracker` 参数和调试变量不属于当前 RaceController 入口。当前比赛
巡线参数分别由 `LineTracker`、`SquareLineTracker` 和 `HeadingHold` 配置维护。

详细接线边界、API 和验证记录见 `BSP/Drivers/L520Motor/README.md` 和
`MIGRATION_REPORT.md`。

### 灰度传感器接线逻辑

灰度传感器采用 3 根地址线加 1 根输出线的方式读取 8 路数据：

```text
AD2 AD1 AD0 -> 选择 0~7 号传感器通道
OUT         -> 输出当前通道的黑白线检测结果
```

代码读取流程：

```text
设置 AD0/AD1/AD2 -> delay_us(50) -> 读取 OUT -> 存入 sensor_values[i]
```

当前 `SENSOR_OUT_READ()` 带取反，含义是 OUT 低电平在软件中记为 1。若传感器模块或赛道黑白逻辑相反，优先检查 `BSP/grayscale_sensor/grayscale_sensor.h` 中的这个宏。

### 接线检查建议

- 所有外接模块必须与 MSPM0G3507 共地，尤其是电机驱动板和 OpenMV。
- UART 连接需要交叉：MSP TX 接对方 RX，MSP RX 接对方 TX。
- OLED I2C 地址当前按 `0x3C` 编写，若屏幕地址不同，需要改 OLED 驱动中的地址参数。
- I2C SDA/SCL 需要上拉；如果 OLED 模块板载上拉不足，可能出现初始化失败或显示花屏。
- MPU6050 的 PA0/PA1 软件 I2C 必须使用到 3.3 V 的外部上拉，禁止接 5 V 上拉。
- 电机驱动板串口必须与 MSP UART1 保持 115200 bps、8N1。
- OpenMV 端若只使用当前距离接收功能，发送简单文本距离即可，不要混用完整 `$...#` 协议帧。
- 蓝牙使用UART2：PA21 TX接模块RXD、PA22 RX接模块TXD，9600 bps、8N1，并确认模块串口逻辑电平兼容3.3 V。

## 软件目录结构

```text
EightWayTrack/
├── empty.c                         # 当前入口：RaceController比赛状态机
├── empty.syscfg                    # SysConfig 硬件配置
├── README.md                       # 当前项目说明文档
├── BSP/
│   ├── delay.c/.h                  # 微秒/毫秒延时
│   ├── usart.c/.h                  # UART0 调试串口与 printf 重定向
│   ├── iic_driver.c/.h             # I2C 读写封装
│   ├── scheduler.c/.h              # 轻量任务调度器，当前未接入 main
│   ├── grayscale_sensor/           # 8 路灰度传感器读取
│   ├── Eight_Tracking/             # 巡线算法和 PID 相关代码
│   ├── Motor/                      # 电机协议、运动控制、视觉动作函数
│   ├── Drivers/Bluetooth/          # WHEELTEC APP蓝牙公共API和队列
│   ├── Drivers/L520Motor/           # L520有符号PWM安全策略和迁移文档
│   ├── Portable/BluetoothLink/     # 主从PING/ACK连接确认和超时
│   ├── Portable/BluetoothProtocol/ # 可移植命令解析、超时和遥测格式
│   ├── Portable/OpenLoopLineTracker/ # 当前启用的纯开环差速循迹逻辑
│   ├── OLED/                       # SSD1306 OLED 驱动和字库
│   └── openmv/                     # OpenMV 串口接收和完整视觉协议解析
├── plan_md/                        # 项目分析、专项实现计划、问题报告等维护资料
└── Debug/                          # CCS 生成的编译产物
```

## 主程序运行流程

当前 `empty.c` 中的初始化顺序：

1. `SYSCFG_DL_init()` 初始化现有生成配置，随后调用 `RaceController_Init()`。
2. RaceController 初始化时间、灰度、按键、OLED、蜂鸣器、MPU和开环底盘。
3. 5秒选择窗口内，K1选择目标圈数，K2选择运行模式，车辆保持停车和失能。
4. 进入 `RACE_STATE_RUNNING` 前检查 MPU/控制器状态并使能 ChassisDrive。
5. 主循环调用 `RaceController_Loop()`，在完成或故障时停车并失能底盘。

主循环数据流：

```text
while (1)
  ├── Attitude_Task()                          # 100 Hz轮询DMP FIFO
  └── RaceController状态任务
      └── RUNNING
          ├── RaceLapTracker_Update(yaw)       # 两种模式统一判圈
          ├── Grayscale_Sensor_Read_All()
          ├── K2=0: LineWalking()
          ├── K2=1: LineWalking + SquareLineTracker # 灰度直边 + MPU直角转向
          ├── K2=2: HeadingHold_Update()       # MPU定航向直行
          └── OLED显示 TRACKING/TURNING/HEADING
```

核心数据链路：

```text
灰度传感器 -> g_sensor_data[8] -> LineWalking()
           -> PID_IR_Calc(err) -> ChassisDrive_SetMotion()
           -> DifferentialDrive -> L520Motor -> 双路开环PWM

OpenMV -> UART3 RX ISR -> openmv_distance / openmv_new_data
       -> 独立视觉数据接口（不进入电机速度控制）
```

## 核心模块说明

### 灰度传感器

位置：`BSP/Drivers/GrayscaleSensor/`

- `Grayscale_Sensor_Read_All(uint16_t* sensor_values)`：依次读取 8 个通道。
- `Grayscale_Sensor_Read_Single(uint8_t channel)`：读取指定单通道。
- `bsp_port_grayscale_read_out()`：定义 OUT 引脚电平与黑白线的关系。

当前端口带取反，含义是 OUT 低电平返回 `1=黑线`。新开环循迹模块与该约定一致。

### 巡线控制

位置：`BSP/Portable/OpenLoopLineTracker/`

- `OpenLoopLineTracker_Update()`：把 8 路二值灰度转换为左右标准化命令。
- `open_loop_line_tracker_config.h`：控制周期、P/D参数、命令限幅、丢线搜索和
  传感器顺序；模块不包含任何电机或MSPM0依赖。
- `BasicLineFollower`：管理待机、运行、路口、寻线、丢线和驱动故障状态。
- `DifferentialDrive`：提供通用启停和左右permille输出，当前后端适配L520。
- `ChassisDrive`：为 CarCore/LineTracker/RaceController 保留原前进/转向混合语义，
  并提供显式使能和故障锁存。
- 当前 RaceController 在圆弧模式和正方形直线段调用 `LineWalking()` / `PID_IR_Calc()`。

### 电机运动控制

当前双路开环链路：

- `BSP/Portable/ChassisDrive`：前进/转向混合、使能和故障策略。
- `BSP/Portable/DifferentialDrive`：左右轮千分比命令。
- `BSP/Drivers/L520Motor`：双路有符号 PWM、方向和换向保护。

`ChassisDrive_SetMotion(forward, turn)` 保留旧底盘数值公式，将左右轮限制到
`-1000..1000` 后交给 DifferentialDrive。旧 `MotorBoard` UART 模块及
`Motion_Car_Control()` 仅供尚未迁移的 OpenMV 视觉动作使用。

### OpenMV

位置：`BSP/openmv/`

保留的 `bsp_openmv_usart.c` 提供以下简单距离解析格式，但当前编码器测试入口不调用它：

- 支持 `15\n`
- 支持 `D:15\n`
- 支持 `distance=15\n`
- 支持带单位的简单文本，例如 `15cm\n`

解析结果：

- `openmv_distance`：最近一次距离，单位 cm。
- `openmv_new_data`：新数据标志，由主循环消费。

`yb_protocol.c` 是完整视觉协议解析框架，包含二维码、AprilTag、人脸、人体、手势、OCR、路标、障碍等 ID 的处理入口。但当前 `Car_Auto_Drive = 0`，主循环也没有调用 `Pto_Loop()`，因此完整视觉协议动作不在当前实际运行链路中。

### OLED

位置：`BSP/Drivers/OLED_SSD1306/`

OLED 使用 I2C1，但当前纯开环循迹入口不初始化或刷新 OLED，以免阻塞 I2C 传输
影响 5 ms 灰度控制周期。以下内容仅在其他入口启用 RaceController 时适用。

RaceController 被其他入口启用时显示：

```text
TRACKING：普通循迹
TURNING：正方形路口150 ms前探或MPU原地转弯
HEADING：MPU6050定航向直行
```

运行状态文字采用增量刷新，每10 ms最多写一个变化字符；状态稳定时不执行 OLED
I2C 写入。选择、完成和故障页面只在车辆不循迹时一次性绘制。

### 定航向直行

位置：`BSP/Portable/HeadingHold/`

K2选择值为2时，HeadingHold内部通过 `Attitude_GetLatest()` 获取最新yaw，以进入
模式时的方向加 `HEADING_HOLD_TARGET_OFFSET_DEG` 作为目标。模块自行管理固定前进
速度、PID、死区、转向限幅、控制周期、输出方向和MPU超时，所有参数只在
`heading_hold_config.h` 中修改。该模式不读取灰度、不使用OpenMV距离数据且不判圈，
会持续运行到系统复位。

### 独立 MPU6050 Mahony 姿态模块

位置：`BSP/Portable/MPU6050Mahony/`

该模块绕过 DMP，以100 Hz一次性读取14字节加速度、温度和陀螺原始数据，完成
启动静止零偏校准和 Mahony 六轴融合。输出包含归一化四元数、roll、pitch、相对
yaw和毫秒时间戳。全部可调参数及传感器到车体的有符号轴映射都位于
`mpu6050_mahony_config.h`。

模块复用 PA0/PA1 软件 I2C，不使用新的中断或 DMA，也不要求更改 SysConfig。
调用初始化前必须先启动 `bsp_port_time` 的1 ms时基，初始化期间车辆必须静止约
2秒。Mahony与现有DMP会配置同一颗MPU6050，因此调用
`MPU6050Mahony_Init()` 的应用不得调用 `Attitude_Init()` 或其他DMP初始化接口。
当前 RaceController 继续使用DMP，没有接入此模块。

```c
#include "BSP/Portable/MPU6050Mahony/mpu6050_mahony.h"

MPU6050MahonySample sample;

if (MPU6050Mahony_Init() == MPU6050_MAHONY_STATUS_OK) {
    for (;;) {
        MPU6050Mahony_Task();
        if (MPU6050Mahony_GetLatest(&sample)) {
            /* Consume sample.roll_deg, sample.pitch_deg and relative yaw. */
        }
    }
}
```

MPU6050没有磁力计，Mahony只能抑制roll/pitch漂移，无法从重力观测yaw。启动校准
可降低短时yaw漂移，但输出不能作为绝对罗盘航向。

### 独立 YbImu I2C 驱动

位置：`BSP/Drivers/YbImu/`

该驱动读取外部 YbImu 模块已经融合完成的加速度、角速度、磁场、四元数、欧拉角
和气压数据，并保留源工程的 `IMU_I2C_*` 读取、命令和校准接口。YbImu 地址为
`0x23`，与地址为 `0x68` 的 MPU6050 共用 PA0/PA1 软件 I2C。端口层使用开漏
“拉低/释放”方式，但保留地址、寄存器、读地址及写数据阶段的细分 NACK 错误码。

该模块没有接入 `car_system_init()`、`car_system_loop()`、RaceController 或 Attitude；
应用必须在非中断上下文主动调用，并保证调用期间没有 MPU6050 总线事务。磁力计
校准保留源实现的无限等待行为，`IMU_I2C_ReadAll()` 也仍是六次非原子读取。

```c
#include "BSP/Drivers/YbImu/imu_i2c_driver.h"

imu_measurement_t sample;

if (IMU_I2C_ReadAll(&sample) == 0) {
    /* sample.euler[] 实际为角度；sample.quat[] 为模块输出四元数。 */
}
```

详细接线、API兼容限制和测试边界见 `BSP/Drivers/YbImu/README.md`。

## 通信协议说明

### 电机驱动板协议

主控与电机驱动板通过 UART1 通信，常用帧格式为 ASCII 文本：

| 方向 | 指令 | 格式 | 说明 |
| --- | --- | --- | --- |
| 主控 -> 驱动板 | 电机类型 | `$mtype:N#` | 设置电机型号 |
| 主控 -> 驱动板 | 电机死区 | `$deadzone:N#` | 设置死区 |
| 主控 -> 驱动板 | 磁环线数 | `$mline:N#` | 设置编码器磁环线 |
| 主控 -> 驱动板 | 减速比 | `$mphase:N#` | 设置减速比 |
| 主控 -> 驱动板 | 轮径 | `$wdiameter:F#` | 设置轮子直径 |
| 主控 -> 驱动板 | 电机 PID | `$mpid:P,I,D#` | 设置驱动板内部 PID |
| 主控 -> 驱动板 | 数据上传开关 | `$upload:A,T,S#` | 请求总编码器、10ms 编码器、速度 |
| 主控 -> 驱动板 | 速度控制 | `$spd:M1,M2,M3,M4#` | 设置四轮目标速度 |
| 主控 -> 驱动板 | PWM 控制 | `$pwm:M1,M2,M3,M4#` | 设置四轮 PWM |
| 驱动板 -> 主控 | 总编码器 | `$MAll:v1,v2,v3,v4#` | 解析到 `Encoder_Now[4]` |
| 驱动板 -> 主控 | 10ms 编码器 | `$MTEP:v1,v2,v3,v4#` | 解析到 `Encoder_Offset[4]` |
| 驱动板 -> 主控 | 速度 | `$MSPD:v1,v2,v3,v4#` | 解析到 `g_Speed[4]` |

### OpenMV 距离文本

当前 UART3 简化接收逻辑只取一行中的数字距离，不解析完整 `$...#` 协议帧。推荐 OpenMV 端发送：

```text
15\n
D:15\n
distance=15\n
```

收到新距离后，解析器更新 `openmv_distance` 并置位 `openmv_new_data`；当前主流程
不消费该数据，也不会修改巡线速度。其他视觉功能可独立读取这些接口。

## 常用调参位置

| 文件 | 参数 / 函数 | 作用 |
| --- | --- | --- |
| `open_loop_line_tracker_config.h` | `OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE` | 基础命令225，对应当前720/3200 counts |
| `open_loop_line_tracker_config.h` | `OPEN_LOOP_LINE_KP/KD_PERMILLE` | 灰度误差的P/D差速增益 |
| `open_loop_line_tracker_config.h` | `OPEN_LOOP_LINE_SENSOR_0_IS_LEFT` | 通道0是否为最左传感器 |
| `differential_drive.c` | `DIFFERENTIAL_DRIVE_MOTOR_A_IS_LEFT` | L520电机A是否为左侧输出 |
| `bsp_port_config.h` | `BSP_L520_MOTOR_POLARITY_A/B` | 两路正向 PWM 的电气方向 |

## 编译与烧录说明

1. 使用 TI CCS / CCS Theia 打开本工程目录。
2. 确认 `empty.syscfg` 中外设配置与实际接线一致。
3. 编译 Debug 配置。
4. 连接 MSPM0G3507 调试器并烧录运行。
5. 架空车轮，在 CCS Expressions 中观察 `g_open_loop_line_sensors`、
   `g_open_loop_line_status` 和 `g_open_loop_oled_available`。

当前工程目录下已有 `Debug/` 编译产物，例如 `.out`、`.hex`、`.map`，但后续修改代码后应重新编译生成。

## 已知问题与维护建议

- 当前 `Car_Auto_Drive = 0`，完整 OpenMV 协议模式未启用；若要启用，应在主循环中接入 `Pto_Loop()` 并确认 `yb_protocol.c` 的协议帧来源。
- `bsp_openmv_usart.c` 当前只解析简单距离文本，不适合直接接收完整 `$...#` 多字段视觉协议。
- 保留的旧 `LineWalking()` 中存在阻塞延时，但当前 `empty.c` 不调用该路径。
- 保留的旧巡线 PID 中 `KI = 0`；当前开环循迹不使用该 PID。
- OLED 驱动提供 `OLED_InitChecked()`、`OLED_ClearChecked()` 和
  `OLED_ShowStrChecked()`。实时控制入口应检查返回值、失败后停止刷新，并采用
  增量字符更新，避免整屏阻塞写影响控制循环。
- MPU6050 使用六轴 DMP，yaw 为相对航向且会漂移；安装方向需校准 `gyro_orientation`。
- 独立 Mahony 实现在 `BSP/Portable/MPU6050Mahony/`。全部采样率、量程、
  校准阈值、增益和轴映射均集中在 `mpu6050_mahony_config.h`；当前
  RaceController 不调用它，且它不能与 DMP 姿态模块同时初始化或运行。
- YbImu 与 MPU6050 共用 PA0/PA1，但没有总线互斥或自动调度。调用者必须串行访问；
  磁力计校准可能无限阻塞，零长度读取是禁止调用的源兼容危险路径。
- `scheduler.c` 已实现但未启用。如后续要拆分任务周期，可以把灰度读取、电机反馈解析、OLED 刷新等逻辑迁移到调度器。
- `plan_md/` 中已有项目分析、问题报告和专项实施计划，维护前建议先阅读相关文档，避免重复排查。

## 参考文档

- `plan_md/EightWayTrack_项目分析.md`：项目结构、硬件连接、数据流和问题清单。
- `plan_md/EightWayTrack_功能审查报告.md`：功能审查记录。
- `plan_md/EightWayTrack_编译及功能问题报告.md`：编译与功能问题记录。
- `plan_md/OpenMV_MSPM0_通信实现方案.md`：OpenMV 与 MSPM0 通信方案。
- `plan_md/OLED显示速度_实施计划.md`：OLED 速度显示实现思路。
- `BSP/Drivers/Ultrasonic/迁移完成报告.md`：超声波避障功能说明和配置指南。
- `BSP/Drivers/MPU6050/MIGRATION_REPORT.md`：MPU6050 软件 I2C、DMP接口、资源和测试记录。
- `BSP/Drivers/YbImu/README.md`：YbImu 迁移映射、共线接线、兼容行为和验证边界。

---

## 超声波避障模式（可选功能）

> 当前状态：PB0/PB1 的超声波 GPIO 实例和 CarCore 超声波模式已移除。本节保留为
> 历史恢复参考；重新启用前必须人工恢复 SysConfig、生成文件和应用集成。

### 功能概述

项目已集成HC-SR04超声波测距模块驱动和简单避障逻辑，可通过修改编译宏切换到超声波避障模式。

**特性：**
- 测距范围：2-400cm
- 5次采样滤波
- 简单避障逻辑（后退+交替转向）

### 硬件连接

| HC-SR04引脚 | MSP430引脚 | 说明 |
|------------|-----------|------|
| VCC | 5V/3.3V | 供电（兼容3.3V版本） |
| GND | GND | 地 |
| TRIG | **PB0** | 触发信号输出 |
| ECHO | **PB1** | 回响信号输入 |

⚠️ **注意：** 标准HC-SR04的ECHO输出5V，可能损坏MSP430的3.3V IO口。建议使用3.3V兼容版本，或在ECHO引脚添加分压电阻（1kΩ+2kΩ）。

### SysConfig配置

**必须配置的外设：**

1. **GPIO配置**
   - PB0：输出模式，初始低电平（TRIG）
   - PB1：输入模式，无上下拉（ECHO）

2. **TIMG0配置（测距计时）**
   - Timer模式：Periodic（周期模式）
   - 时钟源：BUSCLK (32MHz)
   - 分频：32（得到1MHz）
   - 周期：1ms (LOAD=999)
   - 中断：使能LOAD中断

**详细配置步骤：** `BSP/Drivers/Ultrasonic/SYSCONFIG配置指南.md`

### 模式切换

在 `BSP/Portable/CarCore/car_core.c` 中修改：

```c
// 当前工作模式（修改此值切换模式）
#define CURRENT_CAR_MODE  CAR_MODE_ULTRASONIC_AVOID  // 超声波避障模式
// #define CURRENT_CAR_MODE  CAR_MODE_LINE_TRACKING   // 循迹模式（默认）
```

### 避障逻辑

```text
前方测距
  ↓
距离 ≤ 15cm？
  ├─ 是 → 停车 → 后退500ms → 停车 → 左转/右转400ms（交替）
  └─ 否 → 直行前进
```

### 参数调整

可调参数位于 `BSP/Port/MSPM0/bsp_port_config.h`：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `BSP_ULTRASONIC_TRIGGER_DISTANCE` | 15cm | 触发避障的距离 |
| `BSP_ULTRASONIC_FORWARD_SPEED` | 100mm/s | 前进速度 |
| `BSP_ULTRASONIC_BACKWARD_SPEED` | 150mm/s | 后退速度 |
| `BSP_ULTRASONIC_TURN_SPEED` | 200mm/s | 转弯速度 |
| `BSP_ULTRASONIC_BACKWARD_TIME` | 500ms | 后退持续时间 |
| `BSP_ULTRASONIC_TURN_TIME` | 400ms | 转弯持续时间 |

### 中断配置

超声波模式新增中断：

| 中断 | 用途 |
|------|------|
| `TIMG0_INT_IRQn` | 超声波测距Timer（1ms溢出） |

中断服务函数已添加到 `BSP/Port/MSPM0/bsp_irq_mspm0.c`。

### 代码结构

```text
BSP/
├── Drivers/Ultrasonic/
│   ├── ultrasonic.h                 # 驱动接口
│   ├── ultrasonic.c                 # 驱动实现
│   ├── SYSCONFIG配置指南.md        # SysConfig配置步骤
│   └── 迁移完成报告.md             # 完整使用说明
├── Port/MSPM0/
│   ├── bsp_port_ultrasonic.h/.c     # 硬件适配层
│   ├── bsp_port_config.h            # 配置宏定义
│   └── bsp_irq_mspm0.c              # 中断处理
└── Portable/CarCore/
    └── car_core.c                   # 主程序集成
```

### 测试方法

1. 完成SysConfig配置并生成代码
2. 编译项目
3. 连接HC-SR04超声波模块到PB0/PB1
4. 下载到MCU
5. 串口观察测距数据：
   ```c
   float dist = Hcsr04GetLength();
   printf("Distance: %.2f cm\r\n", dist);
   ```
6. 放置15cm处的障碍物，观察避障动作

### 故障排查

**测距返回0或异常值：**
- 检查TIMG0中断是否使能
- 检查PB0/PB1引脚配置
- 检查硬件连接

**小车不避障：**
- 检查触发距离参数
- 串口打印距离值确认测距正常
- 检查电机控制指令是否发送

**详细故障排查：** `BSP/Drivers/Ultrasonic/迁移完成报告.md`

### 注意事项

1. **循迹和避障互斥**：两种模式共用电机控制，只能选择一种运行
2. **阻塞延时**：避障逻辑使用阻塞延时，期间无法响应其他事件
3. **测距精度**：±2cm，受环境噪声影响

---

## 双舵机控制功能

### 功能概述

项目已集成双舵机PWM控制驱动，支持同时控制180°和270°两种舵机。采用硬件PWM生成标准舵机控制信号，CPU占用极低。

**特性：**
- 双通道独立控制（180° + 270° 舵机）
- 硬件PWM生成，50Hz标准频率
- 精确角度控制（500-2500μs脉宽范围）
- 0.1°级角度精度
- 初始化自动归中，避免启动抖动
- 无需中断支持，完全硬件驱动

### 硬件连接

| 舵机类型 | 信号引脚 | 供电 | 说明 |
|---------|---------|------|------|
| 180° 舵机 | PB8 (TIMA0_CCP0) | 外部5V | 通道0，角度范围0-180° |
| 270° 舵机 | PB9 (TIMA0_CCP1) | 外部5V | 通道1，角度范围0-270° |

⚠️ **重要注意事项：**
1. **外部供电必须**：舵机需要外部5V供电，不能使用MCU的3.3V供电（电流不足且电压不匹配）
2. **共地连接**：MCU GND必须与舵机电源GND连接，否则PWM信号无效
3. **信号线连接**：舵机信号线（通常为橙色或白色）连接到PB8/PB9
4. **电源线连接**：舵机电源线（红色）连接到外部5V，GND（黑色或棕色）连接到共地

**接线示意：**
```
MSPM0G3507          180° Servo          270° Servo
  PB8 ────────────── Signal ───────────────────────
  PB9 ──────────────────────────────── Signal
  GND ────────────── GND ──────────── GND
                     5V+ ←──────────── 5V+ ←─── 外部5V电源
```

### SysConfig配置

**TIMA0 PWM配置（已完成）：**

1. **Timer基本配置**
   - Timer实例：TIMA0
   - 模式：Periodic（周期模式）
   - PWM模式：启用
   - 时钟源：BUSCLK (32MHz)
   - 时钟分频：8 (CLOCK_DIVIDE_8)
   - 预分频：200 (prescale = 199+1)
   - 定时器周期：400 counts（20ms @ 20kHz）

2. **PWM通道配置**
   - Channel 0 (180° 舵机)：
     - 引脚：PB8 (TIMA0_CCP0)
     - 占空比：7.5% (1500μs中心位置)
     - 极性：反相 (inverted = true)
   - Channel 1 (270° 舵机)：
     - 引脚：PB9 (TIMA0_CCP1)
     - 占空比：6.75% (1350μs中心位置)
     - 极性：反相 (inverted = true)

**配置已完成，无需手动修改SysConfig**

### API使用示例

**基础使用：**

```c
#include "BSP/Drivers/Servo/servo.h"

int main(void)
{
    // 系统初始化
    SYSCFG_DL_init();
    
    // 初始化舵机（自动归中：180°舵机→90°，270°舵机→135°）
    Servo_Init();
    
    // 等待舵机稳定
    delay_ms(1000);
    
    while (1) {
        // 控制180°舵机
        Servo_SetAngle(0);      // 转到0°
        delay_ms(1000);
        Servo_SetAngle(90);     // 转到90°
        delay_ms(1000);
        Servo_SetAngle(180);    // 转到180°
        delay_ms(1000);
        
        // 控制270°舵机
        Servo270_SetAngle(0);   // 转到0°
        delay_ms(1000);
        Servo270_SetAngle(135); // 转到135°
        delay_ms(1000);
        Servo270_SetAngle(270); // 转到270°
        delay_ms(1000);
        
        // 读取当前角度
        uint8_t angle1 = Servo_GetAngle();
        uint16_t angle2 = Servo270_GetAngle();
        printf("Servo1: %d°, Servo2: %d°\r\n", angle1, angle2);
    }
}
```

**集成到主程序（可选）：**

如需在主程序中使用舵机，在`car_core.c`中添加：

```c
#include "../../Drivers/Servo/servo.h"

void car_system_init(void)
{
    // ... 现有初始化代码 ...
    
    // 舵机初始化
    Servo_Init();
    printf("Servo initialized\r\n");
}

void car_system_loop(void)
{
    // 根据需要控制舵机
    // 例如：超声波扫描、云台控制等
}
```

### API参考

**初始化函数：**
```c
void Servo_Init(void);  // 初始化舵机系统，自动归中
```

**180° 舵机控制：**
```c
void Servo_SetAngle(uint8_t angle);      // 设置角度（0-180°）
uint8_t Servo_GetAngle(void);            // 读取当前角度
```

**270° 舵机控制：**
```c
void Servo270_SetAngle(uint16_t angle);  // 设置角度（0-270°）
uint16_t Servo270_GetAngle(void);        // 读取当前角度
```

### 配置参数

可调参数位于 `BSP/Port/MSPM0/bsp_port_config.h`：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `BSP_USE_SERVO` | 1 | 使能舵机功能 |
| `BSP_SERVO1_MAX_ANGLE` | 180 | 180° 舵机最大角度 |
| `BSP_SERVO1_CENTER_ANGLE` | 90 | 180° 舵机中心角度 |
| `BSP_SERVO2_MAX_ANGLE` | 270 | 270° 舵机最大角度 |
| `BSP_SERVO2_CENTER_ANGLE` | 135 | 270° 舵机中心角度 |
| `BSP_SERVO_MIN_PULSE_US` | 500 | 最小脉宽（0°位置） |
| `BSP_SERVO_MAX_PULSE_US` | 2500 | 最大脉宽（180°/270°位置） |
| `BSP_SERVO_PWM_FREQ_HZ` | 50 | PWM频率 |

### 代码结构

```text
BSP/
├── Drivers/Servo/
│   ├── servo.h                      # 驱动接口（角度控制API）
│   ├── servo.c                      # 驱动实现（角度转换逻辑）
│   └── README.md                    # 详细使用文档
├── Port/MSPM0/
│   ├── bsp_port_servo.h/.c          # 硬件适配层（PWM控制）
│   └── bsp_port_config.h            # 配置宏定义
└── 配置文件/
    └── empty.syscfg                 # SysConfig PWM配置
```

### 脉宽与角度对应关系

| 角度 | 脉宽 | 占空比(20ms周期) | 说明 |
|------|------|------------------|------|
| 0° | 500μs | 2.5% | 最小角度位置 |
| 90° | 1500μs | 7.5% | 180° 舵机中心位置 |
| 135° | 1750μs | 8.75% | 270° 舵机中心位置 |
| 180° | 2500μs | 12.5% | 180° 舵机最大角度 |
| 270° | 2500μs | 12.5% | 270° 舵机最大角度 |

**计算公式：**
```
脉宽(μs) = 500 + (角度 / 最大角度) × 2000
```

### 测试方法

1. 完成硬件连接（外部5V供电+共地+信号线）
2. 编译并下载程序
3. 上电后观察舵机是否自动归中（90°和135°）
4. 使用示例代码测试角度控制
5. 用示波器测量PB8/PB9的PWM信号：
   - 频率：50Hz（20ms周期）
   - 脉宽范围：500-2500μs
   - 极性：正常高电平有效（因为inverted设置）

### 故障排查

**舵机不动作：**
- 检查外部5V供电是否正常
- 检查共地连接是否可靠
- 检查舵机信号线是否连接到正确引脚（PB8/PB9）
- 用示波器检查PWM信号是否输出

**舵机抖动：**
- 检查供电电流是否充足（单个舵机峰值电流可达1A）
- 检查供电滤波电容（建议100μF以上）
- 延长初始化后的稳定等待时间

**角度不准确：**
- 不同品牌舵机脉宽范围可能不同，调整`BSP_SERVO_MIN/MAX_PULSE_US`
- 检查舵机机械限位是否正常
- 校准舵机中心位置

**PWM信号异常：**
- 检查TIMA0配置是否正确
- 确认时钟树配置正确（32MHz BUSCLK）
- 检查SysConfig生成的代码

### 应用场景

- 机器人关节控制
- 云台（双轴）控制
- 智能车转向系统
- 摄像头方向调节
- 机械臂执行器
- 飞行器舵面控制

### 性能指标

| 指标 | 数值 |
|------|------|
| 角度精度 | ~0.1° |
| 响应时间 | 取决于舵机型号（通常60°/0.1s） |
| CPU占用 | 几乎为0（纯硬件PWM） |
| 内存占用 | 8字节（两个角度变量） |
| 代码大小 | ~0.5KB |

### 详细文档

完整使用文档和SysConfig配置指南请参考：
- `BSP/Drivers/Servo/README.md`：完整使用说明
- `BSP/Drivers/Servo/MIGRATION_REPORT.md`：迁移完成报告
4. **盲区**：< 2cm无法测量
5. **信号干扰**：超声波模块应远离电机和PWM线

---

## Four-Key GPIO Input（可选功能，待手动SysConfig）

### 功能概述

已迁移 `03_key` 示例中的按键输入读取功能，并按当前硬件扩展为四个自定义按键。当前目标工程只保留按键电平读取，不再控制 PB2 LED 输出。

当前 `BSP_USE_KEY_INPUT` 已设置为 `1`，因为 `empty.syscfg` 和生成文件中已经包含四个按键 GPIO 实例。

### 资源分配

| 信号 | MSPM0引脚 | 方向 | SysConfig实例 | 说明 |
| --- | --- | --- | --- | --- |
| K1 | PA2 | 输入 | `KEY_K1` | 内部下拉，主动高 |
| K2 | PB19 | 输入 | `KEY_K2` | 内部下拉，主动高 |
| K3 | PB20 | 输入 | `KEY_K3` | 内部下拉，主动高 |
| K4 | PA23 | 输入 | `KEY_K4` | 内部下拉，主动高 |

### 手动SysConfig配置请求

在 CCS / SysConfig 中打开 `empty.syscfg`，手动添加并生成：

1. 添加 GPIO 实例 `KEY_K1`：PORTA，PA2，输入，内部下拉，反相关闭。
2. 添加 GPIO 实例 `KEY_K2`：PORTB，PB19，输入，内部下拉，反相关闭。
3. 添加 GPIO 实例 `KEY_K3`：PORTB，PB20，输入，内部下拉，反相关闭。
4. 添加 GPIO 实例 `KEY_K4`：PORTA，PA23，输入，内部下拉，反相关闭。
5. 本功能保持轮询模式，不需要启用 NVIC 或添加 GPIO ISR。
6. 当前生成结果应确认 `ti_msp_dl_config.h` 中存在 `KEY_K1_PORT`、`KEY_K1_PIN_7_PIN`、`KEY_K2_PORT`、`KEY_K2_PIN_6_PIN`、`KEY_K3_PORT`、`KEY_K3_PIN_8_PIN`、`KEY_K4_PORT`、`KEY_K4_PIN_9_PIN`。
7. `BSP/Port/MSPM0/bsp_port_config.h` 中 `BSP_USE_KEY_INPUT` 应为 `1`。

### 代码结构

```text
BSP/
├── Drivers/Key/
│   ├── key.h
│   ├── key.c
│   └── MIGRATION_REPORT.md
├── Port/MSPM0/
│   ├── bsp_port_key.h
│   ├── bsp_port_key.c
│   └── bsp_port_config.h
└── Portable/CarCore/
    └── car_core.c
```

### 测试方法

1. 构建当前配置，确认 `BSP_USE_KEY_INPUT == 1` 时无编译错误。
2. 单独拉高 K1-K4，分别确认 `Key_IsPressed(KEY_ID_K1)` 到 `Key_IsPressed(KEY_ID_K4)` 返回 `true`。
3. 释放对应按键后，`Key_IsPressed()` 应回到 `false`。
4. 读取 `Key_ReadMask()`：bit0=K1，bit1=K2，bit2=K3，bit3=K4。

---

## Buzzer PWM Output（当前入口已启用）

### 功能概述

已迁移 BUZZER 示例中的 PWM 蜂鸣器驱动，提供开、关、翻转和比较值设置接口。
当前 SysConfig 已配置为 `TIMG12_CCP1/PB24`，`BSP_USE_BUZZER_PWM` 为 `1`；
当前 `empty.c` 不调用 `Buzzer_Init()` 或 `Buzzer_On()`，因此该资源只保留、不输出。

实际资源为：

| 项目 | 当前值 |
| --- | --- |
| PWM实例 | `BUZZER_INST` / `TIMG12` |
| PWM通道 | `GPIO_BUZZER_C1_IDX` / CCP1 |
| 输出引脚 | PB24 |
| 计数时钟 | 32MHz |
| 周期 | 13000 counts |
| 输出频率 | 约 2.46kHz |
| 开启比较值 | 390，约 3% 占空比 |
| 关闭比较值 | 0 |
| 中断 / DMA | 未使用 |

### API

```c
#include "BSP/Drivers/Buzzer/buzzer.h"

Buzzer_Init();
Buzzer_On();
Buzzer_Off();
Buzzer_Toggle();
Buzzer_SetCompare(30);
```

兼容源工程命名：`PWM_Buzzer_Init()`、`Buzzer_ON()`、`Buzzer_OFF()`、`Buzzer_Toggle()`。

### 手动SysConfig配置请求

当前已完成的 SysConfig 配置为：

1. DriverLib PWM 实例名：`BUZZER`。
2. TimerG 外设：`TIMG12`，不占用舵机使用的 `TIMA0`。
3. PWM通道：CCP1，生成宏 `GPIO_BUZZER_C1_IDX`。
4. 输出引脚：PB24。
5. PWM 模式：Edge-aligned up。
6. 时钟源：BUSCLK，计数时钟 32MHz。
7. 周期：13000 counts，初始比较值：0。
8. 不启用中断，不启用 DMA。

### 代码结构

```text
BSP/
├── Drivers/Buzzer/
│   ├── buzzer.h
│   ├── buzzer.c
│   └── MIGRATION_REPORT.md
├── Port/MSPM0/
│   ├── bsp_port_buzzer.h
│   ├── bsp_port_buzzer.c
│   └── bsp_port_config.h
└── Portable/CarCore/
    └── car_core.c
```

### 测试方法

1. 重新构建工程，确认 `BSP_USE_BUZZER_PWM == 1` 时无新增编译错误。
2. 调用 `Buzzer_On()`，用示波器确认 PB24 输出约 2.46kHz PWM。
3. 确认开启比较值为 `390 / 13000`，约 3% 占空比。
4. 调用 `Buzzer_Off()`，确认输出关闭。
5. 调用 `Buzzer_Toggle()`，确认状态可反复切换且舵机 PWM 不受影响。

## 大功率 MOSFET 驱动模块

该模块当前通过 `BSP_USE_MOSFET_DRIVER=0` 禁用。`empty.syscfg` 仍将 PB2 分配给
遗留的 TIMA1_CCP0 配置，因此端口层在禁用状态下保持为空操作。若以后恢复
MOSFET，必须先明确分配专用引脚并由用户完成 SysConfig 配置和生成。

```c
#include "BSP/Drivers/MosfetDriver/mosfet_driver.h"

(void)MosfetDriver_Init(); /* 默认关闭 */
(void)MosfetDriver_On();   /* 明确请求打开 */
(void)MosfetDriver_Off();  /* 关闭 */
```

迁移只提供安全开关 API，不会自动复制 STM32 例程每 5 秒通断负载的阻塞演示。
`MosfetDriver_IsOn()` 返回软件最后请求的状态，不是负载电流、过温或 MOSFET
故障反馈。接入真实负载前，必须用限流电源和小负载确认高电平导通、低电平关闭，
并根据负载验证保险/限流、散热以及感性负载的续流或 TVS 保护。

详细配置、接口映射和验证记录见
`BSP/Drivers/MosfetDriver/MIGRATION_REPORT.md`。

# RaceController race entry

The active application entry is `empty.c`, which initializes and continuously
runs `RaceController`. Direct encoder sampling and motor speed PI were removed;
motion uses the open-loop ChassisDrive/DifferentialDrive/L520 path. The retained
CarCore and BasicLineFollower modules are not called by the active entry.

The retained CarCore, LineTracker, and RaceController paths now use the portable
`ChassisDrive` facade over the same open-loop `DifferentialDrive`/L520 PWM
backend. ChassisDrive preserves the former forward/turn numeric mix, requires
explicit arming, and latches command failures into a stopped, disabled state.
These paths no longer initialize the MotorBoard UART, configure its PID, or
consume `$MSPD` feedback. The old MotorBoard module remains only for separate,
unmigrated OpenMV visual actions.

RaceController provides a five-second K1/K2 selection window, fault-enforced
line following, and MPU6050-only automatic lap detection. K1 selects `0..9`
target laps; zero leaves the vehicle stopped until reset for arc and square
modes. K2 cycles through the existing arc tracker (`0`), square tracker (`1`),
and MPU heading hold (`2`). Heading hold ignores the lap count and runs until
reset, obtaining yaw internally through `Attitude_GetLatest()`. Square mode
uses the existing `LineWalking()` on straight segments. It samples all eight
grayscale inputs throughout tracking, approach, and turning, while only the MPU
command controls the motors during approach and pivot. Two consecutive samples
with at least four black inputs among the left five (`sensor[0]` through
`sensor[4]`) trigger a 150 ms straight approach at the captured line speed,
followed by an MPU yaw PID pivot toward current yaw +90 degrees. A yaw error
strictly below 10 degrees completes the turn, emits one zero-speed command, and
restores grayscale direction control on the next loop; a two-second timeout
stops the vehicle and enters a fault.
During a race the OLED shows `TRACKING`, `TURNING`, or `HEADING`. The 150 ms straight
approach and the MPU square turn both map to `TURNING`; all other running
diagnostics are omitted. The label is staged in RAM and only one changed
character is sent every 10 ms after motion control, so a stable state generates
no OLED I2C traffic inside the 5 ms line-control path.

At the start of each lap, the current yaw is treated as software zero. Wrapped
signed yaw increments are accumulated, so clockwise motion approaches `-360`
degrees and counter-clockwise motion approaches `+360` degrees. A lap is
detected when the absolute signed total is between 340 and 380 degrees and the
wrapped heading is within the mode tolerance: 15 degrees for arc mode and five
degrees for square mode. Square mode latches the lap event and commits it only
after the current 90-degree turn completes. The tracker is then reset at the
current heading for the next lap. Both track modes use this same lap and
automatic-stop rule; square corner events are diagnostic only.

RaceController does not read total encoders, integrate distance/position, or
raise encoder timeout faults. Motion is open-loop PWM through ChassisDrive;
the legacy MotorBoard speed feedback is not initialized or parsed. MPU-only detection assumes that each closed lap
has a stable net heading change near `+360` or `-360` degrees; it cannot prove
physical return to the start position on a zero-net-turn or self-crossing path.

The detailed control flow is documented in
`BSP/Portable/RaceController/RaceController_FLOWCHART.md`.
The reusable component APIs and examples are documented in
`BSP/Portable/RaceController/README.md`.

The public BSP function catalog is maintained in `BSP_API_INDEX.md`.

## TM1650 数码管驱动

已加入 driver-only 的 TM1650 四位数码管 API、参数校验和主机测试，没有接入
RaceController 或主循环。用户最终确认并生成 SCL=PA9、SDA=PA8，端口使用 GPIO
软件两线时序，分别检查地址和数据 ACK，并提供 9 个 SCL 脉冲的卡总线恢复以及忙
状态检测。应用必须先调用 `TM1650_Init()`，再调用显示 API。

当前 SysConfig 生成代码把 PA8/PA9 初始化为输出高；`TM1650_Init()` 会先禁用输出、
清零锁存器，再用“只拉低或释放”的方式工作。由于本模块不自动初始化，接线后应由
应用在适当的前台初始化阶段尽早调用该函数。两线需要上拉到 3.3 V，不能上拉到 5 V。

人工配置、接线和当前验证状态见
`BSP/Drivers/TM1650/SYSCONFIG_GUIDE.md` 与
`BSP/Drivers/TM1650/MIGRATION_REPORT.md`。
