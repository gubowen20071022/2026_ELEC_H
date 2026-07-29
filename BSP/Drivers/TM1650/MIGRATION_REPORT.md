# TM1650 STM32 -> MSPM0G3507 迁移记录

## 迁移结果

迁移来源为工程根目录
`feature_extraction_tm1650_stm32_to_mspm0g3507.md`，源资产哈希已与提取清单
重新核对一致。用户已确认并生成 SCL=PA9、SDA=PA8；可复用协议驱动、真实 MSPM0
软件总线端口、状态模型和主机测试已经完成。按既定 driver-only 边界，本次没有修改
`RaceController`、`CarCore` 或添加自动显示行为。

## API 映射

| STM32 源接口/行为 | MSPM0 目标接口/行为 | 变化 |
| --- | --- | --- |
| `void IIC_Init(void)` | `Tm1650Status IIC_Init(void)` / `TM1650_Init()` | 增加初始化、卡总线恢复和显式结果 |
| `TM1650_Write(addr, data)` | 同名 checked API | 保留 8 位写地址约定，传播端口错误 |
| `TM1650_SetDisplay` | 同名 checked API | 校验亮度 1..8 和模式 7/8 |
| `TM1650_SetNumber` | 同名 checked API | 校验位置 1..4、数字 0..9 和模式 |
| 无原接口 | `TM1650_SetRawSegments` | 提供受检原始段码写入 |
| 源代码数据 ACK 由主机错误地产生 | 分别采样地址和数据 ACK | 修复协议缺陷 |
| 源 GPIO 推挽输出高电平 | 输出低/输入释放 | 避免事务期间电气争用 |
| 驱动内每次写数字都 `printf` | 删除 | 避免阻塞和串口刷屏 |
| `while(1)` 无延时重复刷新 | 不迁移 | 应用按变化调用 API |

## 目标资源

| 资源 | 分配与状态 |
| --- | --- |
| GPIO 组 | `TM1650_GPIO`，用户已生成并回读 |
| SCL | PA9 / `TM1650_GPIO_I2C1_SCL0_PIN` / `IOMUX_PINCM20` |
| SDA | PA8 / `TM1650_GPIO_I2C1_SDA0_PIN` / `IOMUX_PINCM19` |
| 延时 | `bsp_port_delay_us`，半周期初值 5 us |
| IRQ / DMA / Timer / 硬件 I2C | TM1650 均不使用 |
| OLED | 保持 I2C1/PA16/PA15，不受 TM1650 软件总线占用 |
| 应用所有者 | 未指定；不接入 RaceController |

PA8/PA9 在当前 SysConfig 中只分配给 `TM1650_GPIO`，未发现活动资源冲突。用户新增的
硬件 `I2C_2` 位于 I2C0/PA28/PA31，TM1650 不引用它。

## 设计边界

- `TM1650_Init()` 会先释放 SysConfig 初始输出高的 PA8/PA9，再清零锁存器并进入
  开漏软件总线模式。应用必须在接线后尽早显式调用初始化。
- 初始化会检查两线空闲状态；SDA 卡低时最多输出 9 个恢复时钟并产生 STOP。
- 每个地址和数据字节都检查从机 ACK；SCL 卡低返回 `BUS_STUCK`。
- 完整事务带前台重入忙检测，但不提供跨线程/ISR 原子锁，禁止在 ISR 中调用。
- 未变化显示不应在无延时循环中持续重写。

## 文件变更

- `BSP/Drivers/TM1650/tm1650.h`、`tm1650.c`
- `BSP/Drivers/TM1650/README.md`
- `BSP/Drivers/TM1650/SYSCONFIG_GUIDE.md`
- `BSP/Drivers/TM1650/MIGRATION_REPORT.md`
- `BSP/Port/MSPM0/bsp_port_tm1650.h`、`bsp_port_tm1650.c`
- `BSP/Port/MSPM0/bsp_port_config.h`
- `tests/tm1650_driver_test.c`、`tests/tm1650_port_test.c`
- `tests/stubs/tm1650/ti_msp_dl_config.h`
- `BSP_API_INDEX.md`、根 `README.md`

用户修改并生成的 `empty.syscfg` 和 `ti_msp_dl_config.*` 只被读取，没有被迁移代码
编辑或重新生成。

## 验证记录

已完成：

- GCC C11 `-Wall -Wextra -Werror -pedantic` 驱动测试通过：覆盖两套段码、四位地址、
  控制字节、参数边界和全部端口状态映射。
- GCC C11 严格端口测试通过：覆盖释放 SysConfig 初始输出、正常 ACK、地址 NACK、
  数据 NACK、SCL 卡低、9 时钟恢复和重入忙状态。
- TI Arm Clang 4.0.4.LTS 使用当前 `Debug/syscfg/device.opt` 和真实生成宏，以
  `-Wall -Wextra -Werror -fsyntax-only` 检查 driver 与 port，通过。
- 同一工具链以 `-Os` 实际生成独立对象：driver 为 320 B text + 1 B BSS，port 为
  692 B text + 1 B BSS；这是未链接对象尺寸，不代表最终整机增量。
- 静态确认没有应用初始化、循环调用或 ISR 接入，也没有新增 IRQ/DMA/Timer。

未完成：

- CCS 管理构建尚未把新增目录纳入完整工程对象清单，因此未声明整机链接结果或
  FLASH/RAM 增量。
- 示波器/逻辑分析仪的空闲电平、上升时间、地址与数据 ACK、SCL 高低周期验证。
- 实物显示 `1 0 4. 3`、断开设备、SDA 卡低恢复及 30 分钟稳定性测试。
