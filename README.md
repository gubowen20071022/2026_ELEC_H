# MSPM0G3507 车载平衡滚球系统固件说明

本文档对应当前工程的实际代码和实际链接目标。当前 `empty.c` 已临时切换为 42 步进
电机闭环功能测试，整车 ARC 控制模块仍保留在工程中，但入口暂不调用它：

1. 上电后初始化 STEP/DIR/ENA、TIMG8 QEI 和步进闭环，并把当前位置设为软件零点。
2. 闭环运动到 `+5 deg`；当前默认把编码器正方向视为机械顺时针。
3. 到位后保持 1 秒，再闭环返回 `0 deg`，即逆时针运动 5 度。
4. 回零到位后停止闭环、关闭步进驱动使能，并进入一次性完成状态。
5. CCS Watch 可观察 `g_stepper_test_state` 和 `g_stepper_test_fault`。

必须始终记住以下约定：

- 灰度逻辑值：`0 = 黑色，1 = 白色`。
- 电机和转向命令使用千分比：`1000 = 100%`，但当前正常运行上限为 80%。
- OLED 计时从按下 K1 开始，因此包含启动前的 0.5 s 等待。
- 编码器只统计每个电机 A 相的上升沿，B 相只用于判断方向。
- 当前功能测试不初始化 OLED、灰度、直流电机、MPU6050 或 ARC 整车控制器。

---

## 1. 建议的阅读顺序

如果是第一次阅读工程，建议按下面顺序查看：

1. `empty.c`：当前步进电机 5 度往返功能测试入口和状态机。
2. `BSP/Portable/RaceController/race_controller.c`：保留的整车状态机，当前入口不调用。
3. `BSP/Portable/LineTracker/arc_line_tracker.c`：起点/终点黑条识别。
4. `BSP/Portable/LineTracker/app_irtracking.c`：八路灰度循迹 PID。
5. `BSP/Portable/VehicleMotion/`：速度规划、编码器里程、速度闭环和滚球平衡前馈。
6. `BSP/Portable/ChassisDrive/`：把“前进+转向”混合成左右轮命令。
7. `BSP/Portable/DifferentialDrive/`：把左右轮千分比转换为电机 PWM。
8. `BSP/Drivers/L520Motor/`：双电机启停、换向保护和短刹。
9. `BSP/Port/MSPM0/`：MSPM0 的 GPIO、PWM、定时器和中断实现。
10. `BSP/Drivers/StepperEncoder/` 和 `BSP/Portable/StepperClosedLoop/`：42 步进电机
    的 TIMG8 QEI 反馈和分段闭环控制。
11. `empty.syscfg`：引脚、定时器、UART 和 I2C 的硬件配置源文件。

不要直接修改 `Debug/syscfg/` 中的文件。它们由 `empty.syscfg` 自动生成，重新生成
SysConfig 后会被覆盖。

---

## 2. 软件分层和数据流

```mermaid
flowchart TD
    A["empty.c<br/>程序入口"] --> B["RaceController<br/>状态机与调度"]
    B --> C["ArcLineTracker<br/>起终点黑条"]
    B --> D["LineWalkingAtSpeed<br/>循迹 PID"]
    B --> E["RaceMotionProfile<br/>目标速度"]
    B --> F["VehicleOdometry<br/>实际距离/速度"]
    E --> G["VehicleSpeedController<br/>速度 PI"]
    F --> G
    D --> H["ChassisDrive<br/>前进+转向混合"]
    G --> D
    H --> I["DifferentialDrive<br/>左右轮命令"]
    I --> J["L520Motor<br/>TB6612 驱动"]
    J --> K["MSPM0 Port<br/>PWM/GPIO"]
    B --> L["RaceControllerUI<br/>OLED 后台刷新"]
    B --> M["MPU6050<br/>纵向原始加速度"]
    M --> N["BallBalanceFeedforward<br/>零偏/滤波/杆端补偿"]
    N --> L
```

两条控制链同时运行：

- 循迹链每 10 ms 执行一次：灰度读取 → 黑条判断 → 循迹误差 → 转向 PID → 左右轮输出。
- 速度链每 50 ms 执行一次：编码器计数 → 里程/速度 → 分段目标速度 → 速度 PI → 更新前进命令。

速度链只更新 `forward_command`，下一次循迹时再把这个前进命令和转向 PID 输出合成，
因此速度控制不会覆盖循迹转向。

---

## 3. 主状态机

```mermaid
stateDiagram-v2
    [*] --> WAIT_START
    WAIT_START --> START_DELAY: K1 先松开后按下
    START_DELAY --> RUNNING: 500 ms 到
    RUNNING --> BRAKING: 终点黑条 / 安全条件
    RUNNING --> FAULT: 电机控制失败
    BRAKING --> FINISHED: 短刹保持 250 ms
    FAULT --> FAULT
    FINISHED --> FINISHED
```

| 状态 | OLED 状态文字 | 小车行为 |
|---|---|---|
| `RACE_STATE_WAIT_START` | `WAIT K1` | 驱动关闭，计时为 0 |
| `RACE_STATE_START_DELAY` | `START DELAY` | 已开始计时，小车等待 500 ms；MPU6050 继续静止零偏校准 |
| `RACE_STATE_RUNNING` | `ARC RUN` | 编码器测速、速度规划、灰度循迹和加速度前馈显示运行 |
| `RACE_STATE_BRAKING` | `FINISH BRAKE` | TB6612 立即短刹，时间被冻结 |
| `RACE_STATE_FINISHED` | `FINISHED` | PWM 停止、STBY 拉低，保持完成 |
| `RACE_STATE_FAULT` | 错误文字 | 短刹后关闭驱动 |

MPU6050 或步进电机初始化失败只打印警告，不阻止 ARC 小车启动；MPU6050 失败时
OLED 显示 `AX:MPU ERROR`。编码器、编码器采样定时器或底盘驱动初始化失败会进入
`MOTOR ERROR`。

---

## 4. 当前硬件引脚

以下引脚来自当前 `empty.syscfg` 和编码器端口代码。

### 4.1 TB6612 和直流电机

| 信号 | MSPM0 引脚 | 作用 |
|---|---:|---|
| PWMA | PB2 / TIMA1 CCP0 | 电机 A PWM |
| PWMB | PB3 / TIMA1 CCP1 | 电机 B PWM |
| AIN1 | PA7 | 电机 A 方向 |
| AIN2 | PA18 | 电机 A 方向 |
| BIN1 | PA24 | 电机 B 方向 |
| BIN2 | PA27 | 电机 B 方向 |
| STBY | PB18 | TB6612 总使能，高电平运行 |

代码目录仍叫 `L520Motor`，这是历史命名；当前实际端口和接线是 TB6612。

### 4.2 MG513 霍尔编码器

| 信号 | MSPM0 引脚 | 中断方式 |
|---|---:|---|
| E1A / 左轮 A 相 | PB19 | 上升沿中断 |
| E1B / 左轮 B 相 | PA21 | 普通输入，判断方向 |
| E2A / 右轮 A 相 | PA22 | 上升沿中断 |
| E2B / 右轮 B 相 | PB20 | 普通输入，判断方向 |

编码器应使用 3.3 V 逻辑电平。GPIOA/GPIOB 编码器中断优先级为 1。

### 4.3 八路灰度传感器

传感器使用三根地址线选择 X1～X8，共用一个数字输出。

| 信号 | MSPM0 引脚 |
|---|---:|
| AD0 | PA17 |
| AD1 | PA14 |
| AD2 | PA13 |
| OUT | PA12 |

### 4.4 其他模块

| 模块 | 信号 | MSPM0 引脚/外设 |
|---|---|---|
| K1 | 按键输入 | PA2，运行时配置为内部上拉、低电平有效 |
| OLED | SDA / SCL | PA16 / PA15，硬件 I2C1，400 kHz |
| MPU6050 | SDA / SCL | PB9 / PB8，软件 I2C；以当前生成名称为准 |
| 42 步进电机 | PUL | PB6 / TIMG6 CCP0，高电平有效 |
| 42 步进电机 | ENA | PA28，低电平使能，高电平禁用 |
| 42 步进电机 | DIR | PB7 |
| 42 步进编码器 | A / QEI PHA | PA1 / TIMG8 CCP0 |
| 42 步进编码器 | B / QEI PHB | PA0 / TIMG8 CCP1 |
| 42 步进编码器 | PWM 诊断 | PA31 / TIMG7 CCP1，组合捕获 |
| 42 步进编码器 | Z 诊断 | PA8，上升沿 GPIO 中断 |
| OpenMV/K230 | RX / TX | PA25 / PA26，UART3，115200 |
| 调试串口 | RX / TX | PA11 / PA10，UART0，115200 |

注意：`empty.syscfg` 中 K1 的静态配置显示为下拉，但
`bsp_port_key_init()` 会在运行时重新配置为上拉。因此当前实际逻辑是按下接地、
低电平有效。

---

## 5. 所有主要可调参数

本节优先列出真正影响当前 ARC 小车运行的参数。修改参数时应同时阅读“相互约束”
一栏，避免只改一个值导致速度、距离或安全条件互相冲突。

### 5.1 整车调度和安全参数

文件：`BSP/Portable/RaceController/race_controller_config.h`

| 参数 | 当前值 | 实际作用 | 调整建议 |
|---|---:|---|---|
| `RACE_START_DELAY_MS` | 500 ms | K1 后等待时间；OLED 计时包含它 | 修改总显示时间时必须扣除该时间 |
| `RACE_LINE_PERIOD_MS` | 10 ms | 循迹和终点检测周期 | 越小响应越快，但灰度读取和 CPU 负载增加 |
| `RACE_ENCODER_SAMPLE_PERIOD_MS` | 50 ms | 当前仅是说明宏，运行代码没有直接读取 | 实际周期必须在 `empty.syscfg` 的 `ENCODER_SAMPLE_TIMER` 修改 |
| `RACE_STARTUP_FORWARD_COMMAND` | 300 | 刚进入 `RUNNING`、第一次速度采样前使用的前进千分比 | 太小可能起步不动，太大可能起步冲击 |
| `RACE_DISPLAY_PERIOD_MS` | 100 ms | 更新时间、距离、速度、加速度和步进建议 | 对应 0.1 s 显示精度 |
| `RACE_FAST_BRAKE_HOLD_MS` | 250 ms | 命中终点后的短刹保持时间 | 太短可能刹不住，太长会增加堵转电流时间 |
| `RACE_SAFETY_TIMEOUT_MS` | 35000 ms | 从真正开始运动算起的最大运行时间 | 必须大于 `RACE_MOTION_TOTAL_TIME_MS` |
| `RACE_SAFETY_DISTANCE_M` | 6.80 m | 最大允许累计里程 | 必须大于赛道 6.14 m，又不能大得失去保护意义 |
| `RACE_FINISH_SEARCH_SPEED_MPS` | 0.08 m/s | 到 6.14 m 或规划时间结束但没读到黑条时的搜索速度 | 太小可能克服不了静摩擦，太大可能冲过终点 |

真实编码器采样周期位于 `empty.syscfg`：

```text
ENCODER_SAMPLE_TIMER = 50 ms
```

它使用 TIMG0 硬件定时中断。`bsp_port_encoder_sample_timer.c` 只累计定时器 tick，
主循环再取走 tick 并计算速度，不在中断中做浮点计算。

### 5.2 6.14 m、约 28 s 的速度规划

文件：`BSP/Portable/VehicleMotion/race_motion_profile.h`

| 参数 | 当前值 | 含义 |
|---|---:|---|
| `RACE_MOTION_TRACK_LENGTH_M` | 6.14 m | 规划总里程 |
| `RACE_MOTION_ACCEL_DISTANCE_M` | 1.50 m | 匀加速段长度 |
| `RACE_MOTION_CRUISE_DISTANCE_M` | 3.14 m | 匀速段长度；当前主要用于参数说明和测试 |
| `RACE_MOTION_DECEL_START_M` | 4.64 m | 匀减速开始位置，等于 1.50 + 3.14 |
| `RACE_MOTION_TOTAL_TIME_MS` | 27500 ms | 真正运动的规划时间，不包含 K1 后 500 ms |
| `RACE_MOTION_CRUISE_SPEED_MPS` | 0.3323636 m/s | 匀速段目标速度 |
| `RACE_MOTION_ACCELERATION_MPS2` | 0.03682186 m/s² | 加速和减速的绝对加速度 |
| `RACE_MOTION_START_SPEED_MPS` | 0.01 m/s | 零里程时提供非零速度目标，触发起步 PWM |

当前理论分段时间：

| 分段 | 距离 | 目标 | 理论时间 |
|---|---:|---:|---:|
| 匀加速 | 0～1.50 m | 0 → 0.33236 m/s | 约 9.026 s |
| 匀速 | 1.50～4.64 m | 0.33236 m/s | 约 9.447 s |
| 匀减速 | 4.64～6.14 m | 0.33236 → 0 m/s | 约 9.026 s |
| 合计运动 | 6.14 m |  | 27.5 s |
| K1 后总显示时间 |  | 再加 0.5 s | 约 28.0 s |

速度规划按里程计算：

```text
加速段：v = sqrt(2 × a × 已行驶距离)
减速段：v = sqrt(2 × a × 剩余距离)
```

若加速和减速距离相同，并且要修改总显示时间，可按下面顺序计算：

```text
运动时间 = 目标显示时间 - RACE_START_DELAY_MS / 1000
匀速速度 = (2×加速距离 + 匀速距离 + 2×减速距离) / 运动时间
加速度   = 匀速速度² / (2×加速距离)
减速起点 = 加速距离 + 匀速距离
```

当前值代入后：

```text
v = (2×1.5 + 3.14 + 2×1.5) / 27.5
  = 9.14 / 27.5
  = 0.3323636 m/s

a = v² / (2×1.5)
  = 0.03682186 m/s²
```

修改规划时必须保持：

```text
加速距离 + 匀速距离 + 减速距离 = 总里程
RACE_MOTION_DECEL_START_M = 加速距离 + 匀速距离
RACE_SAFETY_TIMEOUT_MS > RACE_MOTION_TOTAL_TIME_MS
RACE_SAFETY_DISTANCE_M > RACE_MOTION_TRACK_LENGTH_M
```

### 5.3 实际速度闭环参数

文件：`BSP/Portable/VehicleMotion/vehicle_speed_controller.c` 和
`vehicle_speed_controller.h`

| 参数 | 当前值 | 作用 | 调大后的典型表现 |
|---|---:|---|---|
| `VEHICLE_NO_LOAD_WHEEL_SPEED_MPS` | 1.25925504 m/s | 速度前馈基准，由 370 rpm 和轮周长计算 | 相同目标速度对应的基础 PWM 变小 |
| `VEHICLE_SPEED_KP` | 260 | 速度比例增益 | 追速更快，过大时 PWM 抖动 |
| `VEHICLE_SPEED_KI` | 80 | 速度积分增益 | 更快消除长期速度偏差，过大时超调 |
| `VEHICLE_SPEED_INTEGRAL_LIMIT` | 1.0 | 积分限幅 | 允许更强的长期补偿，也更容易积分饱和 |
| `VEHICLE_SPEED_START_COMMAND` | 300 | 静止时最低起步命令，即 30% | 起步更有力、冲击更大 |
| `VEHICLE_SPEED_RUN_COMMAND_MIN` | 200 | 已运动后的最低命令，即 20% | 低速更不容易停，但减速能力下降 |
| `VEHICLE_MOVING_SPEED_MPS` | 0.05 m/s | 区分静止和已运动状态 | 更容易继续使用 30% 起步下限 |
| `VEHICLE_SPEED_COMMAND_MAX` | 800 | 速度控制器最大前进命令，即 80% | 允许更高速度，同时增加电流和失控风险 |

速度控制器输出：

```text
command =
    目标速度 / 空载轮速 × 1000
  + KP × (目标速度 - 实际速度)
  + KI × 积分误差
```

当前反馈使用左右轮平均速度。调速时建议先保持循迹 PID 不变，只观察直线段：

- 实际速度长期低于目标：先确认电池和机械阻力，再小幅增加 `KP` 或 `KI`。
- 速度在目标附近快速上下跳：减小 `KP`，必要时减小 `KI`。
- 起步一顿一顿：检查编码器采样，再检查起步下限和运行下限是否相差过大。
- 减速段降不下来：优先降低 `VEHICLE_SPEED_RUN_COMMAND_MIN`，不要先改里程系数。

### 5.4 八路灰度循迹参数

文件：`BSP/Portable/LineTracker/app_irtracking.c`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `IRTRACK_TURN_KP` | 150 | 根据当前位置误差产生主要转向量 |
| `IRTRACK_TURN_KI` | 0 | 累积误差；当前关闭 |
| `IRTRACK_TURN_KD` | 10 | 根据误差变化抑制摆动 |
| 灰度权重 | `-10,-8,-5,-1,1,5,8,10` | X1～X8 对应的横向位置 |

逻辑流程：

1. 只统计值为 0 的传感器，因为 0 表示黑色。
2. 多个传感器同时压线时，对黑色传感器权重取平均。
3. 全白、完全丢线时，沿上一次误差方向使用 `+10` 或 `-10` 搜线。
4. 八路全黑时循迹误差置 0；起终点判断由 `ArcLineTracker` 单独完成。
5. PID 输出作为 `turn`，速度控制器输出作为 `forward`。

典型调参现象：

- 转弯反应慢、经常冲出线：适当增大 `IRTRACK_TURN_KP`。
- 左右快速蛇形摆动：减小 `KP` 或增大一点 `KD`。
- 进入弯道反应够快但出弯来回摆：优先增大 `KD`。
- 当前不建议启用 `KI`，因为循迹误差容易随弯道持续累积。

转向 PID 没有在 `app_irtracking.c` 内单独限幅，但进入底盘层后左右轮命令会被限制在
`-1000～1000`。

### 5.5 前进和转向混合参数

文件：`BSP/Portable/ChassisDrive/chassis_drive_config.h`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `CHASSIS_DRIVE_HALF_TRACK_COMMAND` | 188 | 转向输出转换成左右轮差速的强度 |
| `CHASSIS_DRIVE_TURN_DIVISOR` | 1000 | 转向缩放分母 |

混合公式：

```text
spin  = turn × 188 / 1000
left  = forward + spin
right = forward - spin
```

增大 188 会让同样的循迹 PID 输出产生更大的左右轮速度差；如果方向整体相反，不应
通过改 PID 符号解决，应检查传感器顺序、左右轮映射和电机极性。

### 5.6 电机 PWM、方向和安全参数

文件：`BSP/Port/MSPM0/bsp_port_config.h`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `BSP_L520_PWM_PERIOD_COUNTS` | 3200 | PWM 周期计数 |
| `BSP_L520_PWM_RUN_LIMIT_COUNTS` | 2560 | 正常运行 PWM 上限，等于 80% |
| `BSP_L520_MOTOR_POLARITY_A` | -1 | 电机 A 安装方向修正 |
| `BSP_L520_MOTOR_POLARITY_B` | -1 | 电机 B 安装方向修正 |
| `DIFFERENTIAL_DRIVE_MOTOR_A_IS_LEFT` | 1 | 电机 A 被映射为左轮 |
| `DIFFERENTIAL_DRIVE_PERMILLE_MAX` | 1000 | 左右轮命令绝对上限 |

TB6612 PWM 时钟为 32 MHz，周期 3200，因此 PWM 频率约为：

```text
32 MHz / 3200 = 10 kHz
```

`L520_Motor` 提供以下保护：

- 未解锁时拒绝 PWM 命令。
- 命令从正转直接变成反转时，先输出一次停止，下一周期才允许反向。
- 普通停止：PWM 为 0，方向输入都为低。
- 快速短刹：方向输入都为高，PWM 置满周期。
- STBY 为共享总使能，只要任一电机启用就拉高。

若左右轮前进方向不一致，只修改对应的 `BSP_L520_MOTOR_POLARITY_A/B`，值只能使用
`1` 或 `-1`。修改后必须架空车轮测试前进、后退和短刹。

TB6612FNG 的连续输出能力低于 MG513 的 3.2 A 堵转电流。应避免长时间堵转，并确认
模块散热和供电能力足够。

### 5.7 编码器、轮径和里程校准

文件：`BSP/Portable/VehicleMotion/vehicle_odometry.h`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `VEHICLE_WHEEL_DIAMETER_M` | 0.065 m | 轮径说明值；当前公式没有直接引用 |
| `VEHICLE_ENCODER_PPR` | 13 | 电机轴每圈霍尔脉冲数 |
| `VEHICLE_MOTOR_GEAR_RATIO` | 28 | 减速比 1:28 |
| `VEHICLE_ENCODER_COUNTING_FACTOR` | 1 | 只统计 A 相上升沿 |
| `VEHICLE_COUNTS_PER_WHEEL_REV` | 364 | `13 × 28 × 1` |
| `VEHICLE_WHEEL_CIRCUMFERENCE_M` | 0.20420352 m | 当前真正参与换算的名义轮周长 |
| `VEHICLE_ODOMETRY_CALIBRATION` | `6.14 / 5.83` | 实车里程校准系数，约 1.05317 |
| `VEHICLE_DISTANCE_PER_COUNT_M` | 约 0.00059083 m | 每个编码器计数对应的校准距离 |

重要：当前代码使用固定的 `VEHICLE_WHEEL_CIRCUMFERENCE_M`，不会从
`VEHICLE_WHEEL_DIAMETER_M` 自动计算。如果更换轮子，应修改轮周长，不能只修改轮径宏。

实车未校准时，在已知 6.14 m 跑道上多次显示 5.82～5.84 m，因此使用中值 5.83 m：

```text
校准系数 = 6.14 / 5.83 = 1.05317
```

每个 50 ms 速度周期分别计算左右轮的增量距离，再取平均：

```text
车辆增量距离 = (左轮增量距离 + 右轮增量距离) / 2
实际速度     = 车辆增量距离 / 本次采样时间
```

因此转弯时内轮和外轮路程不同会被正确平均。当前赛道只允许向前运行，所以每个轮子的
增量先取绝对值；如果以后需要测量倒车的有符号位移，必须修改该逻辑。

重新校准时不要修改 OLED 显示层，应修改脉冲到米的源头换算。建议连续跑 3～5 次，
用稳定读数的平均值计算：

```text
新校准系数 = 已知真实距离 / 多次未校准显示距离的平均值
```

### 5.8 灰度传感器电平和读取延时

文件：

- `BSP/Port/MSPM0/bsp_port_config.h`
- `BSP/Port/MSPM0/bsp_port_gpio.c`
- `BSP/Drivers/GrayscaleSensor/grayscale_sensor.c`

| 参数 | 当前值 | 说明 |
|---|---:|---|
| `GRAYSCALE_SENSOR_CHANNELS` | 8 | 通道数量 |
| `BSP_GRAYSCALE_ACTIVE_LOW` | 1 | 对原始 OUT 电平做当前项目所需的转换 |
| 通道稳定延时 | 50 µs | 切换 AD0～AD2 后等待再读取 OUT |
| `BSP_GRAYSCALE_SETTLE_US` | 50 µs | 当前仅是说明宏，驱动没有直接引用 |

当前运行时转换结果必须是：

```text
逻辑 0 = 黑色
逻辑 1 = 白色
```

当前 `BSP_GRAYSCALE_ACTIVE_LOW=1` 时，端口函数把原始低电平转换为逻辑 1，把原始
高电平转换为逻辑 0。宏名和旧注释容易造成误解，判断是否正确应以 X1～X8 的最终
逻辑值为准。

实际 50 µs 延时目前写在 `Grayscale_Sensor_Read_All()` 和
`Grayscale_Sensor_Read_Single()` 的 `_delay_us(50)` 中。仅修改
`BSP_GRAYSCALE_SETTLE_US` 不会改变运行行为；若以后统一参数，应让驱动直接使用该宏。

### 5.9 起点/终点黑条

文件：`BSP/Portable/LineTracker/arc_line_tracker.c`

X1 对应 bit0，X8 对应 bit7。只有以下连续 4 个或 5 个传感器为黑色、其余为白色时，
才判定为起点/终点：

| 黑色传感器 | 掩码 |
|---|---:|
| X1～X4 | `0x0F` |
| X2～X5 | `0x1E` |
| X3～X6 | `0x3C` |
| X4～X7 | `0x78` |
| X5～X8 | `0xF0` |
| X1～X5 | `0x1F` |
| X2～X6 | `0x3E` |
| X3～X7 | `0x7C` |
| X4～X8 | `0xF8` |

六个、七个或八个传感器同时为黑色不会被当成终点。状态机先记录起点黑条，必须检测到
至少一次离开黑条，才会“武装”终点识别。因此小车放在起点黑条上启动不会立即停车。

如果需要改变黑条宽度或组合，应修改 `ArcLineTracker_IsStartFinishLine()` 中的掩码，
不要修改循迹 PID 的黑色判断。

### 5.10 按键参数

文件：`BSP/Port/MSPM0/bsp_port_config.h`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `BSP_USE_KEY_INPUT` | 1 | 启用 K1 |
| `BSP_KEY_ACTIVE_HIGH` | 0 | K1 低电平表示按下 |

没有单独的软件消抖时间。状态机要求上电后先读到一次松开，再接受新的按下事件，这能防止
上电电平或一直按住 K1 导致自动启动，但不能替代完整按键消抖。当前 K1 只触发一次状态
转换，因此普通机械抖动通常不会重复启动。

### 5.11 OLED 和界面刷新参数

文件：

- `BSP/Drivers/OLED_SSD1306/OLED.c`
- `BSP/Portable/RaceController/race_controller_ui.c`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `OLED_ADDR` / `BSP_OLED_I2C_ADDR` | `0x3C` | OLED I2C 地址 |
| `OLED_WIDTH` | 128 | 屏幕宽度 |
| `OLED_PAGE_COUNT` | 8 | SSD1306 页数 |
| `RACE_UI_LINE_COUNT` | 4 | 遥测显示 4 行 |
| `RACE_UI_LINE_CHARS` | 21 | 每行最多 21 个 6 像素字符 |
| `RACE_UI_RENDER_PERIOD_MS` | 5 ms | 每次后台寻找并刷新一个变化字符 |
| `RACE_DISPLAY_PERIOD_MS` | 100 ms | 重新生成全部遥测和前馈文字 |

OLED 四行内容：

```text
ARC RUN T:xx.x
D:x.xx V:x.xx
AX:+x.xx m/s2
STP:TGT DN 0123
```

`STP:TGT` 表示相对机构中位的目标位置，而不是每 100 ms 都重复移动这些步数：

- `DN`：杆的右端应下降。
- `UP`：杆的右端应上升。
- `HOLD`：保持中位。
- `---`：MPU6050 不可用。

界面采用“目标缓冲区+已显示缓冲区”。每 5 ms 最多写一个发生变化的字符，避免一次整屏
I2C 写入阻塞 10 ms 循迹任务。

### 5.12 42 步进电机参数

文件：`BSP/Drivers/Stepper42/stepper42.h`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `STEPPER42_MIN_INTERVAL_US` | 100 µs | 允许的最小脉冲间隔，速度上限 |
| `STEPPER42_MAX_INTERVAL_US` | 5000 µs | 允许的最大脉冲间隔，速度下限 |
| `STEPPER42_DEFAULT_INTERVAL_US` | 1000 µs | 初始化后的目标间隔 |
| `STEPPER42_PULSE_HIGH_US` | 10 µs | PUL 高电平有效脉冲宽度 |
| `STEPPER42_DIRECTION_SETUP_US` | 10 µs | PB7 方向改变后到首个 PUL 脉冲的等待时间 |
| `STEPPER42_ENABLE_SETTLE_US` | 10000 µs | 使能 TB6600 后的等待时间 |
| `STEPPER42_ACCEL_START_INTERVAL_US` | 3000 µs | 加减速开始/结束时的慢速间隔 |
| `BSP_STEPPER42_IRQ_PRIORITY` | 2 | 步进脉冲中断优先级 |

间隔越小，脉冲频率越高，步进电机越快。一次运动的总周期约为：

```text
脉冲周期 = STEPPER42_PULSE_HIGH_US + interval_us
```

加减速运动把前 1/4 用于加速，中间 1/2 匀速，后 1/4 用于减速。当前 `empty.c`
直接初始化 `Stepper42`、TIMG8 QEI 和闭环控制器，并下发 `+5 deg -> 0 deg` 的一次性
功能测试。若实机正角度不是顺时针，把 `STEPPER_TEST_CLOCKWISE_IS_POSITIVE` 改为 `0`。

#### 5.12.1 42 步进编码器闭环参数

文件：`BSP/Drivers/StepperEncoder/` 和 `BSP/Portable/StepperClosedLoop/`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `STEPPER_ENCODER_COUNTS_PER_REV` | 4000 | A/B 1000 线经 QEI 四倍频后的每圈计数 |
| `STEPPER_CLOSED_LOOP_PERIOD_MS` | 5 ms | 主循环中的 QEI 采样和控制周期 |
| `STEPPER_CLOSED_LOOP_MOTOR_STEPS_PER_REV` | 3200 | 1.8° 电机、16 细分的每圈脉冲数 |
| `STEPPER_CLOSED_LOOP_TOLERANCE_COUNTS` | 2 | 到位误差容差 |
| `STEPPER_CLOSED_LOOP_MAX_BURST_STEPS` | 8 | 每个闭环脉冲段的最大 STEP 数 |
| `STEPPER_CLOSED_LOOP_FEEDBACK_STEP_LIMIT` | 64 | 无 A/B 反馈故障阈值 |
| `STEPPER_ENCODER_PWM_TIMEOUT_MS` | 100 ms | PWM 诊断数据超时 |
| `STEPPER_ENCODER_PWM_SCALE` | 4115 | PWM 占空比到绝对角度的源项目比例 |

控制频率按误差选择 400、450、900、1800 或 3000 Hz。A/B 是唯一闭环位置反馈。
PWM 在 PA31/TIMG7 上输出 0～360° 诊断角，Z 在 PA8 上记录有符号过零圈数和最近一次
Z 边沿的 A/B 位置；PWM 和 Z 都不会直接修正或驱动步进电机。

### 5.13 MPU6050 与滚球平衡前馈参数

文件：

- `BSP/Drivers/MPU6050/`
- `BSP/Portable/Attitude/attitude.c`
- `BSP/Portable/VehicleMotion/ball_balance_feedforward.c/.h`
- `BSP/Portable/VehicleMotion/ball_balance_feedforward_config.h`
- `BSP/Port/MSPM0/bsp_port_mpu6050.c`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `MPU6050_I2C_ADDRESS` | `0x68` | MPU6050 地址 |
| `BSP_MPU6050_I2C_HALF_PERIOD_US` | 5 µs | 软件 I2C 半周期 |
| MPU6050 加速度量程 | ±2 g | `inv_mpu.c` 初始化值，对应 16384 LSB/g |
| `BALL_BALANCE_SAMPLE_PERIOD_MS` | 10 ms | 原始纵向加速度采样周期，100 Hz |
| `BALL_BALANCE_LONGITUDINAL_AXIS` | 0 | 使用 MPU6050 X 轴；0/1/2 分别代表 X/Y/Z |
| `BALL_BALANCE_FORWARD_ACCEL_SIGN` | +1 | 把传感器方向转换为“车向前加速为正” |
| `BALL_BALANCE_ZERO_MIN_SAMPLES` | 25 | 至少 25 个静止样本后认为零偏有效 |
| `BALL_BALANCE_ZERO_FILTER_ALPHA` | 0.05 | WAIT K1/启动延时中的零偏慢速跟踪系数 |
| `BALL_BALANCE_ACCEL_FILTER_ALPHA` | 0.25 | 运动加速度低通系数；越大响应越快、噪声越明显 |
| `BALL_BALANCE_ACCEL_DEADBAND_MPS2` | 0.02 m/s² | 小于该值时 OLED 建议为 HOLD |
| `BALL_BALANCE_LEVER_LENGTH_M` | 0.25 m | 题目规定的杆长 |
| `BALL_BALANCE_MAX_ACTUATOR_OFFSET_MM` | 20 mm | 建议杆端位移限幅 |
| `BALL_BALANCE_MOTOR_FULL_STEPS_PER_REV` | 200 | 假设 1.8° 步进电机 |
| `BALL_BALANCE_DRIVER_MICROSTEPS` | 8 | 假设 TB6600 设为 8 细分 |
| `BALL_BALANCE_CRANK_RADIUS_MM` | 20 mm | 曲柄轴心到连杆销中心的默认距离，实物测量后修改 |
| `BALL_BALANCE_CRANK_MAX_ANGLE_DEG` | ±60° | 相对水平中位的允许转角，避开曲柄死点 |
| `BALL_BALANCE_STEPS_PER_REV` | 1600 pulse/rev | 200 整步 × 8 细分 |

上电后只有在小车静止的 `WAIT K1` 和 K1 后 500 ms 延时中更新零偏；真正开始运动时
冻结零偏，避免把车辆加速误当成新的零点。原始纵向加速度减去零偏后换算为 m/s²，再做
一阶低通。

题目杆左端固定、右端由机构控制。若规定车头方向为杆的右方，则小车向前加速时钢球因
惯性向后滚，右端应下降；制动时钢球向前滚，右端应上升。平衡前馈使用：

```text
tan(杆角) = -小车纵向加速度 / g
右端高度差 = -杆长 × 小车纵向加速度 / g
曲柄角 = asin(右端高度差 / 曲柄半径)
目标脉冲 = |曲柄角| / 360° × 每转脉冲数
```

安装后必须先看 OLED 验证方向：

- 小车向前推动/启动时 `AX` 应为正，`STP:TGT` 应为 `DN`。
- 若 `AX` 符号相反，只把 `BALL_BALANCE_FORWARD_ACCEL_SIGN` 改为 `-1.0f`。
- 若 MPU6050 纵向不是 X 轴，只改 `BALL_BALANCE_LONGITUDINAL_AXIS`。
- 实物曲柄中位必须定义为水平位置；测量轴心到连杆销中心距离并修改
  `BALL_BALANCE_CRANK_RADIUS_MM`。
- 更换电机或细分后，修改整步数和细分参数，不要直接给显示乘经验系数。

`inv_mpu.c` 和 `inv_mpu_dmp_motion_driver.c` 是 DMP 库代码，不建议为普通调车修改。
当前 pitch/roll/yaw 姿态仍不参与循迹、里程或速度控制；原始纵向加速度只用于前馈
计算和 OLED 显示。初始化失败只打印警告，小车仍可循迹。

重要限制：MPU6050 只能提前感知车体加减速，无法知道钢球当前是否已经偏离 O 点。
题目要求钢球位置由摄像头检测且绝对误差不超过 1 cm，因此最终实物控制应采用
“MPU6050 加速度前馈 + 摄像头球位置反馈”的组合；本阶段实现的是其中的前馈和
假设步进目标显示。

### 5.14 OpenMV/K230 和调试串口参数

| 项目 | 当前值 | 位置 |
|---|---:|---|
| OpenMV/K230 UART | UART3，115200 | `empty.syscfg` |
| OpenMV/K230 RX/TX | PA25 / PA26 | `empty.syscfg` |
| 调试 UART | UART0，115200 | `empty.syscfg` |
| 调试 RX/TX | PA11 / PA10 | `empty.syscfg` |
| `RE_0_BUFF_LEN_MAX` | 128 字节 | UART0 接收缓冲长度 |

OpenMV/K230 接收器按行解析十进制非负整数，接受类似：

```text
123
distance:123
distance=123
```

收到换行后把结果写入 `openmv_distance`，并置位 `openmv_new_data`。当前 ARC 主流程没有
读取这两个变量，所以 OpenMV 距离暂时不会改变小车行为。

### 5.15 底层模块开关和 I2C 保护参数

文件：`BSP/Port/MSPM0/bsp_port_config.h` 和 `bsp_port_i2c.c`

| 参数 | 当前值 | 作用 |
|---|---:|---|
| `BSP_USE_L520_MOTOR` | 1 | 编译启用 TB6612/L520 电机端口 |
| `BSP_L520_HAS_ENABLE_PIN` | 1 | 表示存在 STBY 总使能引脚 |
| `BSP_USE_STEPPER42` | 1 | 编译启用 42 步进电机端口 |
| `BSP_STEPPER42_ENABLE_ACTIVE_LOW` | 1 | PA28 ENA 低电平使能、高电平安全禁用 |
| `BSP_USE_STEPPER_ENCODER_QEI` | 1 | 编译启用 A/B QEI、PWM 和 Z 编码器端口 |
| `BSP_USE_MPU6050` | 1 | 编译启用 MPU6050 端口 |
| `BSP_USE_KEY_INPUT` | 1 | 编译启用 K1 输入 |
| `BSP_I2C_TIMEOUT_COUNT` | 100000 | OLED I2C 等待空闲/传输完成的循环超时 |
| `BSP_I2C_MAX_PAYLOAD` | 31 字节 | 单次 OLED I2C 数据载荷上限 |

模块开关改为 0 后，相应端口函数通常会变为空实现或返回“未配置”。当前
`RaceController_Init()` 把电机、编码器和编码器采样定时器视为必需模块，因此不能仅把
电机相关开关设为 0；步进电机和 MPU6050 则允许初始化失败后继续 ARC 循迹。

`BSP_OLED_CTRL_BYTE=0x00`、`BSP_OLED_DATA_BYTE=0x40`、ASCII 范围和 MPU6050 寄存器
地址属于器件协议常量，不是调车参数，除非更换器件或驱动协议，否则不应修改。

---

## 6. 每个模块和文件的作用

### 6.1 程序入口

#### `empty.c`

- 调用 `SYSCFG_DL_init()` 初始化 SysConfig 生成的时钟、GPIO、PWM、UART、I2C 和定时器。
- 调用 `RaceController_Init()` 初始化整车软件。
- 无限循环调用 `RaceController_Loop()`。
- 每轮末尾执行 `__WFI()`，等待中断唤醒。

该文件应保持精简，不应放循迹、速度、OLED 或编码器算法。

### 6.2 `BSP/Portable/RaceController`

#### `race_controller.c`

整车总控制器，负责：

- K1 启动和 500 ms 延时。
- 初始化编码器、底盘、步进电机、MPU6050、OLED 和串口。
- 调用 10 ms 循迹任务和 50 ms 速度任务。
- 在静止阶段校准 MPU6050 纵向零偏，运动阶段更新滚球平衡前馈。
- 调用起终点检测。
- 处理安全超时、安全距离、故障和快速停车。
- 冻结终点时间和里程。

#### `race_controller.h`

定义六个整车状态和外部查询接口：

- `RaceController_GetState()`
- `RaceController_GetElapsedMs()`
- `RaceController_GetDistanceM()`
- `RaceController_GetSpeedMps()`

#### `race_controller_config.h`

集中保存整车任务周期、启动延时、短刹、安全和终点搜索参数。

#### `race_controller_ui.c/.h`

把状态/时间、距离/速度、纵向加速度和步进目标格式化为 OLED 四行字符串，并分时
逐字符刷新。

### 6.3 `BSP/Portable/LineTracker`

#### `app_irtracking.c/.h`

用户指定的八路灰度循迹逻辑：

- 读取逻辑黑色通道。
- 使用固定权重计算横向误差。
- 使用 PID 计算转向命令。
- 调用 `ChassisDrive_SetMotion(forward, turn)`。
- 提供 `LineWalking_Reset()` 清除上一次误差和积分。

#### `arc_line_tracker.c/.h`

只负责起点/终点横向黑条：

- 把八路逻辑值转换为 bit mask。
- 匹配规定的 4/5 连续黑色组合。
- 记录“见到起点 → 离开起点 → 再次见到黑条”的过程。

它不计算循迹方向，也不输出电机命令。

### 6.4 `BSP/Portable/VehicleMotion`

#### `ball_balance_feedforward.c/.h`

- 每 10 ms 读取 MPU6050 选定轴的原始加速度。
- 在 `WAIT K1` 和 500 ms 启动延时内学习静止零偏。
- 运动开始后冻结零偏，对纵向线加速度做低通和死区处理。
- 根据 25 cm 杆长计算右端应升降的目标位移。
- 按曲柄正弦位移关系换算目标角度和脉冲，只向 OLED 提供建议，不实际驱动电机。
- MPU6050 短暂读取失败时显示错误，后续成功样本可自动恢复。

#### `ball_balance_feedforward_config.h`

集中保存 MPU 安装轴/方向、滤波、死区、杆长、位移限幅以及假设步进机构的全部参数。

#### `race_motion_profile.c/.h`

根据已行驶距离返回当前目标速度：

- 前 1.5 m 使用 `sqrt(2as)` 匀加速。
- 中间 3.14 m 返回固定匀速。
- 后 1.5 m 根据剩余距离匀减速。
- 达到 6.14 m 或 27.5 s 时返回 0，由总控制器切换到终点搜索速度。

#### `vehicle_odometry.c/.h`

- 保存上一次左右编码器计数和时间。
- 计算每个 50 ms 周期的左右轮增量。
- 左右轮距离取平均，累计为整车里程。
- 用本次增量除以实际时间差得到实时速度。
- 处理 32 位计数回绕。

#### `vehicle_speed_controller.c/.h`

- 用目标速度和实际速度计算前进千分比。
- 包含基于空载轮速的前馈、PI 反馈、积分限幅。
- 提供静止起步下限和运行下限。
- 目标速度为 0 时清空积分并返回 0。

### 6.5 `BSP/Portable/ChassisDrive`

#### `chassis_drive.c/.h`

面向循迹算法的底盘接口：

```text
输入：forward、turn
输出：left_permille、right_permille
```

它负责驱动状态、解锁、拒绝非法命令、故障锁存、停车和短刹。

#### `chassis_drive_config.h`

保存转向输出到左右轮差速的缩放参数。

### 6.6 `BSP/Portable/DifferentialDrive`

#### `differential_drive.c/.h`

- 把左右轮 `-1000～1000` 千分比转换为 `-3200～3200` PWM 计数。
- 根据 A/B 电机与左右轮的映射重新排列。
- 应用每个电机的安装极性。
- 把命令交给 `L520_Motor`。
- 向上层报告实际应用值和换向保护状态。

### 6.7 `BSP/Drivers/L520Motor`

#### `l520_motor.c/.h`

双路直流电机的硬件无关驱动：

- 初始化为安全停机。
- 单独或成对解锁电机。
- 接收带正负号的 PWM。
- 限制最大 PWM。
- 防止同一周期直接正反换向。
- 提供普通停止和双路快速短刹。

### 6.8 `BSP/Drivers/WheelEncoder`

#### `wheel_encoder.c/.h`

- 保存左右轮有符号累计计数。
- A 相中断发生时读取对应 B 相。
- B 相高时计数减 1，B 相低时计数加 1。
- 读取或清零计数时使用临界区，避免和中断同时修改。

### 6.9 `BSP/Drivers/GrayscaleSensor`

#### `grayscale_sensor.c/.h`

- 用 AD0～AD2 依次选择 X1～X8。
- 每次切换后等待 50 µs。
- 读取共用 OUT 引脚。
- 提供读取全部八路或单路的接口。

GPIO 和极性转换实际在 `bsp_port_gpio.c` 中完成。

### 6.10 `BSP/Drivers/Key`

#### `key.c/.h`

只提供 `Key_Init()` 和 `Key_IsPressed()`，把按键逻辑转交 MSPM0 端口层。当前只定义 K1。

### 6.11 `BSP/Drivers/OLED_SSD1306`

#### `OLED.c/.h`

SSD1306 128×64 OLED 基础驱动，提供初始化、清屏、定位、ASCII 字符、中文和位图接口。
整车遥测只使用初始化、清屏和字符串显示。

### 6.12 `BSP/Drivers/Stepper42`

#### `stepper42.c/.h`

基于 TB6600 的 PUL/DIR/ENA 驱动：

- 固定步数或固定时间运动。
- 固定速度或 1/4 加速、1/2 匀速、1/4 减速。
- 中断中更新位置和下一脉冲周期。
- 支持异步停止、绝对位置和状态查询。
- 保留旧工程兼容函数名。

`StepperEncoder` 每 5 ms 扩展 TIMG8 的 16 位 QEI 计数，`StepperClosedLoop` 根据位置
误差下发最多 8 个脉冲的非阻塞运动段，并检测无反馈、方向相反和驱动故障。当前
`empty.c` 用它完成 5 度顺/逆时针功能测试。PA31 PWM 和 PA8 Z 提供独立诊断数据，
闭环控制仍只使用 A/B QEI。

### 6.13 `BSP/Drivers/MPU6050` 和 `BSP/Portable/Attitude`

- `mpu6050.c/.h`：寄存器读写、设备 ID、原始加速度、角速度和温度。
- `inv_mpu.c`：InvenSense MPU 驱动库。
- `inv_mpu_dmp_motion_driver.c`：DMP 固件和姿态解算接口。
- `attitude.c/.h`：每 10 ms 尝试读取 pitch、roll、yaw，保存最新时间戳和错误计数。

当前 DMP 姿态不参与 ARC 驾驶，但 `mpu6050.c` 的原始加速度读取已接入
`BallBalanceFeedforward`。模块失败不会阻止小车循迹。

### 6.14 `BSP/Portable/OpenMV`

#### `bsp_openmv_usart.c/.h`

逐字节解析 UART3 文本行，提取非负整数距离并设置新数据标志。当前数据未接入整车控制。

### 6.15 `BSP/Port/MSPM0`

端口层把通用驱动连接到 MSPM0G3507：

| 文件 | 作用 |
|---|---|
| `bsp_port_config.h` | 模块开关、SysConfig 名称映射、极性和 PWM 参数 |
| `bsp_irq_mspm0.c` | SysTick、步进 PWM、OpenMV UART、编码器 GPIO、50 ms 定时器 ISR 入口 |
| `bsp_port_time.c/.h` | 1 ms 系统时间 |
| `bsp_port_delay.c/.h` | 微秒和毫秒阻塞延时 |
| `bsp_port_gpio.c/.h` | 灰度通道选择和最终逻辑极性转换 |
| `bsp_port_key.c/.h` | K1 输入、上拉和按下逻辑 |
| `bsp_port_l520_motor.c/.h` | TB6612 PWM、方向、STBY、普通停止和短刹 |
| `bsp_port_wheel_encoder.c/.h` | 编码器引脚、上升沿中断和临界区 |
| `bsp_port_encoder_sample_timer.c/.h` | 50 ms 硬件 tick 累计 |
| `bsp_port_i2c.c/.h` | OLED 硬件 I2C 写操作 |
| `bsp_port_mpu6050.c/.h` | MPU6050 软件 I2C |
| `bsp_port_openmv_uart.c/.h` | UART3 RX 中断接入 OpenMV 解析器 |
| `bsp_port_stepper42.c/.h` | 步进 PWM、DIR、ENA 和脉冲中断 |
| `bsp_port_stepper_encoder.c/.h` | TIMG8 QEI、TIMG7 PWM 组合捕获和 PA8 Z 中断 |
| `usart.c/.h` | UART0 调试输出、`printf` 重定向和 128 字节接收缓冲 |

### 6.16 `empty.syscfg`

硬件资源配置源文件，负责：

- MSPM0G3507 时钟。
- GPIO 引脚分配。
- TB6612 双通道 PWM。
- 编码器 50 ms 采样定时器。
- 步进电机脉冲 PWM。
- 步进编码器 TIMG8 QEI，PHA=PA1、PHB=PA0。
- 步进编码器 PWM 组合捕获，PA31/TIMG7_CCP1。
- 步进编码器 Z 输入，PA8 上升沿中断。
- OLED I2C1。
- UART0 和 UART3。
- SysTick 基础配置。

修改引脚或硬件定时器后，必须重新生成 SysConfig，再完整编译工程。

当前生成配置已移除旧蜂鸣器和旧数码管 GPIO 组。看到构建目录中存在历史名称，不代表
当前主流程正在使用它；应以 `Debug/makefile` 的 `ORDERED_OBJS` 和最终
`EightWayTrack.map` 为准。`Debug` 目录中也可能保留过去构建生成的 `subdir_vars.mk`，
不能把其中出现过的历史模块当成当前链接模块。

### 6.17 自动生成文件和启动文件

- `Debug/syscfg/ti_msp_dl_config.c/.h`：由 `empty.syscfg` 生成，完成硬件初始化并定义
  SysConfig 外设名、引脚名和中断名。
- `startup_mspm0g350x_ticlang.c`：TI SDK 提供的启动和中断向量代码。
- `Debug/EightWayTrack.map`：链接映射，可确认某个模块是否真的进入最终固件。

这些文件用于理解最终硬件资源和链接结果，但不应直接手工修改生成文件。

---

## 7. 中断优先级和实时性

当前显式优先级：

| 中断 | 优先级 | 原因 |
|---|---:|---|
| 左右编码器 GPIO | 1 | 最高，优先保证高速脉冲不丢失 |
| 编码器 50 ms 定时器 | 2 | 只累计 tick，不做复杂计算 |
| 步进电机脉冲 | 2 | 更新下一脉冲周期和位置 |
| SysTick | 3 | 最低，只增加毫秒计数 |

浮点里程、速度 PI、循迹 PID、滚球前馈和 OLED 格式化都在主循环执行，不在编码器
ISR 中执行。
OLED 又采用逐字符后台刷新，因此不会一次写完整屏幕阻塞循迹。

---

## 8. 推荐调参顺序

不要同时修改多组参数。建议每次只改一类并记录结果：

1. **确认硬件方向**
   - 架空车轮。
   - 确认 `forward > 0` 时两轮都向前。
   - 若单轮反向，只改对应电机极性。

2. **确认灰度逻辑**
   - 白底时对应通道必须为 1。
   - 黑线时对应通道必须为 0。
   - 不要通过反转循迹权重掩盖灰度极性错误。

3. **校准距离**
   - 保持速度和循迹参数不变。
   - 连续跑多次已知距离。
   - 修改 `VEHICLE_ODOMETRY_CALIBRATION`。

4. **调整总时间和分段速度**
   - 先确定 K1 后总目标时间。
   - 减去 0.5 s 得到运动时间。
   - 按第 5.2 节重新计算匀速速度和加速度。
   - 同步检查安全超时。

5. **调整速度 PI**
   - 在直线段比较 OLED 实际速度和目标速度。
   - 先调 `KP`，再小幅调 `KI`。
   - 最后检查起步下限和运行下限。

6. **调整循迹**
   - 先 `IRTRACK_TURN_KP`。
   - 再用 `IRTRACK_TURN_KD` 抑制摆动。
   - 通常保持 `KI=0`。
   - PID 合理后才考虑修改底盘转向比例 188。

7. **检查停车**
   - 确认起点不会立即停车。
   - 确认离开起点后再次遇到规定黑条会立即短刹。
   - 根据制动距离小幅调整短刹保持时间。

---

## 9. 常见问题定位

| 现象 | 优先检查 |
|---|---|
| 按 K1 没反应 | PA2 电平、K1 是否先松开、`BSP_KEY_ACTIVE_HIGH` |
| OLED 开始计时但车不动 | STBY/PB18、PB2/PB3 PWM、方向引脚、电机是否解锁 |
| 刚启动就停 | 起点黑条状态、是否正确记录离开黑条、灰度 0/1 极性 |
| 小车直走但不循迹 | X1～X8 顺序、逻辑 0 是否真为黑、循迹 PID 输出 |
| 循迹方向完全相反 | 传感器从左到右顺序、左右轮映射、转向混合符号 |
| 小车蛇形严重 | 降低 `IRTRACK_TURN_KP` 或提高少量 `KD` |
| 小车启动一顿一顿 | 编码器中断、50 ms tick、起步/运行 PWM 下限 |
| 距离始终偏小或偏大 | PPR、减速比、计数方式、轮周长和校准系数 |
| 转弯里程不准 | 确认左右编码器都计数；里程必须取两轮平均 |
| OLED 显示 `AX:MPU ERROR` | MPU6050 供电、SDA/PB9、SCL/PB8、地址 0x68、软件 I2C 和 DMP 初始化返回值 |
| 启动时 `AX` 为负且提示 `UP` | MPU 前后方向相反，把 `BALL_BALANCE_FORWARD_ACCEL_SIGN` 改为 `-1.0f` |
| 推车时 `AX` 几乎不变 | 纵向轴选错，依次核对 `BALL_BALANCE_LONGITUDINAL_AXIS` 的 X/Y/Z |
| 静止时步进建议不停跳 | 固定 MPU，增大死区或减小加速度滤波系数，并重新上电静止校准 |
| `STP:TGT` 步数与机构不符 | 测量曲柄半径，并核对电机步距角和 TB6600 细分 |
| 运行不到规划时间就停 | 安全超时是否小于运动时间、是否提前误判黑条 |
| 到终点前减速到零 | `RACE_FINISH_SEARCH_SPEED_MPS` 是否足以克服静摩擦 |
| OLED 刷新影响循迹 | 检查是否仍使用逐字符刷新，不要改成每 100 ms 整屏清刷 |

---

## 10. 编译、输出和测试

CCS Debug 构建生成：

```text
Debug/EightWayTrack.out
Debug/EightWayTrack.hex
Debug/EightWayTrack.map
```

常用主机测试位于 `tests/`：

- `arc_line_tracker_test.c`：起点/终点掩码和离开后再触发。
- `line_tracker_drive_test.c`：循迹误差到车轮命令。
- `line_tracker_motor_integration_test.c`：循迹到底层电机输出。
- `vehicle_odometry_test.c`：轮周、校准、左右轮平均和速度。
- `vehicle_speed_controller_test.c`：速度 PI 和 PWM 上下限。
- `race_motion_profile_test.c`：1.5/3.14/1.5 m 分段和 27.5 s。
- `race_controller_drive_test.c`：K1、状态机、终点短刹和安全条件。
- `race_motor_output_test.c`：从各起点黑条组合启动后确实产生 PWM。
- `wheel_encoder_test.c`：编码器方向和计数。
- `encoder_sample_timer_port_test.c`：50 ms tick 的累计和取走。
- `ball_balance_feedforward_test.c`：静止零偏、加速/制动补偿方向、位移/步数、
  死区和 I2C 错误恢复。
- `stepper_encoder_test.c`：QEI 回绕、软件零点、角度、速度、PWM 超时/异常捕获和 Z 方向。
- `stepper_encoder_port_test.c`：生成的 TIMG8/TIMG7/PA8 映射、捕获和中断读取。
- `stepper_closed_loop_test.c`：分段脉冲、到位、无反馈、反向和驱动故障。
- `stepper_function_test.c`：`empty.c` 的 5 度顺转、保持、逆转回零、停机和故障终态。

修改运动、编码器、循迹或电机代码后，至少重新运行对应测试并完整构建目标固件。

---

## 11. 当前未参与 ARC 驾驶决策的模块

以下模块仍按设计方案保留并初始化，但当前不改变小车速度和方向：

- MPU6050 DMP 的 pitch/roll/yaw 姿态（原始纵向加速度已参与 OLED 前馈显示）。
- OpenMV/K230 UART 距离。
- 42 步进电机 A/B 闭环当前由 `empty.c` 独立测试，不参与保留的 ARC 驾驶逻辑。

它们的初始化和中断仍会占用少量资源。阅读或调试 ARC 循迹时，可先把注意力集中在：

```text
RaceController
LineTracker
VehicleMotion
ChassisDrive
DifferentialDrive
L520Motor
WheelEncoder
MSPM0 Port
```

当前工程已经移除旧电机板、NRF24L01、旧数码管、YbImu、MOSFET、方形循迹、定向行驶、
开环循迹以及圈数/模式选择等不再使用的源代码。
