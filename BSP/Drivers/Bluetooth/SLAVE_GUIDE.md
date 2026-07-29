# 蓝牙从机固件接入指南

本文说明如何让另一块MSPM0G3507作为蓝牙从机，接收EightWayTrack主机每
100 ms发送的PING并返回ACK。主机只有收到匹配ACK后才会在OLED显示
`BT:LINK`。

## 1. 角色与前提

需要同时满足两个“从机”角色：

1. 蓝牙模块的无线角色配置为从机，能够与主机蓝牙自动建立透明串口连接。
2. 从机MCU固件调用`BluetoothLink_Init(BLUETOOTH_LINK_ROLE_SLAVE)`。

本仓库只实现透明串口上的PING/ACK协议，不负责在运行时发送AT命令、搜索、
配对或修改蓝牙模块参数。模块必须先完成主从配对。

## 2. 串口前提

从机工程需要提供名为`BLUETOOTH_UART`的双向串口。当前软件参数为
`9600 bit/s, 8-N-1`、MFCLK 4 MHz、无流控、RX中断、无DMA。若从机工程使用
其他UART实例，需要同步适配`bsp_port_config.h`中的实例和IRQ映射。

## 3. 蓝牙模块配对

先按模块手册完成以下检查：

- 主模块无线角色：Master。
- 从模块无线角色：Slave。
- 主模块绑定从模块地址，或允许连接指定范围内设备。
- 两端进入透明传输后的UART参数均为`9600, 8-N-1`。
- 断电重启后能够自动重连。

常见HC-05固件可能使用`AT+ROLE`、`AT+CMODE`、`AT+BIND`和`AT+UART`，但
不同固件的AT波特率、命令格式和地址分隔符可能不同。本仓库没有记录实际模块
固件版本，因此这些命令属于待确认项。必须逐条检查模块返回`OK`并回读设置，
不能只依据指示灯判断UART参数正确。

## 4. 从机工程需要的文件

如果从机工程从本项目复制功能，需要加入以下普通源文件：

```text
BSP/Drivers/Bluetooth/bluetooth.h
BSP/Drivers/Bluetooth/bluetooth.c
BSP/Portable/BluetoothProtocol/bluetooth_protocol.h
BSP/Portable/BluetoothProtocol/bluetooth_protocol.c
BSP/Portable/BluetoothProtocol/bluetooth_protocol_config.h
BSP/Portable/BluetoothLink/bluetooth_link.h
BSP/Portable/BluetoothLink/bluetooth_link_config.h
BSP/Port/MSPM0/bsp_port_bluetooth_uart.h
BSP/Port/MSPM0/bsp_port_bluetooth_uart.c
BSP/Port/MSPM0/bsp_port_time.h
BSP/Port/MSPM0/bsp_port_time.c
```

`BluetoothLink_*`的实现目前位于`bluetooth.c`，`BluetoothLink`目录只提供公共
头文件和时间参数。还要把UART2中断分发加入从机工程的ISR源文件：

```c
void BLUETOOTH_UART_INST_IRQHandler(void)
{
    bsp_port_bluetooth_uart_irq_handler();
}
```

同一个工程中只能存在一个`BLUETOOTH_UART_INST_IRQHandler`定义。

## 5. 从机SysConfig手动配置

如果直接使用本项目现有配置，不需要更改SysConfig。如果创建新的从机工程，
需要由人工在SysConfig中完成配置并生成，AI不应直接修改`.syscfg`或生成文件。

```text
Manual SysConfig Change Request
- Feature: Bluetooth slave transparent UART
- Peripheral instance: UART2, SysConfig name BLUETOOTH_UART
- Clock: MFCLK 4 MHz, divider /1
- UART: 9600 bit/s, 8 data bits, no parity, 1 stop bit, no flow control
- FIFO: enabled, RX threshold one entry
- DMA: disabled
- Interrupt: UART2 RX enabled; runtime code also enables UART error interrupts
- Expected identifiers: BLUETOOTH_UART_INST and
  BLUETOOTH_UART_INST_INT_IRQN
- Conflicts: confirm UART2 is not used by another peripheral
- Confirmation state: pending manual generation and readback in a new slave project
```

生成后必须回读`ti_msp_dl_config.h/.c`，确认实例、波特率和IRQ宏与端口
层一致。不要在普通源码中手写一套与生成配置冲突的UART初始化。

## 6. 最小从机代码

下面是独立从机工程的最小入口。`SYSCFG_DL_init()`必须先完成硬件初始化，
随后初始化1 ms时基和BluetoothLink。

```c
#include <stdbool.h>

#include "ti_msp_dl_config.h"

#include "BSP/Port/MSPM0/bsp_port_time.h"
#include "BSP/Portable/BluetoothLink/bluetooth_link.h"

int main(void)
{
    bool bluetooth_ready;

    SYSCFG_DL_init();
    bsp_port_time_init();
    bluetooth_ready =
        BluetoothLink_Init(BLUETOOTH_LINK_ROLE_SLAVE);

    for (;;) {
        if (bluetooth_ready) {
            BluetoothLink_Task(bsp_port_time_ms());
        }
        __WFI();
    }
}
```

从机必须在主循环持续调用`BluetoothLink_Task()`。RX ISR只把字节放入环形队列；
PING解析、ACK入队和非阻塞发送都在主循环完成。不能只初始化后一直休眠而不运行
Task。

从机工程还需要SysTick分发：

```c
void SysTick_Handler(void)
{
    bsp_port_time_systick_irq_handler();
}
```

同一个工程中只能存在一个`SysTick_Handler`定义。

## 7. 从机OLED状态显示（可选）

从机若也带SSD1306 OLED，可在OLED初始化后仅在状态变化时刷新，避免每次高速
主循环都访问I2C：

```c
#include "BSP/Drivers/OLED_SSD1306/OLED.h"

static bool last_connected;
static bool first_update = true;

static void slave_oled_update(bool bluetooth_ready)
{
    bool connected = BluetoothLink_IsConnected();

    if (first_update || (connected != last_connected)) {
        OLED_ShowStr(0U, 0U,
            (unsigned char *)(!bluetooth_ready ? "BT:ERROR" :
                              connected ? "BT:LINK " : "BT:WAIT "),
            1U);
        last_connected = connected;
        first_update = false;
    }
}
```

调用顺序：

```c
OLED_Init();
OLED_CLS();

for (;;) {
    if (bluetooth_ready) {
        BluetoothLink_Task(bsp_port_time_ms());
    }
    slave_oled_update(bluetooth_ready);
    __WFI();
}
```

如果从机OLED不是本项目的I2C1/SSD1306配置，需要按从机工程实际显示驱动替换。

## 8. 协议行为

主机发送：

```text
@BT:PING:0001\r\n
@BT:PING:0002\r\n
```

从机回复相同序号：

```text
@BT:ACK:0001\r\n
@BT:ACK:0002\r\n
```

主机向从机发送字符命令：

```text
@BT:CMD:S\r\n
```

固定部分为`@BT:CMD:`，后面只能有一个可打印ASCII字符，最后使用CRLF结束。
公共头文件预定义了以下基础命令码：

| 字符 | 公共常量 | 建议含义 |
| --- | --- | --- |
| `S` | `BLUETOOTH_LINK_COMMAND_START` | 启动 |
| `P` | `BLUETOOTH_LINK_COMMAND_PAUSE` | 暂停 |
| `C` | `BLUETOOTH_LINK_COMMAND_CONTINUE` | 继续 |
| `X` | `BLUETOOTH_LINK_COMMAND_STOP` | 停止 |
| `R` | `BLUETOOTH_LINK_COMMAND_RESET` | 复位请求 |

这些常量只定义协议含义，不会自动操作电机、状态机或复位MCU。其他可打印字符
可以由应用自行定义。

协议序号是4位大写十六进制数，从`0001`递增并允许16位回卷。所有心跳和命令帧
均使用CRLF结束符。当前参数：

| 参数 | 当前值 | 含义 |
| --- | --- | --- |
| PING周期 | 100 ms | 主机发送周期 |
| 连接超时 | 350 ms | 两端超过该时间未收到有效对端心跳则断开 |
| ACK窗口 | 3个序号 | 主机接受近期ACK，容忍短暂排队延迟 |
| 帧容量 | 20字节 | PING/ACK私有帧接收缓存 |
| 命令FIFO | 16项 | 从机等待应用处理的字符命令 |

PING/ACK帧会被BluetoothLink消费，不会进入WHEELTEC APP命令解析器。其他字节仍
保留原协议处理路径。

主机发送示例：

```c
if (BluetoothLink_IsConnected()) {
    (void)BluetoothLink_SendCommand(BLUETOOTH_LINK_COMMAND_START);
}
```

从机应在主循环调用`BluetoothLink_Task()`之后取出所有待处理命令：

```c
static void slave_process_commands(void)
{
    char command;

    while (BluetoothLink_TakeCommand(&command)) {
        switch (command) {
            case BLUETOOTH_LINK_COMMAND_START:
                /* 调用从机启动函数。 */
                break;
            case BLUETOOTH_LINK_COMMAND_PAUSE:
                /* 调用从机暂停函数。 */
                break;
            case BLUETOOTH_LINK_COMMAND_CONTINUE:
                /* 调用从机继续函数。 */
                break;
            case BLUETOOTH_LINK_COMMAND_STOP:
                /* 调用从机停止函数。 */
                break;
            case BLUETOOTH_LINK_COMMAND_RESET:
                /* 设置复位请求，由应用决定是否执行。 */
                break;
            default:
                /* 处理未来增加的自定义字符。 */
                break;
        }
    }
}
```

`BluetoothLink_SendCommand()`仅在主机已收到心跳ACK、字符可打印且TX队列有空间
时返回`true`。从机FIFO满时丢弃新命令并增加`command_queue_overflows`，因此
应用不能长期停止调用`BluetoothLink_TakeCommand()`。

## 9. 启动和数据流

```text
蓝牙透明串口接收
  -> UART RX中断
  -> Bluetooth_OnRxByte()环形队列
  -> BluetoothLink_Task()
  -> 识别PING及序号
  -> ACK进入TX环形队列
  -> UART发送
  -> 蓝牙透明串口
```

推荐初始化顺序：

```text
SYSCFG_DL_init
  -> bsp_port_time_init
  -> 可选OLED_Init
  -> BluetoothLink_Init(SLAVE)
  -> 循环调用BluetoothLink_Task
```

## 10. 验证步骤

1. 完成两个蓝牙模块的主从配对并分别连接主机、从机MCU。
2. 确认主机每100 ms发送递增的PING。
3. 确认从机对每个有效PING返回相同序号ACK。
4. 确认主机和从机均进入`BT:LINK`。
5. 关闭任一蓝牙模块，确认不晚于约350 ms恢复为`BT:WAIT`。
6. 重新启动模块，确认无需复位MCU即可重新进入`BT:LINK`。
7. 连续运行至少30分钟，观察UART错误和队列溢出统计。

本仓库已经通过`tests/bluetooth_link_test.c`验证100 ms周期、匹配ACK、畸形/过期
ACK拒绝、350 ms超时和从机回复，并通过TI Arm目标编译及完整CCS链接。实际
无线配对、OLED显示和长时间硬件稳定性仍未验证。

主机测试命令：

```powershell
$linkExe = Join-Path $env:TEMP 'bluetooth_link_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -I. `
  tests/bluetooth_link_test.c `
  BSP/Drivers/Bluetooth/bluetooth.c `
  BSP/Portable/BluetoothProtocol/bluetooth_protocol.c `
  -o $linkExe
& $linkExe
```

## 11. 常见故障

| 现象 | 优先检查 |
| --- | --- |
| 两端始终`BT:WAIT` | 模块是否已无线连接、两端UART是否均为9600、从机Task是否持续运行 |
| 主机有PING但无ACK | 从机是否使用`BLUETOOTH_LINK_ROLE_SLAVE`、是否持续调用Task、UART2 RX IRQ是否使能 |
| 从机发ACK但主机不LINK | ACK序号是否与PING一致、是否包含完整的CRLF帧结束符 |
| 上电后`BT:ERROR` | `BluetoothLink_Init()`失败、端口层实例宏或IRQ配置不匹配 |
| 偶发掉线 | 无线距离、主循环阻塞时间和UART错误计数 |
| OLED内容异常 | OLED型号或地址不一致，或多个模块同时清屏和刷新同一区域 |
