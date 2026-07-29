# NRF24L01 SysConfig 建议配置与操作过程

本文用于以后在 `EightWayTrack` 工程中手工完成 NRF24L01 的 MSPM0G3507 GPIO 配置。当前只记录方案，不代表这些引脚已经配置完成。

> 重要：`empty.syscfg`、`Debug/syscfg/ti_msp_dl_config.h` 和 `Debug/syscfg/ti_msp_dl_config.c` 必须由用户通过 CCS/SysConfig 手工修改和生成。不要直接编辑生成的 `.h/.c` 文件，也不要让脚本自动改写 `.syscfg`。

## 1. 首选方案

第一阶段采用与 STM32 源例程一致的 GPIO 软件 SPI，不启用 MSPM0 硬件 SPI。这样可以先验证协议、接线和模块状态，再决定是否单独改成硬件 SPI。

| NRF24L01 信号 | 建议 MSPM0 引脚 | GPIO 方向 | 初始状态 | SysConfig 关键设置 |
|---|---|---|---|---|
| CE | PB2 | Output | Low | Standard digital、推挽、无反相、无中断 |
| CSN | PB3 | Output | High | Standard digital、推挽、无反相、无中断 |
| SCK | PB4 | Output | Low | Standard digital、推挽、无反相、无中断 |
| MOSI | PB5 | Output | Low | Standard digital、推挽、无反相、无中断 |
| MISO | PB10 | Input | 由模块驱动 | Internal Resistor = Pull Up、无反相、无中断 |

选择依据：

- 五个引脚均属于 GPIOB，端口层可以使用同一个 `NRF24L01_PORT`。
- PB2、PB3、PB4、PB5、PB10 当前未出现在工程 SysConfig 生成宏和 README 已占用引脚表中。
- MSPM0G3507 器件头文件确认这些引脚支持普通 GPIO：PB2/PINCM15、PB3/PINCM16、PB4/PINCM17、PB5/PINCM18、PB10/PINCM27。
- 不占用 NRF IRQ、DMA、SPI0/SPI1、Timer 或新的 NVIC 中断。
- 发送超时继续复用工程已有的 `bsp_port_time_ms()` 1 ms 单调时基。

## 2. 接线建议

| NRF24L01 模块端子 | MSPM0G3507 | 说明 |
|---|---|---|
| VCC | 3.3 V | 裸 NRF24L01 通常不能直接接 5 V；若是带稳压转接板，先核对该板规格 |
| GND | GND | 必须与 MSPM0 共地 |
| CE | PB2 | 无线收发模式控制 |
| CSN/CS | PB3 | SPI 片选，低有效 |
| SCK | PB4 | 软件 SPI 时钟，空闲低 |
| MOSI | PB5 | MSPM0 输出、NRF 输入 |
| MISO | PB10 | NRF 输出、MSPM0 输入 |
| IRQ | 暂不连接 | 第一阶段使用轮询，与 STM32 源例程一致 |

工程建议在模块 VCC/GND 附近放置 0.1 uF 陶瓷电容和约 10 uF 储能电容，并让电源线、地线尽量短。该电容值属于常用工程建议，最终以实际模块规格和示波器测量为准。

## 3. CCS/SysConfig GUI 配置步骤

### 3.1 打开配置

1. 在 CCS Project Explorer 中打开工程根目录的 `empty.syscfg`。
2. 确认目标仍为 `MSPM0G3507`、封装 `LQFP-64(PM)`。
3. 不删除或重命名现有 UART、I2C、PWM、按键、灰度和软件 I2C 配置。

### 3.2 新增 GPIO 实例

1. 在 SysConfig 左侧找到 **GPIO**。
2. 点击 **Add** 或 `+`，新增一个 GPIO 实例。
3. 将实例名称设为 `NRF24L01`。
4. 将 Port 设为 `PORTB`。
5. 将 Associated Pins 数量设为 5。

### 3.3 配置五个 Associated Pins

按下表逐个配置，Associated Pin Name 必须固定，后续端口代码将根据这些名称读取生成宏。

| 序号 | Associated Pin Name | Pin | Direction | Initial Value | Internal Resistor | Interrupt |
|---:|---|---|---|---|---|---|
| 0 | `CE` | PB2 | Output | Clear/Low | None | Disabled |
| 1 | `CSN` | PB3 | Output | Set/High | None | Disabled |
| 2 | `SCK` | PB4 | Output | Clear/Low | None | Disabled |
| 3 | `MOSI` | PB5 | Output | Clear/Low | None | Disabled |
| 4 | `MISO` | PB10 | Input | 不适用 | Pull Up | Disabled |

其余设置：

- 输出结构选择普通数字输出/Standard Digital，不选 Open Drain。
- 输出不反相，不启用 Hi-Z、事件发布或 GPIO 中断。
- 使用默认驱动强度；只有在逻辑分析仪显示边沿或信号完整性问题时再调整。
- 不为本模块添加 SPI、DMA、Timer 或 IRQ 实例。

### 3.4 保存和生成

1. 检查 SysConfig 的 Problems/Conflicts 面板，必须没有引脚冲突。
2. 保存 `empty.syscfg`。
3. 由 CCS/SysConfig 正常生成配置文件。
4. 在 CCS 中执行一次 Project Build。
5. 若生成或构建失败，保留完整错误信息，不要手工修补 `ti_msp_dl_config.h/.c`。

## 4. 预期生成结果

如果实例名和 Associated Pin Name 与上文一致，`Debug/syscfg/ti_msp_dl_config.h` 预计出现以下宏。实际结果以生成文件为准：

```c
#define NRF24L01_PORT                  (GPIOB)
#define NRF24L01_CE_PIN                (DL_GPIO_PIN_2)
#define NRF24L01_CE_IOMUX              (IOMUX_PINCM15)
#define NRF24L01_CSN_PIN               (DL_GPIO_PIN_3)
#define NRF24L01_CSN_IOMUX             (IOMUX_PINCM16)
#define NRF24L01_SCK_PIN               (DL_GPIO_PIN_4)
#define NRF24L01_SCK_IOMUX             (IOMUX_PINCM17)
#define NRF24L01_MOSI_PIN              (DL_GPIO_PIN_5)
#define NRF24L01_MOSI_IOMUX            (IOMUX_PINCM18)
#define NRF24L01_MISO_PIN              (DL_GPIO_PIN_10)
#define NRF24L01_MISO_IOMUX            (IOMUX_PINCM27)
```

宏名称可能因 SysConfig 版本或 Pin Name 写法略有不同。出现差异时应记录真实名称并调整 `bsp_port_config.h`，禁止修改生成头文件来迎合预期名称。

生成的 GPIO 初始化还应满足：

- PB2、PB4、PB5 输出锁存值为低。
- PB3 输出锁存值为高。
- PB2、PB3、PB4、PB5 已启用输出驱动。
- PB10 为数字输入并启用内部上拉。
- 没有新增 GPIO 中断、IRQ 优先级或 DMA 配置。

## 5. 配置完成后的回读清单

完成配置后，把结果交给后续迁移步骤前，应检查：

- [ ] `empty.syscfg` 中实例名为 `NRF24L01`，五个引脚分配正确。
- [ ] `ti_msp_dl_config.h` 中存在真实端口、PIN 和 IOMUX 宏。
- [ ] `ti_msp_dl_config.c` 中四个输出和一个输入的初始化方向正确。
- [ ] CSN 上电后为高，CE/SCK/MOSI 上电后为低。
- [ ] PB2/PB3/PB4/PB5/PB10 未与现有模块冲突。
- [ ] CCS 全量构建无错误；所有警告均已审查。
- [ ] 实际模块使用 3.3 V 兼容供电和逻辑电平，且 MSPM0 与模块共地。

配置完成后回复“NRF24L01 SysConfig 已生成”。后续工作将只读检查真实生成文件，然后：

1. 将 `bsp_port_nrf24l01.c` 的安全占位替换为 `DL_GPIO_*` 软件 SPI 实现。
2. 把 `BSP_USE_NRF24L01` 从 0 改为 1。
3. 用 TI 编译器执行完整目标构建。
4. 根据实际用途决定仅暴露驱动 API，还是接入 `RaceController` 初始化和轮询流程。
5. 用逻辑分析仪验证 CPOL=0、CPHA=0、MSB first、CSN 边界和实际 SCK 频率。

## 6. 方案变更规则

如果 PB2/PB3/PB4/PB5/PB10 在实际底板上不可连接或 SysConfig 报冲突：

1. 不要占用 README 中已有模块的引脚。
2. 优先重新选择同一 GPIO 端口上的五个空闲引脚。
3. 保持 CE/CSN/SCK/MOSI 为输出、MISO 为上拉输入及相同初始电平。
4. 记录新的端口、PIN、IOMUX 宏后再实现端口层。
5. 若改用硬件 SPI，应作为第二阶段独立变更，重新确认 SPI 实例、复用引脚、时钟频率和超时策略。
