# WHEELTEC APP 蓝牙串口模块

## 模块边界

本模块把 HC-05 类透明串口链路封装为可复用的 WHEELTEC APP 命令、参数和遥测接口。它负责：

- UART2 字节收发与错误计数；
- 固定容量 RX/TX 环形队列；
- WHEELTEC 单字节命令和参数帧解析；
- A/B/C 遥测帧格式化；
- 500 ms 链路超时和安全停止状态；
- 主从蓝牙间每100 ms一次的PING/ACK连接确认；
- `@BT:CMD:<字符>`主机到从机字符命令帧和16项接收FIFO；
- 队列、解析和 UART 错误统计。

底层蓝牙模块不选择比赛模式，也不直接控制电机、OLED或巡线逻辑。当前
RaceController只调用上层BluetoothLink进行连接确认和状态显示，不消费WHEELTEC
运动命令快照。

## 已确认硬件配置

| 项目 | 实际配置 |
| --- | --- |
| SysConfig 名称 | `BLUETOOTH_UART` |
| UART实例 | UART2 |
| MCU TX | PA21，连接蓝牙模块 RXD |
| MCU RX | PA22，连接蓝牙模块 TXD |
| 数据格式 | 9600 bit/s，8-N-1，无硬件流控 |
| 时钟 | MFCLK 4 MHz，分频 `/1` |
| 生成实际波特率 | 9598.08 bit/s |
| 接收 | RX中断，FIFO阈值一字节 |
| NVIC优先级 | `Bluetooth_Init()` 中设置为2 |
| DMA | 不使用；DMA_CH0继续归UART1电机发送 |

必须连接公共地。模块供电电压和串口逻辑电平需要按实际蓝牙板型号确认；MSPM0 UART引脚按3.3 V逻辑使用。

## 目录结构

```text
BSP/Drivers/Bluetooth/
  bluetooth.h/.c                 公共API、RX/TX队列和模块协调
BSP/Portable/BluetoothProtocol/
  bluetooth_protocol.h/.c        可移植解析、超时和遥测格式
  bluetooth_protocol_config.h    容量、限值和默认参数
BSP/Portable/BluetoothLink/
  bluetooth_link.h               连接确认公共API
  bluetooth_link_config.h        PING周期、超时和帧容量
BSP/Port/MSPM0/
  bsp_port_bluetooth_uart.h/.c   UART2 DriverLib适配
  bsp_irq_mspm0.c                UART2 ISR分发
```

只有MSPM0端口层访问 DriverLib 和SysConfig生成标识。PING/ACK实现位于
`BSP/Drivers/Bluetooth/bluetooth.c`，完整从机接入步骤见
[`SLAVE_GUIDE.md`](SLAVE_GUIDE.md)。

## 公共API

```c
bool Bluetooth_Init(void);
void Bluetooth_Task(uint32_t now_ms);
bool Bluetooth_GetState(BluetoothCommandState *state);
bool Bluetooth_SendTelemetry(const BluetoothTelemetry *telemetry);
bool Bluetooth_SendBytes(const uint8_t *data, size_t length);
void Bluetooth_SetRxConsumer(BluetoothRxConsumer consumer, void *context);
void Bluetooth_GetStats(BluetoothStats *stats);
void Bluetooth_OnRxByte(uint8_t byte);
```

- `Bluetooth_Init()`：在 `SYSCFG_DL_init()` 完成后调用，初始化协议/队列并使能UART2 NVIC。
- `Bluetooth_Task()`：由单一主循环上下文周期调用，处理RX队列、超时和非阻塞TX。
- `Bluetooth_GetState()`：复制完整命令快照，不直接产生电机动作。
- `Bluetooth_SendTelemetry()`：把完整A/B/C帧原子地加入TX队列。
- `Bluetooth_SendBytes()`：把一帧原始数据原子地加入TX队列。
- `Bluetooth_SetRxConsumer()`：先把私有帧交给上层识别，未消费字节继续进入WHEELTEC解析器。
- `Bluetooth_GetStats()`：读取累计RX字节、队列溢出、解析拒绝和UART错误计数。
- `Bluetooth_OnRxByte()`：仅供ISR入口使用，不在ISR中解析、格式化或打印。

## 独立使用示例

下面只是调用示例，没有加入当前应用代码：

```c
#include "BSP/Drivers/Bluetooth/bluetooth.h"
#include "BSP/Port/MSPM0/bsp_port_time.h"

void bluetooth_example_init(void)
{
    (void)Bluetooth_Init();
}

void bluetooth_example_poll(void)
{
    BluetoothCommandState command;
    BluetoothTelemetry telemetry = {0, 0};

    Bluetooth_Task(bsp_port_time_ms());
    if (Bluetooth_GetState(&command)) {
        /* 应用层在这里决定是否消费命令。 */
    }
    (void)Bluetooth_SendTelemetry(&telemetry);
}
```

## 主从连接确认

当前 RaceController 将本机作为主机初始化：

```c
BluetoothLink_Init(BLUETOOTH_LINK_ROLE_MASTER);
BluetoothLink_Task(bsp_port_time_ms());
```

主机每100 ms发送 `@BT:PING:XXXX\r\n`，从机应运行同一模块的
`BLUETOOTH_LINK_ROLE_SLAVE` 模式并返回 `@BT:ACK:XXXX\r\n`。只有收到近期
序号匹配的ACK才判定连接成功；350 ms收不到ACK后连接状态失效。OLED底行显示
`BT:WAIT`、`BT:LINK` 或 `BT:ERROR`。这验证的是端到端数据通道，不依赖蓝牙
模块是否提供STATE引脚。

主机确认连接后可发送一个可打印ASCII字符，从机从FIFO取出并交给应用处理：

```c
(void)BluetoothLink_SendCommand('S');

while (BluetoothLink_TakeCommand(&command)) {
    /* 应用在这里定义'S'的业务含义。 */
}
```

线上格式为`@BT:CMD:S`加CRLF结束符。命令字符的含义由应用层定义；协议层不
直接控制电机。主机未连接、字符不可打印或TX队列空间不足时，发送API返回
`false`。从机命令FIFO容量为16项，溢出通过`command_queue_overflows`统计。

调用者应自行限制遥测周期，不能每次高速主循环都无条件入队。

## APP命令

| 输入 | 作用 |
| --- | --- |
| `I` / `J` | 方向界面，清除当前动作 |
| `K` | 转向界面，清除当前动作 |
| `A`...`H` | 方向1...8 |
| 二进制 `0x01`...`0x08` | 方向1...8 |
| `X` / `Y` | 速度增加/减少100 mm/s |
| `{0#<数字>}` | 设置速度环KP |
| `{1#<数字>}` | 设置速度环KI |
| `{2#<数字>}` | 设置速度，单位mm/s |
| `{0#P}` | 请求一次C参数帧 |

速度限制为0...1000 mm/s，KP/KI限制为0...10000。参数帧总容量为50字节；非法、溢出或不支持的帧会被完整拒绝。

有效控制命令超过500 ms未更新后，快照会把方向和左右转向标志清零，并置 `link_alive=false`。该机制只发布安全状态，实际停车仍需未来应用集成读取并执行。

## 遥测格式

```text
{A<左轮绝对速度>:<右轮绝对速度>:0:0}$
{B<左轮绝对速度>:<右轮绝对速度>:0}$
{C<KP>:<KI>:<速度>:0:0:0:0:0:0}$
```

A/B常规帧交替发送；存在 `{0#P}` 请求时优先发送C帧。只有完整帧成功进入TX队列后才提交序列状态。

## 自动验证

主机测试：

```powershell
$protocolExe = Join-Path $env:TEMP 'bluetooth_protocol_test.exe'
$driverExe = Join-Path $env:TEMP 'bluetooth_driver_test.exe'
$linkExe = Join-Path $env:TEMP 'bluetooth_link_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -I. tests/bluetooth_protocol_test.c BSP/Portable/BluetoothProtocol/bluetooth_protocol.c -o $protocolExe
& $protocolExe
gcc -std=c11 -Wall -Wextra -Werror -I. tests/bluetooth_driver_test.c BSP/Drivers/Bluetooth/bluetooth.c BSP/Portable/BluetoothProtocol/bluetooth_protocol.c -o $driverExe
& $driverExe
gcc -std=c11 -Wall -Wextra -Werror -I. tests/bluetooth_link_test.c BSP/Drivers/Bluetooth/bluetooth.c BSP/Portable/BluetoothProtocol/bluetooth_protocol.c -o $linkExe
& $linkExe
```

当前结果：三个程序均输出 `PASS`。

目标代码使用TI Arm Clang直接编译，不运行SysConfig。项目SDK头文件自身含未使用参数警告，因此命令保留 `-Werror`，但增加 `-Wno-unused-parameter` 定向豁免该SDK类别。协议层、驱动层、UART2端口和ISR四个翻译单元均已生成目标对象文件。

## 尚未完成的硬件验证

- 用逻辑分析仪确认PA21/PA22为9598.08 bit/s附近的8-N-1波形；
- 单字节、连续突发及跨RX队列回卷接收；
- 同时接收命令并发送遥测；
- 断开模块后500 ms内观察到停止快照；
- 确认UART0、UART1、UART3、DMA_CH0、SysTick和电机通信无回归。

这些项目当前均为“未实测”，编译通过不能替代硬件结果。
