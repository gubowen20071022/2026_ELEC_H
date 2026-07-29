# NRF24L01 STM32 -> MSPM0G3507 迁移记录

## 当前状态

协议驱动和主机测试已完成，MSPM0 端口与应用接入暂停。暂停原因不是代码错误，而是 `migrate-feature` 工作流要求 `.syscfg` 与 `ti_msp_dl_config.h/.c` 只能由用户手工配置和生成；在读回真实生成标识符之前不能实现端口绑定。

目标工程为 `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack`，目标器件为 MSPM0G3507、LQFP-64(PM)。源文件哈希与提取文档清单一致。

## 资源映射

| 信号 | STM32 源引脚 | MSPM0 首选引脚 | 配置 | 冲突检查 |
|---|---:|---:|---|---|
| CE | PA0 | PB2 | GPIO 输出，默认低 | 当前 SysConfig/README 未占用；器件头文件映射到 PINCM15 |
| CSN | PA1 | PB3 | GPIO 输出，默认高 | 当前未占用；PINCM16 |
| SCK | PA2 | PB4 | GPIO 输出，默认低 | 当前未占用；PINCM17 |
| MOSI | PA3 | PB5 | GPIO 输出，默认低 | 当前未占用；PINCM18 |
| MISO | PA4 | PB10 | GPIO 输入，内部上拉 | 当前未占用；PINCM27 |

不分配 NRF IRQ、DMA、SPI 控制器或定时器。发送时限复用已有 `bsp_port_time_ms()` 单调毫秒时基，SysTick 优先级保持 3，不新增中断。

## Manual SysConfig Change Request

完整的建议配置、GUI 操作过程、接线表、预期生成宏和回读清单已独立记录在 [`SYSCONFIG_GUIDE.md`](SYSCONFIG_GUIDE.md)。以下内容保留为迁移状态摘要。

请用户在 CCS 中打开工程根目录 `empty.syscfg`，保留现有 UART2 蓝牙及其他配置，并手工执行：

1. 在 GPIO 模块中新增一个实例，实例名设为 `NRF24L01`。
2. 在同一实例中增加五个 associated pins，并把名称固定为 `CE`、`CSN`、`SCK`、`MOSI`、`MISO`。
3. 分配与电平：
   - `CE` -> PB2，Digital Output，初始低电平，普通推挽，无反相，无中断。
   - `CSN` -> PB3，Digital Output，初始高电平，普通推挽，无反相，无中断。
   - `SCK` -> PB4，Digital Output，初始低电平，普通推挽，无反相，无中断。
   - `MOSI` -> PB5，Digital Output，初始低电平，普通推挽，无反相，无中断。
   - `MISO` -> PB10，Digital Input，内部上拉，无反相，无中断。
4. 不添加 SPI、DMA、Timer 或 GPIO IRQ；不修改 CPUCLK、BUSCLK、MFCLK 和 SysTick 配置。
5. 保存 `.syscfg`，由 CCS/SysConfig 手工生成并正常构建一次。
6. 确认生成头文件中出现以下标识符（若名称不同，不要手改生成文件，直接告知实际名称）：
   - `NRF24L01_PORT`
   - `NRF24L01_CE_PIN`、`NRF24L01_CE_IOMUX`
   - `NRF24L01_CSN_PIN`、`NRF24L01_CSN_IOMUX`
   - `NRF24L01_SCK_PIN`、`NRF24L01_SCK_IOMUX`
   - `NRF24L01_MOSI_PIN`、`NRF24L01_MOSI_IOMUX`
   - `NRF24L01_MISO_PIN`、`NRF24L01_MISO_IOMUX`

用户确认完成后，需要重新只读检查 `empty.syscfg`、`Debug/syscfg/ti_msp_dl_config.h` 和 `Debug/syscfg/ti_msp_dl_config.c`，再把 `bsp_port_nrf24l01.c` 的安全占位替换为真实 `DL_GPIO_*` 软件 SPI 实现。

## API 映射与行为变化

| STM32 源 API/行为 | MSPM0 驱动 | 状态 |
|---|---|---|
| `NRF24L01_GPIO_Init` | `bsp_port_nrf24l01_init` | 安全占位，等待生成宏 |
| `NRF24L01_SPI_SwapByte` | `bsp_port_nrf24l01_transfer_byte` | 安全占位，待实现模式 0 软件 SPI |
| 公共可变 TX/RX 地址数组 | `Nrf24l01Config` + `NRF24L01_SetTxAddress/SetRxAddress` | 已完成，内部复制 |
| 公共 4 字节 TX/RX 数组 | 显式 `payload`、`capacity`、`received_length` | 已完成，参数受检 |
| `void NRF24L01_Init(void)` | `Nrf24l01Status NRF24L01_Init(...)` | 已完成，增加端口结果和寄存器读回 |
| `NRF24L01_Send()` 返回 1/2/3/4 | `NRF24L01_Send()` 返回强类型状态 | 已完成 |
| `Timeout=10000` 轮询计数 | 默认 20 ms 单调时限，可配置 | 已完成；20 ms 尚待硬件验证 |
| 出错时完整重配 GPIO + Radio | 端口初始化与 radio 有界恢复分离 | 协议层已完成 |
| 接收一包后 `FLUSH_RX` | 保留 | 已完成，可能丢弃排队包 |

## 已完成文件

- `BSP/Drivers/NRF24L01/nrf24l01.h`
- `BSP/Drivers/NRF24L01/nrf24l01.c`
- `BSP/Drivers/NRF24L01/README.md`
- `BSP/Port/MSPM0/bsp_port_nrf24l01.h`
- `BSP/Port/MSPM0/bsp_port_nrf24l01.c`（安全占位）
- `tests/nrf24l01_driver_test.c`
- `BSP/Port/MSPM0/bsp_port_config.h`（仅增加禁用宏）

## 尚未完成

- 用户手工 SysConfig 配置与生成结果读回。
- MSPM0 GPIO 软件 SPI 端口实现与目标编译。
- `RaceController` 接入策略：仅提供 API、后台轮询接收，或参与车辆控制，需在端口可用后确定。
- README 根目录的正式引脚表更新；在生成配置确认前不把候选引脚写成已配置事实。
- 逻辑分析仪确认 CPOL=0、CPHA=0、MSB first、SCK 频率和 CSN 边界。
- 两节点双向通信、模块供电压降、丢包率、长时间运行和电机干扰测试。
