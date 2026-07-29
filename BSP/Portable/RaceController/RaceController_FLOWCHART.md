# RaceController 程序流程图

本文档对应 `race_controller.c` 当前实现。两种模式都使用 MPU6050 yaw 自动判圈；
正方形直边使用原有灰度循迹，角点使用MPU6050完成90°原地转向。电机控制统一经过
`ChassisDrive` 双路开环门面。K2=0时调用原有 `LineWalking()`，K2=1时由
`LineWalking()` 与正方形角点状态机分阶段接管。

## 0. 功能封装关系

```mermaid
flowchart LR
    MAIN["empty.c"] --> RC["race_controller.c<br/>状态机编排"]
    RC --> CFG["race_controller_config.h<br/>集中参数"]
    RC --> SEL["race_selection.c<br/>选择窗口与消抖"]
    RC --> LAP["race_lap_tracker.c<br/>两种模式统一MPU判圈"]
    RC --> UI["race_controller_ui.c<br/>OLED 页面"]
    RC --> SQUARE["../LineTracker/square_line_tracker.c<br/>正方形循迹与直角状态机"]
    RC --> STARTUP["../StartupServo<br/>舵机回零、扫描与锁定"]
    RC --> EXIST["现有 Attitude / LineWalking / ChassisDrive API"]

    NEW1["其他 Portable 逻辑"] -.可单独复用.-> SEL
    NEW2["其他比赛逻辑"] -.可单独复用.-> LAP
```

`RaceLapTracker` 和 `RaceSelection` 是纯数据状态对象，不直接访问任何硬件；
RaceController 负责读取硬件数据并传给它们。

## 1. 程序入口与主状态机

```mermaid
flowchart TD
    A["系统复位 / 上电"] --> B["main()"]
    B --> C["RaceController_Init()"]
    C --> D["while (1)"]
    D --> E["RaceController_Loop()"]
    E --> F["Attitude_Task()<br/>更新 MPU6050 姿态"]
    F --> H{"当前状态"}

    H -->|SERVO_ALIGNING| A1["舵机扫描并等待 OpenMV"]
    H -->|SELECTING| S["执行 5 秒选择流程"]
    H -->|RUNNING| R["按模式循迹并执行对应计圈"]
    H -->|FINISHED| N["处理 500 ms 完成蜂鸣"]
    H -->|WAIT_NO_LAPS| Z["保持停车"]
    H -->|FAULT| X["保持停车"]
    H -->|非法状态| XF["进入 FAULT<br/>显示 STATE ERROR"]

    A1 --> J["返回主循环"]
    S --> J
    R --> J
    N --> P["每 50 ms 重发零速"]
    Z --> P
    X --> P
    XF --> J
    P --> J
    J --> D
```

- 舵机扫描期间按键不计数；按键读取只存在于 `SELECTING`。
- `FINISHED`、`WAIT_NO_LAPS`、`FAULT` 不再调用 `LineWalking()`。
- RaceController 不初始化 MotorBoard UART，也不读取旧速度反馈。

## 2. 初始化与选择流程

```mermaid
flowchart TD
    A["RaceController_Init()"] --> B["清零航向跟踪状态"]
    B --> C["初始化 UART、时间、OLED、灰度、按键、蜂鸣器和舵机"]
    C --> C1["ChassisDrive_Init()<br/>保持停车和失能"]
    C1 -->|失败| FM["停车并失能<br/>状态 = FAULT<br/>OLED: MOTOR ERROR"]
    C1 -->|成功| D["Attitude_Init()"]
    D --> E{"MPU6050 初始化成功?"}
    E -->|否| FA["停车<br/>状态 = FAULT<br/>OLED: MPU ERROR"]
    E -->|是| H["发送零速"]
    H --> S0["状态 = SERVO_ALIGNING<br/>蜂鸣器关闭"]
    S0 --> S1["舵机从135°回到0°<br/>持续0°→270°→0°扫描"]
    S1 --> S2{"OpenMV停止事件?"}
    S2 -->|否| S1
    S2 -->|是| S3["锁定当前角度<br/>保持PWM扭矩"]
    S3 --> I["初始化RaceSelection<br/>状态 = SELECTING<br/>蜂鸣器开启<br/>记录5秒起点"]

    I --> J["每 50 ms 发送零速"]
    J --> K{"达到 10 ms 按键周期?"}
    K -->|是| L["读取 K1/K2<br/>上升沿 + 50 ms 消抖<br/>K1累加，K2切换0/1/2"]
    K -->|否| M
    L --> M{"达到 100 ms OLED 周期?"}
    M -->|是| N["显示剩余时间、K1 和 K2"]
    M -->|否| O
    N --> O{"选择时间达到 5000 ms?"}
    O -->|否| J
    O -->|是| P["关闭蜂鸣器、停车并冻结按键结果"]
    P --> HM{"K2 == HEADING_HOLD?"}
    HM -->|是| HS{"HeadingHold_Start成功?"}
    HS -->|否| X
    HS -->|是| Y
    HM -->|否| Q{"K1 == 0?"}
    Q -->|是| W["状态 = WAIT_NO_LAPS<br/>等待系统复位"]
    Q -->|否| R{"姿态有效且不超过 200 ms?"}
    R -->|否| X["状态 = FAULT<br/>OLED: MPU ERROR"]
    R -->|是| Y["清零航向跟踪器<br/>使能 ChassisDrive<br/>状态 = RUNNING"]
```

## 3. 圈数与 yaw 使用方式

正方形和圆弧模式都使用 MPU-only 自动判圈。正方形还把yaw及时间戳传给
`SquareLineTracker` 执行90°闭环转向；其判圈容差为5°，圆弧模式保持15°。

```mermaid
flowchart TD
    A["进入 RUNNING 周期"] --> B{"姿态有效且更新时间 <= 200 ms?"}
    B -->|否| F["立即停车<br/>进入 FAULT<br/>OLED: MPU ERROR"]
    B -->|是| C{"本圈航向跟踪已初始化?"}
    C -->|否| D["保存当前原始 yaw<br/>本圈软件航向清零 θ=0°"]
    C -->|是| E["计算本次 yaw 有符号增量"]
    E --> W["修正 179°/-179° 跨界"]
    W --> T["signed_turn += yaw_delta"]
    D --> L
    T --> G["absolute_turn = abs(signed_turn)"]
    G --> H["heading_error = abs(wrap(signed_turn))"]
    H --> I{"340° <= absolute_turn <= 380°?"}
    I -->|否| L["继续循迹"]
    I -->|是| J{"heading_error <= 当前模式容差?<br/>圆弧15° / 正方形5°"}
    J -->|否| L
    J -->|是| K{"正方形模式?"}
    K -->|否| K1["完成圈数 +1<br/>UART 输出方向、转角和误差"]
    K -->|是| K2["锁存判圈事件<br/>等待当前90°转向完成"]
    K2 --> K3["corner_completed后完成圈数 +1"]
    K1 --> M
    K3 --> M
    M["以当前航向重新清零<br/>signed_turn = 0°"]
    M --> N{"完成圈数 >= K1 目标圈数?"}
    N -->|是| O["立即停车<br/>蜂鸣 500 ms<br/>状态 = FINISHED"]
    N -->|否| L

    L --> Q["保持固定 g_line_speed"]
    Q --> MODE{"K2模式?"}
    MODE -->|0 圆弧| P["读取8路灰度"]
    P --> R["调用现有 LineWalking()"]
    MODE -->|1 正方形| SQ["全程读取8路灰度<br/>直边调用LineWalking()<br/>角点左5路至少4路黑线连续2次<br/>150ms前探 + MPU原地转向<br/>航向误差小于10°后下一周期灰度接管"]
    SQ --> ERR{"算法故障?"}
    ERR -->|是| FA["停车并进入FAULT<br/>LINE LOST或TURN TIMEOUT"]
    ERR -->|否| CMD["有新命令时调用 ChassisDrive_SetMotion()"]
    CMD --> S
    R --> S["每 100 ms更新OLED目标文本<br/>TRACKING或TURNING"]
    S --> UI["控制完成后执行OLED任务<br/>每10 ms最多刷新1个变化字符"]
    UI --> U["返回主循环"]
```

两种模式共用的判圈公式：

```c
absolute_turn = fabsf(signed_turn_deg);
heading_error = fabsf(wrap(signed_turn_deg));

lap_detected =
    absolute_turn >= 340.0f &&
    absolute_turn <= 380.0f &&
    heading_error <= mode_heading_tolerance_deg;
```

这里的 `signed_turn_deg` 是有符号增量的总和：顺时针趋近 `-360°`，逆时针
趋近 `+360°`。只有最终判定时才取绝对值；不会把每次 yaw 增量取绝对值，
因此巡线过程中的左右小幅修正可以互相抵消。

## 4. 完成和故障处理

```mermaid
flowchart TD
    A{"终止状态"} -->|FINISHED| B{"完成蜂鸣已持续 500 ms?"}
    B -->|否| C["保持蜂鸣器开启"]
    B -->|是| D["关闭蜂鸣器"]
    C --> E["ChassisDrive 停车并保持失能"]
    D --> E

    A -->|WAIT_NO_LAPS| F["OLED: NO LAPS / RESET REQUIRED"]
    F --> E

    A -->|FAULT| G["蜂鸣器关闭<br/>OLED 显示具体错误"]
    G --> E

    E --> H["不调用 LineWalking()<br/>系统复位后重新初始化"]
```

当前 RaceController 故障入口包括 MPU 初始化/数据超时、无效灰度输入、电机命令失败和非法状态。
由于判圈不使用编码器，因此不存在编码器启动等待或 `ENC ERROR`。MPU-only 方法判断的是
“航向完成一次约 360° 周期”，不能直接证明车辆在物理位置上回到了起点；它适合
每圈净航向变化稳定接近 `+360°` 或 `-360°` 的闭合赛道。
