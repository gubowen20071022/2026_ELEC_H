# Bluetooth Feature Migration Report

## 迁移范围

源功能来自 `feature_extraction_bluetooth.md` 中的WHEELTEC APP透明串口模块。本次迁移只实现可复用协议、驱动和MSPM0端口，不把远程命令接入RaceController、电机、巡线或主循环。

## 源到目标映射

| 源实现 | 目标实现 | 说明 |
| --- | --- | --- |
| `bt_control()` | `BluetoothProtocol_PushByte()` | 保留命令含义，增加格式、长度和数值验证 |
| `BTBufferHandler()` | UART2 RX ISR + 256字节RX环 | 取消有缺陷的DMA计数/1 ms空闲轮询 |
| `BT_DAMConfig()` | 不迁移 | 目标9600链路采用短RX ISR，不分配DMA |
| `APP_Show()` | 有界格式化器 + 256字节TX环 | 非阻塞发送，完整帧原子入队 |
| `Get_RC()`和电机PI链 | 明确排除 | 由未来应用层决定如何消费命令快照 |
| 源SysTick空闲判断 | `Bluetooth_Task(now_ms)` | 复用调用者提供的单调毫秒时间 |

## 实际资源分配

| 资源 | 迁移结果 |
| --- | --- |
| UART | `BLUETOOTH_UART_INST = UART2` |
| TX | PA21 / `GPIO_BLUETOOTH_UART_TX_PIN` |
| RX | PA22 / `GPIO_BLUETOOTH_UART_RX_PIN` |
| 时钟 | 4 MHz MFCLK，分频1 |
| 波特率 | 目标9600，生成实际9598.08 bit/s，8-N-1 |
| 中断 | UART2 RX + 运行时使能错误中断，NVIC优先级2 |
| DMA | 蓝牙不使用；DMA_CH0仍用于UART1 TX |
| 时间 | 调用者传入现有1 ms单调时间 |
| 静态队列 | RX 256字节，TX 256字节 |

SysConfig名称、实例、时钟、格式、FIFO、中断和DMA状态已从用户生成的 `empty.syscfg` 与 `Debug/syscfg/ti_msp_dl_config.h/.c` 只读确认。生成文件未由迁移代码修改。

## 有意行为变化

- 启动路径不再依赖源例程遗漏的DMA装载调用；
- 参数帧容量固定且越界后整帧拒绝；
- 十进制解析不使用 `pow()` 或浮点库；
- 速度限制为0...1000 mm/s，KP/KI限制为0...10000；
- RX/TX溢出和UART错误都有计数；
- 500 ms无有效控制命令后清除运动状态；
- ISR只收字节和记错误，解析与格式化留在主循环；
- A/B帧仍按源协议输出速度绝对值，以保持APP兼容性。

## 文件记录

新增：

- `BSP/Portable/BluetoothProtocol/bluetooth_protocol_config.h`
- `BSP/Portable/BluetoothProtocol/bluetooth_protocol.h/.c`
- `BSP/Drivers/Bluetooth/bluetooth.h/.c`
- `BSP/Drivers/Bluetooth/README.md`
- `BSP/Port/MSPM0/bsp_port_bluetooth_uart.h/.c`
- `tests/bluetooth_protocol_test.c`
- `tests/bluetooth_driver_test.c`

修改：

- `BSP/Port/MSPM0/bsp_port_config.h`
- `BSP/Port/MSPM0/bsp_irq_mspm0.c`
- `README.md`

用户通过CCS/SysConfig修改并生成的文件不归迁移代码所有。

## 自动测试证据

### GCC主机测试

编译选项：`-std=c11 -Wall -Wextra -Werror`。

结果：

```text
bluetooth_protocol_test: PASS
bluetooth_driver_test: PASS
```

覆盖命令模式、全部方向、速度限幅、参数帧、畸形/超长/溢出恢复、500 ms边界和时间回卷、A/B/C格式、RX/TX队列边界、原子入队及统计聚合。

### TI Arm Clang目标编译

直接编译以下翻译单元，没有调用SysConfig、链接或烧录：

- `bluetooth_protocol.c`
- `bluetooth.c`
- `bsp_port_bluetooth_uart.c`
- `bsp_irq_mspm0.c`

结果：四个目标对象文件生成成功。使用 `-Wall -Wextra -Werror -Wno-unused-parameter`；最后一项仅豁免TI SDK头文件自身的三个未使用参数警告，新增蓝牙代码没有未处理诊断。

## 验证状态

| 检查 | 状态 | 备注 |
| --- | --- | --- |
| SysConfig实际标识回读 | PASS | UART2、PA21/PA22、MFCLK、9600、RX IRQ、无蓝牙DMA |
| 协议主机测试 | PASS | GCC严格警告选项 |
| 驱动/队列主机测试 | PASS | 假UART端口 |
| TI目标翻译单元编译 | PASS | 未链接、未烧录 |
| PA21/PA22逻辑分析仪波形 | NOT RUN | 需要硬件 |
| RX突发与队列回卷 | NOT RUN | 需要硬件 |
| 同时RX/TX | NOT RUN | 需要硬件 |
| 断链500 ms安全状态 | NOT RUN | 需要应用调用与硬件 |
| 现有UART/DMA/电机回归 | NOT RUN | 需要整机测试 |

模块目前仍未被应用初始化或轮询，因此不能宣称蓝牙已经控制小车。后续若要接入，应单独设计模式选择、命令到四轮目标的映射以及停车优先级。
