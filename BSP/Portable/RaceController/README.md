# RaceController 模块说明

RaceController 按职责拆分为配置、纯逻辑、界面和状态机编排四层。现有入口仍然只需
调用 `RaceController_Init()` 和 `RaceController_Loop()`。

## 文件职责

| 文件 | 职责 | 是否直接访问硬件 |
| --- | --- | --- |
| `race_controller.c/.h` | 初始化、比赛状态机、巡线调度、故障和停车策略 | 是，通过现有 BSP API |
| `race_controller_config.h` | 比赛时间、PID 和 MPU 判圈门限 | 否 |
| `race_lap_tracker.c/.h` | yaw 跨界展开、有符号转角累计和自动判圈 | 否 |
| `race_selection.c/.h` | 选择窗口、轮询周期、上升沿、消抖和计数 | 否 |
| `race_controller_ui.c/.h` | RaceController 的 OLED 页面 | 是，通过 OLED 驱动 |
| `RaceController_FLOWCHART.md` | 状态机和判圈流程图 | 否 |
| `../LineTracker/square_line_tracker.c/.h` | K2=1时的角点检测、150 ms前探和MPU原地转向状态机 | 否 |
| `../HeadingHold/heading_hold.c/.h` | K2=2时内部读取yaw并输出定航向直行命令 | 否 |
| `../StartupServo/startup_servo.c/.h` | 启动阶段270°舵机回零、往返扫描和锁定 | 是，通过 Servo 驱动 |
| `../ChassisDrive/chassis_drive.c/.h` | 保留前进/转向混合语义、管理使能并锁存电机故障 | 否，通过 DifferentialDrive |

`race_lap_tracker` 和 `race_selection` 不依赖 MSPM0 寄存器、按键驱动、OLED、
电机或 RaceController 状态枚举，可以在其他 Portable 逻辑中单独使用。

## 复用 MPU 判圈器

```c
#include "race_lap_tracker.h"

static RaceLapTracker tracker;
static const RaceLapTrackerConfig config = {
    340.0f, /* 最小累计转角 */
    380.0f, /* 最大累计转角 */
    15.0f   /* 回到零航向的容差 */
};

void App_Init(void)
{
    RaceLapTracker_Init(&tracker, &config);
}

void App_OnYaw(float yaw_deg)
{
    RaceLapEvent event;

    if (RaceLapTracker_Update(&tracker, yaw_deg, &event)) {
        /* 在这里执行新逻辑的计圈动作。 */
        RaceLapTracker_ResetOrigin(&tracker);
    }
}
```

`RaceLapTracker_Update()` 首次收到 yaw 时自动把该航向作为软件零点。检测到一圈
后不会自行清零，由调用方读取 `RaceLapEvent` 并决定何时调用
`RaceLapTracker_ResetOrigin()`。

## 复用按键选择器

```c
#include "race_selection.h"

static RaceSelection selection;
static const RaceSelectionConfig config = {
    5000U, /* 选择窗口 */
    10U,   /* 轮询周期 */
    50U,   /* 消抖 */
    9U     /* 最大计数 */
};

void App_StartSelection(uint32_t now, bool k1, bool k2)
{
    RaceSelection_Init(&selection, &config, now, k1, k2);
}

void App_UpdateSelection(uint32_t now)
{
    if (RaceSelection_IsExpired(&selection, now)) {
        return; /* 窗口结束后不要再读取按键。 */
    }
    if (RaceSelection_IsPollDue(&selection, now)) {
        RaceSelection_ProcessKeys(&selection, now,
                                  Key_IsPressed(KEY_ID_K1),
                                  Key_IsPressed(KEY_ID_K2));
    }
}
```

选择器只处理传入的布尔电平，不包含任何 GPIO 访问，因此也可以接收其他按键、
遥控器或上位机输入。K1仍按上升沿累计目标圈数；K2每次有效按下按
`ARC -> SQUARE -> HEADING_HOLD -> ARC` 循环。

## 三种运行模式

- `K2=0` 为圆弧模式，继续调用原有 `LineWalking()`，其实现和参数保持不变。
- `K2=1` 为正方形模式。直边继续调用原有 `LineWalking()`；
  `SquareLineTracker_Update()` 只接管角点检测、前探和MPU转向。
- `K2=2` 为定航向直行模式。HeadingHold 内部调用 `Attitude_GetLatest()`，按照
  `heading_hold_config.h` 中的目标偏移、速度和 PID 参数输出前进与转向命令。
  该模式忽略K1圈数、灰度巡线、OpenMV距离数据和判圈，持续运行到复位；MPU数据
  不可用或超时则立即停车并显示 `MPU ERROR`。

正方形模式沿用 `0=黑线` 约定。角点检测只统计左侧 `sensor[0]` 至 `sensor[4]`；
连续两次检测到其中至少4路黑线后，锁存当时的 `g_line_speed` 并以零转向直行
150 ms。前探和MPU转弯期间仍持续采集全部8路灰度，但不调用 `LineWalking()`，因此
灰度误差不会覆盖状态机命令。随后以最新yaw加90°为目标，前进速度置零，使用
10 ms航向PID原地左转。PID默认KP=25、KI=0、KD=0.8，输出限制为±2200。
航向误差严格小于10°时发出零速和 `corner_completed`，下一循环重新调用普通灰度
循迹；误差正好为10°时仍由MPU控制。转向超过2000 ms会停车并进入 `TURN TIMEOUT`
故障。完成转弯后，左侧5路中的黑线数必须先降到4路以下，才允许再次识别角点。

正方形和圆弧模式仍复用 `RaceLapTracker`。圆弧模式保持15°判圈容差；正方形模式
使用5°容差，并在MPU转向中锁存360°判圈事件，直到同一次转向产生
`corner_completed` 后才增加圈数和判断终点，避免最后一圈提前停车。

运行期间 OLED 只显示一个状态文本：普通循迹显示 `TRACKING`；正方形模式进入
150 ms前探或MPU原地转向后显示 `TURNING`；定航向模式显示 `HEADING`。黑线
数量、确认计数、重新武装、命令、圈数和 yaw 等运行调试信息均不再显示。

状态文本先写入9字节内存缓冲区，再由 `RaceControllerUI_Task()` 每10 ms最多刷新
一个发生变化的字符，并且该任务安排在当次循迹和电机控制之后。状态稳定时没有
任何 OLED I²C 传输。选择、完成和故障页面仍一次性绘制，因为这些阶段车辆不执行
循迹。MPU是两种模式判圈和自动停车的必要输入，并直接负责正方形的90°转向。

正方形模块只生成前进和转向命令，RaceController 统一通过
`ChassisDrive_SetMotion()` 执行。底盘初始化后保持失能，只有进入 `RUNNING`
前才使能；无圈数、完成、MPU/转角故障或命令被拒绝时立即停车并失能。电机命令
失败显示 `MOTOR ERROR`。RaceController 不再初始化 MotorBoard UART、配置旧驱动板
PID、请求 `$MSPD` 或解析其速度反馈。

## 启动舵机扫描

当前默认关闭启动舵机扫描，初始化后会直接进入完整的5000 ms定圈窗口。需要恢复
扫描时，将 `race_controller_config.h` 中的 `RACE_STARTUP_SERVO_ENABLED` 改为
`1` 并重新编译即可。

启用后，RaceController 初始化完成会先进入 `RACE_STATE_SERVO_ALIGNING`。这一阶段车辆保持
停车，`StartupServo_Task()` 每 50 ms 将 PB9 上的270°位置舵机移动5°：先从
初始化中心角回到0°，再持续执行 `0° -> 270° -> 0°` 往返扫描。

OpenMV UART 行匹配器产生停止事件后，StartupServo 不再更新角度，但不会关闭
TIMA0 PWM，因此舵机继续保持扭矩。RaceController 随后才调用
`RaceSelection_Init()`，完整的5000 ms定圈窗口从该时刻开始。

停止行的具体格式尚未确定，当前匹配函数默认返回 `false`。确定协议后只需修改
OpenMV 接收模块中的行匹配函数，普通距离数据不会触发舵机锁定。

## 修改新逻辑时的边界

- 调整比赛参数只修改 `race_controller_config.h`。
- 修改判圈算法优先扩展 `race_lap_tracker`，不要在状态机里复制 yaw 计算。
- 修改按键选择行为优先扩展 `race_selection`，不要把消抖重新写入主循环。
- 修改页面只调整 `race_controller_ui`，显示函数不负责状态转移。
- 修改正方形循迹优先调整 `square_line_tracker`，不要改动圆弧模式的 `LineWalking()`。
- 修改启动扫描轨迹只调整独立的 `BSP/Portable/StartupServo` 模块。
- 电机运动学混合集中在 `ChassisDrive`；PID、速度和巡线参数仍以现有模块为唯一来源。
- 不需要、也不允许为了这些 Portable 逻辑修改 SysConfig 生成文件。
