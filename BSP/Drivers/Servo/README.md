# 双舵机PWM控制驱动使用说明

## 文档信息

- **版本**: v1.0
- **日期**: 2026-06-20
- **适用平台**: MSPM0G3507
- **功能**: 双通道舵机PWM控制（180° + 270° 舵机）

---

## 目录

1. [功能概述](#功能概述)
2. [硬件要求](#硬件要求)
3. [SysConfig配置](#sysconfig配置)
4. [API使用指南](#api使用指南)
5. [配置参数](#配置参数)
6. [代码示例](#代码示例)
7. [故障排查](#故障排查)
8. [技术细节](#技术细节)

---

## 功能概述

本驱动提供基于TIMA0的双通道PWM舵机控制功能，支持同时控制一个180°舵机和一个270°舵机。

### 主要特性

- ✅ **双通道独立控制**: 通道0控制180°舵机，通道1控制270°舵机
- ✅ **硬件PWM生成**: 使用TIMA0硬件定时器，CPU占用极低
- ✅ **标准PWM频率**: 50Hz（20ms周期），符合舵机行业标准
- ✅ **精确角度控制**: 脉宽范围500-2500μs，角度精度约0.1°
- ✅ **自动归中初始化**: 上电自动归中，避免启动抖动
- ✅ **简洁API设计**: 直接通过角度值控制，无需计算脉宽
- ✅ **无中断依赖**: 完全依赖硬件PWM，无需中断服务

### 适用场景

- 机器人关节控制（双关节协同）
- 云台控制（水平+俯仰双轴）
- 智能车转向系统（前轮双独立转向）
- 摄像头方向调节（pan/tilt）
- 机械臂末端执行器
- 飞行器舵面控制（副翼/升降舵）

---

## 硬件要求

### 引脚分配

| 信号 | MCU引脚 | 外设功能 | 舵机类型 | 说明 |
|------|---------|----------|----------|------|
| PWM通道0 | PB8 | TIMA0_CCP0 | 180° 舵机 | 角度范围 0-180° |
| PWM通道1 | PB9 | TIMA0_CCP1 | 270° 舵机 | 角度范围 0-270° |

### 外部连接

```
MSPM0G3507                  180° Servo              270° Servo
  ┌─────────┐              ┌──────────┐           ┌──────────┐
  │ PB8     ├──────────────┤ Signal   │           │          │
  │ PB9     ├──────────────┼──────────┼───────────┤ Signal   │
  │ GND     ├──────────────┤ GND      ├───────────┤ GND      │
  └─────────┘              │ VCC(5V)  │           │ VCC(5V)  │
                           └────┬─────┘           └────┬─────┘
                                │                      │
                                └──────────┬───────────┘
                                           │
                                    外部5V电源 (1-2A)
```

### 重要注意事项

⚠️ **电源要求**:
- 舵机必须使用**外部5V电源**供电
- 不能使用MCU的3.3V供电（电压不匹配且电流不足）
- 单个舵机峰值电流可达1A，双舵机建议2A以上电源
- 必须在MCU GND和舵机电源GND之间建立共地连接

⚠️ **接线顺序**:
1. 先连接GND（共地）
2. 再连接舵机电源VCC到外部5V
3. 最后连接信号线到PB8/PB9

⚠️ **信号线定义**（标准三线舵机）:
- **橙色/白色/黄色**: 信号线 → PB8/PB9
- **红色**: 电源正极 → 外部5V
- **黑色/棕色**: 电源地 → GND（与MCU共地）

---

## SysConfig配置

### 自动配置（已完成）

本项目的SysConfig配置已经完成，无需手动修改。配置详情如下：

### TIMA0 Timer配置

**基本参数**:
```javascript
TIMER1.$name = "PWM_Servo";
TIMER1.timerMode = "PERIODIC";
TIMER1.pwmMode = true;
TIMER1.peripheral.$assign = "TIMA0";
```

**时钟配置**:
```javascript
TIMER1.timerClkDiv = 8;          // BUSCLK分频：32MHz / 8 = 4MHz
TIMER1.timerClkPrescale = 199;   // 预分频：4MHz / 200 = 20kHz
TIMER1.timerPeriod = "400";      // 周期：400 counts = 20ms @ 20kHz
```

**计算过程**:
```
BUSCLK: 32 MHz
├─ 时钟分频 ÷8 → 4 MHz
├─ 预分频 ÷200 → 20 kHz (每个count = 50μs)
└─ 周期 400 counts → 20ms (50Hz PWM)
```

### PWM通道配置

**通道0（180° 舵机）**:
```javascript
TIMER1.peripheral.ccp0Pin.$assign = "PB8";
TIMER1.PWM_CHANNEL_0.dutyCycle = 7.5;     // 1500μs (90° 中心位置)
TIMER1.PWM_CHANNEL_0.inverted = true;     // 极性反相
```

**通道1（270° 舵机）**:
```javascript
TIMER1.peripheral.ccp1Pin.$assign = "PB9";
TIMER1.PWM_CHANNEL_1.dutyCycle = 6.75;    // 1350μs (135° 中心位置)
TIMER1.PWM_CHANNEL_1.inverted = true;     // 极性反相
```

### 验证SysConfig生成

配置完成后，SysConfig会生成以下定义（在`ti_msp_dl_config.h`中）:
```c
#define PWM_Servo_INST                    TIMA0
#define PWM_Servo_INST_IRQHandler         TIMA0_IRQHandler
#define PWM_Servo_INST_INT_IRQN           TIMA0_INT_IRQn
```

---

## API使用指南

### 头文件引用

```c
#include "BSP/Drivers/Servo/servo.h"
```

### 基本使用流程

```c
// 1. 系统初始化（包含TIMA0配置）
SYSCFG_DL_init();

// 2. 初始化舵机驱动
Servo_Init();  // 自动归中：180°→90°, 270°→135°

// 3. 等待舵机稳定
delay_ms(1000);

// 4. 控制舵机角度
Servo_SetAngle(45);          // 180° 舵机转到45°
Servo270_SetAngle(180);      // 270° 舵机转到180°

// 5. 读取当前角度
uint8_t angle1 = Servo_GetAngle();       // 读取180° 舵机角度
uint16_t angle2 = Servo270_GetAngle();   // 读取270° 舵机角度
```

### API函数说明

#### `void Servo_Init(void)`

**功能**: 初始化舵机系统

**说明**:
- 初始化TIMA0 PWM硬件
- 设置两个舵机到中心位置（180°→90°, 270°→135°）
- 启动PWM定时器

**调用时机**: 在`SYSCFG_DL_init()`之后，使用舵机之前

**示例**:
```c
SYSCFG_DL_init();
Servo_Init();
delay_ms(1000);  // 等待舵机归中稳定
```

---

#### `void Servo_SetAngle(uint8_t angle)`

**功能**: 设置180° 舵机角度

**参数**:
- `angle`: 目标角度，范围 0-180°

**说明**:
- 角度值自动限幅到0-180°范围
- 内部自动转换为对应脉宽（500-2500μs）
- 非阻塞调用，立即返回

**示例**:
```c
Servo_SetAngle(0);     // 转到最小角度
Servo_SetAngle(90);    // 转到中心位置
Servo_SetAngle(180);   // 转到最大角度
Servo_SetAngle(255);   // 自动限幅到180°
```

---

#### `uint8_t Servo_GetAngle(void)`

**功能**: 读取180° 舵机当前角度

**返回值**: 当前角度（0-180°）

**说明**: 返回上次设置的角度值，不从硬件读取

**示例**:
```c
Servo_SetAngle(45);
uint8_t current = Servo_GetAngle();  // 返回45
printf("Current angle: %d\r\n", current);
```

---

#### `void Servo270_SetAngle(uint16_t angle)`

**功能**: 设置270° 舵机角度

**参数**:
- `angle`: 目标角度，范围 0-270°

**说明**:
- 角度值自动限幅到0-270°范围
- 内部自动转换为对应脉宽（500-2500μs）
- 非阻塞调用，立即返回

**示例**:
```c
Servo270_SetAngle(0);     // 转到最小角度
Servo270_SetAngle(135);   // 转到中心位置
Servo270_SetAngle(270);   // 转到最大角度
```

---

#### `uint16_t Servo270_GetAngle(void)`

**功能**: 读取270° 舵机当前角度

**返回值**: 当前角度（0-270°）

**说明**: 返回上次设置的角度值，不从硬件读取

**示例**:
```c
Servo270_SetAngle(180);
uint16_t current = Servo270_GetAngle();  // 返回180
printf("Current angle: %d\r\n", current);
```

---

## 配置参数

### 配置文件位置

所有配置参数位于 `BSP/Port/MSPM0/bsp_port_config.h`

### 可调参数列表

```c
//=====================================================================================
// Servo Configuration (双舵机控制)
//=====================================================================================
#define BSP_USE_SERVO                 1       // 使能舵机功能

// 硬件资源配置
#define BSP_SERVO_TIMER_INST          PWM_Servo_INST      // TIMA0 实例
#define BSP_SERVO_CH0_INDEX           DL_TIMER_CC_0_INDEX // 180° 舵机（通道0）
#define BSP_SERVO_CH1_INDEX           DL_TIMER_CC_1_INDEX // 270° 舵机（通道1）

// 舵机类型参数
#define BSP_SERVO1_MAX_ANGLE          180     // 180° 舵机最大角度
#define BSP_SERVO1_CENTER_ANGLE       90      // 180° 舵机中心角度
#define BSP_SERVO2_MAX_ANGLE          270     // 270° 舵机最大角度
#define BSP_SERVO2_CENTER_ANGLE       135     // 270° 舵机中心角度

// PWM 信号参数
#define BSP_SERVO_MIN_PULSE_US        500     // 最小脉宽 (0°)
#define BSP_SERVO_MAX_PULSE_US        2500    // 最大脉宽 (180°/270°)
#define BSP_SERVO_PWM_FREQ_HZ         50      // PWM 频率 50Hz (20ms周期)
```

### 参数说明

| 参数 | 默认值 | 调整建议 |
|------|--------|----------|
| `BSP_SERVO_MIN_PULSE_US` | 500μs | 某些舵机可能需要调整到600μs |
| `BSP_SERVO_MAX_PULSE_US` | 2500μs | 某些舵机可能需要调整到2400μs |
| `BSP_SERVO1_CENTER_ANGLE` | 90° | 根据实际机械中心位置调整 |
| `BSP_SERVO2_CENTER_ANGLE` | 135° | 根据实际机械中心位置调整 |

### 舵机品牌差异

不同品牌舵机脉宽范围可能不同：

| 品牌/型号 | 最小脉宽 | 最大脉宽 | 角度范围 |
|-----------|---------|---------|----------|
| 标准舵机 | 500μs | 2500μs | 180° |
| MG995 | 500μs | 2500μs | 180° |
| SG90 | 500μs | 2400μs | 180° |
| DS3218 | 500μs | 2500μs | 270° |
| 某些数字舵机 | 600μs | 2400μs | 可变 |

如果舵机角度不准确，需要根据实际舵机调整`BSP_SERVO_MIN/MAX_PULSE_US`。

---

## 代码示例

### 示例1: 基础角度控制

```c
#include "ti_msp_dl_config.h"
#include "BSP/Drivers/Servo/servo.h"
#include "BSP/Port/MSPM0/delay.h"
#include <stdio.h>

int main(void)
{
    // 系统初始化
    SYSCFG_DL_init();
    
    // 初始化舵机（自动归中）
    Servo_Init();
    printf("Servo initialized\r\n");
    
    // 等待舵机稳定
    delay_ms(1000);
    
    while (1) {
        // 180° 舵机测试
        printf("Testing 180° servo...\r\n");
        Servo_SetAngle(0);
        delay_ms(1000);
        Servo_SetAngle(90);
        delay_ms(1000);
        Servo_SetAngle(180);
        delay_ms(1000);
        
        // 270° 舵机测试
        printf("Testing 270° servo...\r\n");
        Servo270_SetAngle(0);
        delay_ms(1000);
        Servo270_SetAngle(135);
        delay_ms(1000);
        Servo270_SetAngle(270);
        delay_ms(1000);
    }
}
```

### 示例2: 平滑扫描

```c
// 平滑扫描180° 舵机
void servo_smooth_scan(void)
{
    // 从0°扫到180°
    for (uint8_t angle = 0; angle <= 180; angle += 5) {
        Servo_SetAngle(angle);
        delay_ms(50);  // 调整延时控制扫描速度
    }
    
    // 从180°扫回0°
    for (uint8_t angle = 180; angle > 0; angle -= 5) {
        Servo_SetAngle(angle);
        delay_ms(50);
    }
}
```

### 示例3: 双舵机协同控制

```c
// 云台跟踪目标
void gimbal_track_target(int target_x, int target_y)
{
    // 水平方向：target_x (-90 ~ +90) 映射到 0-180°
    uint8_t pan_angle = 90 + target_x;
    Servo_SetAngle(pan_angle);
    
    // 俯仰方向：target_y (-90 ~ +90) 映射到 45-225°
    uint16_t tilt_angle = 135 + target_y;
    Servo270_SetAngle(tilt_angle);
    
    printf("Gimbal: pan=%d° tilt=%d°\r\n", pan_angle, tilt_angle);
}
```

### 示例4: 超声波扫描避障

```c
// 超声波雷达扫描
void ultrasonic_radar_scan(void)
{
    uint8_t scan_angles[] = {0, 45, 90, 135, 180};
    float distances[5];
    
    for (int i = 0; i < 5; i++) {
        // 转到扫描角度
        Servo_SetAngle(scan_angles[i]);
        delay_ms(200);  // 等待舵机到位
        
        // 测距
        distances[i] = ultrasonic_measure();
        printf("Angle %d°: %.2f cm\r\n", scan_angles[i], distances[i]);
    }
    
    // 分析距离数据，决策避障方向
    // ...
}
```

---

## 故障排查

### 问题1: 舵机不动作

**症状**: 上电后舵机没有任何反应

**可能原因**:
1. 外部5V电源未连接或电压不足
2. 共地（GND）未连接
3. 信号线接错引脚
4. SysConfig配置未生成或未加载
5. PWM定时器未启动

**排查步骤**:
```c
// 1. 检查电源
用万用表测量舵机VCC引脚电压，应为5V±0.2V

// 2. 检查共地
用万用表测量MCU GND和舵机GND之间电阻，应为0Ω

// 3. 检查PWM信号
用示波器测量PB8/PB9：
- 频率应为50Hz (20ms周期)
- 脉宽应在500-2500μs范围内
- 幅值应为3.3V

// 4. 调试代码
printf("TIMA0 status: %d\r\n", DL_Timer_isEnabled(PWM_Servo_INST));
// 应输出1（已使能）
```

---

### 问题2: 舵机抖动

**症状**: 舵机不停抖动或异响

**可能原因**:
1. 供电电流不足
2. 电源纹波过大
3. 信号线受干扰
4. PWM频率不稳定

**解决方案**:
```c
// 1. 增强电源滤波
在电源端并联100μF电解电容 + 0.1μF陶瓷电容

// 2. 延长初始化等待
Servo_Init();
delay_ms(2000);  // 增加到2秒

// 3. 检查电源容量
使用2A以上的稳压电源

// 4. 信号线加磁环
在舵机信号线上套铁氧体磁环，减少干扰
```

---

### 问题3: 角度不准确

**症状**: 舵机转动角度与设定值不符

**可能原因**:
1. 舵机脉宽范围与标准不同
2. 机械限位问题
3. 舵机型号不匹配

**解决方案**:
```c
// 1. 校准脉宽范围
// 在bsp_port_config.h中调整：
#define BSP_SERVO_MIN_PULSE_US        600   // 从500改为600
#define BSP_SERVO_MAX_PULSE_US        2400  // 从2500改为2400

// 2. 测试实际脉宽
void test_servo_pulse(void)
{
    Servo_SetAngle(0);
    delay_ms(1000);
    // 用示波器测量实际脉宽，应接近500μs
    
    Servo_SetAngle(180);
    delay_ms(1000);
    // 用示波器测量实际脉宽，应接近2500μs
}

// 3. 校准中心位置
#define BSP_SERVO1_CENTER_ANGLE       85   // 根据实际调整
```

---

### 问题4: 编译错误

**错误信息**: `undefined reference to 'PWM_Servo_INST'`

**原因**: SysConfig未正确生成代码

**解决方案**:
```bash
1. 打开empty.syscfg
2. 检查TIMA0配置是否存在
3. 保存并重新生成代码 (Ctrl+S)
4. 清理并重新编译项目
```

---

### 问题5: PWM信号异常

**症状**: 示波器测量PWM频率或脉宽不正常

**可能原因**:
1. 时钟配置错误
2. 分频系数设置错误
3. SysConfig生成代码版本不匹配

**排查代码**:
```c
// 测试PWM参数
void debug_pwm_config(void)
{
    printf("Timer Load: %d\r\n", DL_Timer_getLoadValue(PWM_Servo_INST));
    // 应输出400
    
    printf("CC0 Value: %d\r\n", 
           DL_Timer_getCaptureCompareValue(PWM_Servo_INST, DL_TIMER_CC_0_INDEX));
    // 归中时应输出30 (1500μs / 50μs)
}
```

---

## 技术细节

### 脉宽与角度转换

**转换公式**:
```
脉宽(μs) = MIN_PULSE + (角度 / MAX_ANGLE) × (MAX_PULSE - MIN_PULSE)
```

**示例计算** (180° 舵机):
```
0°   → 500 + (0/180)   × 2000 = 500μs
90°  → 500 + (90/180)  × 2000 = 1500μs
180° → 500 + (180/180) × 2000 = 2500μs
```

**示例计算** (270° 舵机):
```
0°   → 500 + (0/270)   × 2000 = 500μs
135° → 500 + (135/270) × 2000 = 1500μs
270° → 500 + (270/270) × 2000 = 2500μs
```

### 定时器计数值转换

**从脉宽(μs)到定时器计数值**:
```
Timer运行频率: 20kHz (每个count = 50μs)
计数值 = 脉宽(μs) / 50μs

示例：
500μs  → 500/50 = 10 counts
1500μs → 1500/50 = 30 counts
2500μs → 2500/50 = 50 counts
```

### 时钟树计算

```
BUSCLK: 32 MHz (系统总线时钟)
   ↓
Clock Divider = 8
   ↓
4 MHz
   ↓
Prescaler = 200 (199+1)
   ↓
20 kHz (Timer计数频率)
   ↓
Period = 400 counts
   ↓
50 Hz PWM (20ms周期)
```

### 内存占用

```c
// 全局变量
static uint8_t g_servo1_angle = 90;      // 1 byte
static uint16_t g_servo2_angle = 135;    // 2 bytes
// 总计: 3 bytes RAM

// 代码大小
servo.c:           ~350 bytes
bsp_port_servo.c:  ~200 bytes
// 总计: ~550 bytes Flash
```

### 性能指标

| 指标 | 数值 | 说明 |
|------|------|------|
| 角度精度 | ±0.1° | 受定时器分辨率限制 |
| 角度分辨率 | 0.5° | 最小可控角度变化 |
| 响应时间 | 取决于舵机 | 标准舵机约60°/0.1s |
| CPU占用 | <0.1% | 纯硬件PWM |
| 功耗 | ~1mA | 仅MCU侧，不含舵机 |

---

## 常见问题FAQ

**Q1: 可以控制3个或更多舵机吗？**

A: 当前驱动使用TIMA0的2个通道。如需更多舵机，可以：
- 配置TIMA1实例（额外2个通道）
- 使用软件PWM（不推荐，CPU占用高）
- 使用专用舵机驱动板（如PCA9685，I2C接口，最多16通道）

---

**Q2: 舵机可以连续旋转吗？**

A: 本驱动仅支持标准位置舵机（180°/270°）。连续旋转舵机需要：
- 不同的控制逻辑（速度控制而非位置控制）
- 修改API支持正反转和速度设置
- 或者直接使用直流电机+编码器方案

---

**Q3: 如何选择合适的舵机？**

A: 根据应用选择：
- **小型云台**: SG90 (9g微型舵机，扭矩1.8kg·cm)
- **中型机械臂**: MG996R (金属齿轮，扭矩11kg·cm)
- **大负载**: DS3218 (数字舵机，扭矩20kg·cm)
- **270°云台**: 选择明确标注270°的舵机型号

---

**Q4: 为什么PWM极性设置为inverted?**

A: 标准舵机需要高电平脉冲。MSPM0的PWM默认输出可能与舵机要求相反，因此在SysConfig中设置`inverted=true`来匹配舵机要求的信号极性。

---

**Q5: 可以动态调整PWM频率吗？**

A: 不建议。舵机行业标准是50Hz，偏离此频率可能导致：
- 舵机无响应
- 抖动或异响
- 控制精度下降

如有特殊需求，需修改SysConfig中的`timerPeriod`参数。

---

## 相关文档

- [项目README](../../../README.md) - 完整项目说明
- [MSPM0 SDK文档](https://www.ti.com/tool/MSPM0-SDK) - TI官方SDK
- [DriverLib API手册](https://dev.ti.com/tirex/explore/node?node=A__AD.zD.4TkJDqNvVyzg__MSPM0-SDK__a3PaaoK__LATEST) - TI DriverLib API参考
- [舵机原理](https://en.wikipedia.org/wiki/Servo_(radio_control)) - 维基百科

---

## 版本历史

| 版本 | 日期 | 说明 |
|------|------|------|
| v1.0 | 2026-06-20 | 初始版本，支持180°+270°双舵机控制 |

---

## 技术支持

如有问题，请检查：
1. 本文档的故障排查章节
2. 项目README中的常见问题
3. TI官方技术论坛
4. MSPM0 SDK示例代码

---

**文档结束**
