# MSPM0 小车功能模块封装设计

> 目标：把当前 EightWayTrack 工程整理成可复制的小车功能包。适用场景是后续仍使用 MSPM0 系列和 TI DriverLib/SysConfig，但可能更换板子、外设实例或引脚。

---

## 1. 封装目标与边界

### 1.1 目标

当前工程已经能完成灰度巡线、电机控制、OpenMV 距离调速、OLED 显示等功能，但模块与具体板级配置耦合较紧。封装后的目标是：

- 换 MSPM0 板子或换引脚时，主要修改 SysConfig 和 `BSP/Port/MSPM0/`。
- 巡线算法、OpenMV 解析、OLED 显示逻辑、电机协议解析尽量直接复制复用。
- 主程序从大量硬件细节中解放出来，只负责初始化和周期调用。
- 保留当前功能行为，先做结构解耦，不做大规模算法重写。

### 1.2 硬边界：电机配置不修改

本设计明确不修改电机配置相关逻辑：

- 不改 `MOTOR_TYPE` 的含义。
- 不改 `Set_Motor()` 内的电机类型、减速比、磁环线、轮径、死区配置。
- 不改 `send_motor_PID(1.9, 0.2, 0.8)` 等驱动板 PID 配置策略。
- 不改 `$mtype`、`$deadzone`、`$mline`、`$mphase`、`$wdiameter`、`$mpid`、`$spd`、`$MSPD` 等电机协议帧格式。
- 不把电机配置参数迁移到新的统一配置结构体。

允许做的事情只有一类：把电机 UART 的底层发送、接收、中断喂字节适配出来，方便以后换 UART 实例或引脚。

---

## 2. 当前代码耦合点

当前代码中主要有以下耦合点，后续封装时优先处理。

| 模块 | 当前位置 | 耦合点 | 后续处理方向 |
| --- | --- | --- | --- |
| 灰度传感器 | `BSP/grayscale_sensor/` | 头文件直接依赖 `ti_msp_dl_config.h`、`GrayS_PORT`、`GrayS_PIN_*`、`DL_GPIO_*` | GPIO 读写改走 `BSP/Port/MSPM0/` 适配接口 |
| OLED | `BSP/OLED/` | 直接使用 `I2C_1_INST` 和 `I2C_WriteByte()` | I2C 写接口改走 port 层，OLED 只关心地址和数据 |
| OpenMV 距离接收 | `BSP/openmv/bsp_openmv_usart.c` | ISR 写死 `UART_3_INST_IRQHandler()`、`UART_3_INST` | 解析器与 UART ISR 分离，ISR 只喂字节 |
| OpenMV 完整协议 | `BSP/openmv/yb_protocol.c` | 直接 include `app_motor.h` 并调用动作函数 | 协议解析保持可复用，动作回调后续再逐步隔离 |
| 巡线算法 | `BSP/Eight_Tracking/app_irtracking.c` | `LineWalking()` 直接调用 `Motion_Car_Control()` | 后续改为输出控制量，或通过回调调用运动控制 |
| 电机底层串口 | `BSP/Motor/bsp_motor_usart.c` | 直接绑定 `UART_1_INST`、DMA CH0、IRQHandler | 只抽 UART/DMA 发送和 RX 喂字节，不动电机配置 |
| 主循环 | `empty.c` | 直接串联所有模块和硬件中断使能 | 后续整理成可复用 `car_system_init()` / `car_system_loop()` |
| 延时 | `BSP/delay.*` | 依赖 SysConfig 的 SysTick 初始化 | 保留 MSPM0 port 实现，对上提供统一延时接口 |

---

## 3. BSP 内三层结构

所有封装层都放在 `BSP/` 内，不新建顶层 `Modules/` 或 `Port/` 目录。

建议目标结构：

```text
BSP/
├── Portable/
│   ├── CarCore/
│   │   ├── car_core.c
│   │   └── car_core.h
│   ├── LineTracker/
│   │   ├── line_tracker.c
│   │   └── line_tracker.h
│   ├── PID/
│   │   ├── pid.c
│   │   └── pid.h
│   └── OpenMV/
│       ├── openmv_distance_parser.c
│       ├── openmv_distance_parser.h
│       ├── yb_protocol.c
│       └── yb_protocol.h
│
├── Drivers/
│   ├── GrayscaleSensor/
│   │   ├── grayscale_sensor.c
│   │   └── grayscale_sensor.h
│   ├── OLED_SSD1306/
│   │   ├── oled_ssd1306.c
│   │   ├── oled_ssd1306.h
│   │   └── oledfont.h
│   └── MotorBoard/
│       ├── app_motor.c
│       ├── app_motor.h
│       ├── app_motor_usart.c
│       ├── app_motor_usart.h
│       ├── bsp_motor_usart.c
│       └── bsp_motor_usart.h
│
└── Port/
    └── MSPM0/
        ├── bsp_port_mspm0.c
        ├── bsp_port_mspm0.h
        ├── bsp_port_config.h
        └── bsp_irq_mspm0.c
```

### 3.1 `BSP/Portable/`

纯功能逻辑层，原则上不直接 include `ti_msp_dl_config.h`，不直接访问 `UART_x_INST`、`I2C_x_INST`、`GrayS_*`。

适合放：

- 巡线误差计算和 PID。
- OpenMV 简单距离文本解析。
- OpenMV 完整协议解析。
- 小车主流程状态机。

### 3.2 `BSP/Drivers/`

设备驱动层，描述“这类设备怎么用”，但不直接绑定某个板子的具体引脚。

适合放：

- 8 路灰度传感器驱动。
- SSD1306 OLED 驱动。
- 电机驱动板协议收发。

注意：电机驱动板当前配置逻辑保留原样，只把底层 UART 发送入口适配出来。

### 3.3 `BSP/Port/MSPM0/`

板级适配层，唯一允许直接依赖 `ti_msp_dl_config.h` 和 SysConfig 生成宏的层。

适合放：

- GPIO 写地址线、读 OUT。
- I2C 写 OLED。
- UART1 电机发送、UART1 RX 中断喂字节。
- UART3 OpenMV RX 中断喂字节。
- DMA CH0 设置。
- SysTick 延时。
- NVIC 中断使能。

换 MSPM0 新板子时，主要修改这里和 `empty.syscfg`。

---

## 4. BSP Port 适配接口草案

接口命名建议统一以 `bsp_port_` 开头，强调这是板级适配，不是通用算法。

### 4.1 延时接口

```c
void bsp_port_delay_us(uint32_t us);
void bsp_port_delay_ms(uint32_t ms);
```

用途：

- 灰度传感器通道切换后的稳定延时。
- 电机配置命令之间的延时。
- 其他设备初始化等待。

### 4.2 GPIO 接口

```c
void bsp_port_grayscale_select(uint8_t channel);
uint8_t bsp_port_grayscale_read_out(void);
```

用途：

- 屏蔽 `GrayS_PORT`、`GrayS_PIN_0_PIN`、`DL_GPIO_setPins()` 等板级细节。
- 灰度传感器驱动只需要调用“选择通道”和“读取 OUT”。

### 4.3 电机 UART 接口

```c
void bsp_port_motor_uart_write(const uint8_t *data, uint16_t len);
void bsp_port_motor_uart_enable_irq(void);
void bsp_port_motor_uart_rx_feed(uint8_t byte);
```

约束：

- `bsp_port_motor_uart_write()` 内部可以继续使用 UART1 DMA。
- `bsp_port_motor_uart_rx_feed()` 最终喂给现有 `Deal_Control_Rxtemp(byte)`。
- 不修改 `Set_Motor()`、`send_motor_PID()`、`Contrl_Speed()`、`Deal_data_real()` 的业务行为。

### 4.4 OpenMV UART 接口

```c
void bsp_port_openmv_uart_enable_irq(void);
void bsp_port_openmv_rx_feed(uint8_t byte);
```

用途：

- UART3 ISR 从硬件读到 1 字节后，只调用 `bsp_port_openmv_rx_feed(byte)`。
- OpenMV 距离解析器不再知道 `UART_3_INST`。

### 4.5 I2C 接口

```c
int bsp_port_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
int bsp_port_i2c_write_multi(uint8_t dev_addr, const uint8_t *data, uint8_t len);
```

用途：

- OLED 驱动只写命令和数据，不直接知道 `I2C_1_INST`。
- 新板子换 I2C0/I2C1 或换引脚时，只改 port 层。

---

## 5. 主要模块接口设计

### 5.1 灰度传感器

目标接口：

```c
#define GRAYSCALE_SENSOR_CHANNELS 8

void grayscale_sensor_init(void);
void grayscale_sensor_read_all(uint16_t sensor_values[GRAYSCALE_SENSOR_CHANNELS]);
uint16_t grayscale_sensor_read_single(uint8_t channel);
```

内部逻辑：

```text
grayscale_sensor_read_all()
  -> bsp_port_grayscale_select(channel)
  -> bsp_port_delay_us(50)
  -> bsp_port_grayscale_read_out()
```

迁移原则：

- 当前 `SENSOR_OUT_READ()` 的黑白线极性先保持不变。
- 后续如果要支持不同极性，可在 `BSP/Port/MSPM0/bsp_port_config.h` 放一个宏，例如 `BSP_GRAYSCALE_ACTIVE_LOW`。

### 5.2 巡线算法

目标接口：

```c
typedef struct {
    int base_speed;
    float kp;
    float ki;
    float kd;
} line_tracker_config_t;

typedef struct {
    int err;
    int turn_output;
    int target_speed;
} line_tracker_output_t;

void line_tracker_init(const line_tracker_config_t *config);
line_tracker_output_t line_tracker_update(const uint16_t sensor_data[8]);
void line_tracker_set_base_speed(int speed);
```

迁移原则：

- 第一阶段可以继续保留 `LineWalking()`，只在内部逐步拆出 `line_tracker_update()`。
- 后续理想状态是巡线模块只输出 `target_speed` 和 `turn_output`，由 CarCore 再调用 `Motion_Car_Control()`。

### 5.3 电机驱动板

电机配置不重构，保持现有接口：

```c
void Set_Motor(int MOTOR_TYPE);
void send_motor_PID(float P, float I, float D);
void send_upload_data(bool ALLEncoder_Switch, bool TenEncoder_Switch, bool Speed_Switch);
void Contrl_Speed(int16_t M1_speed, int16_t M2_speed, int16_t M3_speed, int16_t M4_speed);
void Deal_Control_Rxtemp(uint8_t rxtemp);
void Deal_data_real(void);
```

允许调整的底层调用：

```text
Contrl_Speed()
  当前: UART_Console_write(...)
  后续: bsp_port_motor_uart_write(...)
```

行为要求：

- 速度帧格式不变。
- 速度反馈 `g_Speed[4]` 不变。
- `g_recv_flag` 机制不变。
- DMA 发送可继续放在 MSPM0 port 层。

### 5.4 OpenMV 距离解析

目标接口：

```c
void openmv_distance_parser_init(void);
void openmv_distance_parser_feed(uint8_t byte);
uint8_t openmv_distance_take(int *distance_cm);
```

替代当前全局变量：

```text
当前: openmv_distance + openmv_new_data
后续: openmv_distance_take(&distance_cm)
```

迁移时可以先兼容保留 `openmv_distance` 和 `openmv_new_data`，避免一次性改动 `empty.c`。

### 5.5 OLED SSD1306

目标接口：

```c
void oled_ssd1306_init(void);
void oled_ssd1306_clear(void);
void oled_ssd1306_show_str(uint8_t x, uint8_t y, const char *str, uint8_t text_size);
```

内部写接口：

```text
WriteCmd(cmd)  -> bsp_port_i2c_write_byte(0x3C, 0x00, cmd)
WriteData(dat) -> bsp_port_i2c_write_byte(0x3C, 0x40, dat)
```

### 5.6 CarCore 主流程

目标接口：

```c
void car_system_init(void);
void car_system_loop(void);
```

建议职责：

```text
car_system_init()
  -> 调试串口 / SysConfig 初始化仍可由 main 或 port 层负责
  -> 使能电机 UART / OpenMV UART
  -> OLED 初始化
  -> send_upload_data(false, false, true)
  -> Set_Motor(MOTOR_TYPE)
  -> send_motor_PID(1.9, 0.2, 0.8)

car_system_loop()
  -> 读取灰度
  -> 处理电机反馈
  -> 处理 OpenMV 距离调速
  -> 巡线计算
  -> Motion_Car_Control()
  -> 定期 OLED 刷新
```

注意：`Set_Motor()` 和 `send_motor_PID()` 调用仍使用现有配置，不搬迁、不改值。

---

## 6. 当前代码到新结构迁移对照

| 当前文件 | 目标位置 | 处理方式 |
| --- | --- | --- |
| `BSP/delay.c/.h` | `BSP/Port/MSPM0/` | 作为 `bsp_port_delay_us/ms` 的 MSPM0 实现 |
| `BSP/grayscale_sensor/*` | `BSP/Drivers/GrayscaleSensor/` | 去掉对 SysConfig GPIO 宏的直接依赖，改调 port 接口 |
| `BSP/OLED/OLED.*` | `BSP/Drivers/OLED_SSD1306/` | OLED 逻辑保留，I2C 写操作改调 port 接口 |
| `BSP/Eight_Tracking/pid.*` | `BSP/Portable/PID/` | 基本可直接移动 |
| `BSP/Eight_Tracking/app_irtracking.*` | `BSP/Portable/LineTracker/` | 先拆出误差/PID输出，再逐步去掉对电机控制的直接调用 |
| `BSP/openmv/bsp_openmv_usart.*` | `BSP/Portable/OpenMV/` + `BSP/Port/MSPM0/` | 距离解析留 Portable，UART ISR 留 Port |
| `BSP/openmv/yb_protocol.*` | `BSP/Portable/OpenMV/` | 先移动，后续再把动作函数改回调 |
| `BSP/Motor/app_motor.*` | `BSP/Drivers/MotorBoard/` | 保留行为，电机配置不改 |
| `BSP/Motor/app_motor_usart.*` | `BSP/Drivers/MotorBoard/` | 保留协议和解析，发送入口后续改 port |
| `BSP/Motor/bsp_motor_usart.*` | `BSP/Drivers/MotorBoard/` + `BSP/Port/MSPM0/` | 协议层保留，UART/DMA 硬件细节移到 port |
| `empty.c` | `empty.c` + `BSP/Portable/CarCore/` | 主循环逐步收敛到 `car_system_init/loop` |

---

## 7. 换 MSPM0 新板子时的修改清单

### 7.1 需要修改

- `empty.syscfg`
  - UART0 调试串口实例和引脚。
  - UART 电机串口实例和引脚。
  - UART OpenMV 串口实例和引脚。
  - OLED I2C 实例和引脚。
  - 灰度传感器 AD0/AD1/AD2/OUT 引脚。
  - DMA 通道和 UART TX 触发源。
- `BSP/Port/MSPM0/bsp_port_config.h`
  - 将 SysConfig 生成的实例宏映射到统一 port 接口。
  - 配置灰度传感器极性。
  - 配置 OLED 地址。
- `BSP/Port/MSPM0/bsp_irq_mspm0.c`
  - 对应新 UART 实例的 IRQHandler 名称。
  - RX 中断读取字节后喂给对应解析函数。

### 7.2 不需要修改

- 巡线误差表和 PID 逻辑。
- OpenMV 简单距离文本解析逻辑。
- OLED SSD1306 命令序列和字库。
- 电机协议帧格式。
- `Set_Motor()` 内的电机配置。
- `send_motor_PID()` 的配置策略。
- `Contrl_Speed()` 的四轮速度语义。
- `Deal_data_real()` 对 `$MSPD/$MAll/$MTEP` 的解析行为。

---

## 8. 分阶段实施建议

### 阶段 1：建立 Port 层，不改变功能

目标：

- 新建 `BSP/Port/MSPM0/`。
- 封装 GPIO、I2C、UART、DMA、延时接口。
- 原模块先不移动，只逐步把底层访问替换为 port 接口。

验收：

- 编译通过。
- 小车原有灰度巡线、电机速度反馈、OLED、OpenMV 距离调速行为不变。
- 电机配置逻辑没有任何行为变化。

### 阶段 2：灰度、OLED、OpenMV 解耦

目标：

- 灰度传感器不再直接使用 `GrayS_*` 宏。
- OLED 不再直接使用 `I2C_1_INST`。
- OpenMV 距离解析器不再直接拥有 `UART_3_INST_IRQHandler()`。

验收：

- 换 I2C/UART/GPIO 宏时，只改 port 层。
- 原 `empty.c` 主流程仍可运行。

### 阶段 3：整理 CarCore

目标：

- 把 `empty.c` 中的业务主循环收敛为 `car_system_init()` 和 `car_system_loop()`。
- `empty.c` 只保留系统启动和无限循环。

验收：

```c
int main(void)
{
    car_system_init();
    while (1) {
        car_system_loop();
    }
}
```

### 阶段 4：目录迁移

目标：

- 按 `BSP/Portable/`、`BSP/Drivers/`、`BSP/Port/MSPM0/` 整理文件。
- 更新 include 路径和 CCS 工程文件。

验收：

- 目录结构清晰。
- 新项目复制 `BSP/Portable/`、`BSP/Drivers/` 和 `BSP/Port/MSPM0/` 后，只需要改 port 配置即可适配新板子。

---

## 9. 后续实施注意事项

- 不建议一次性移动所有文件。先抽接口、再替换调用，最后移动目录。
- 每完成一个模块解耦，都应烧录验证一次，避免多个问题叠在一起。
- `ti_msp_dl_config.h` 只应出现在 `BSP/Port/MSPM0/` 和少量过渡期旧文件中。
- ISR 中仍然只做轻量处理：读取字节、喂状态机、置标志，不做 `strtok()`、OLED 刷新等重操作。
- OLED 刷新保持低频，避免 I2C 阻塞影响巡线。
- `scheduler.c` 若未来启用，需要先统一 SysTick 使用策略，避免和 `delay_us/delay_ms` 的 1 us tick 冲突。

---

## 10. 最终状态示意

理想最终依赖方向：

```text
empty.c
  -> BSP/Portable/CarCore
       -> BSP/Portable/LineTracker
       -> BSP/Portable/OpenMV
       -> BSP/Drivers/GrayscaleSensor
       -> BSP/Drivers/OLED_SSD1306
       -> BSP/Drivers/MotorBoard
            -> BSP/Port/MSPM0
```

依赖规则：

- 上层可以调用下层。
- 下层不能反向 include 上层。
- `Portable` 不直接访问 MCU 寄存器和 SysConfig 宏。
- `Drivers` 尽量不直接访问 SysConfig 宏。
- `Port/MSPM0` 是硬件绑定集中区。

