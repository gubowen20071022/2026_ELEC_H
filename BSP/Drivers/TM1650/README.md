# TM1650 数码管驱动

本目录提供从 STM32 软件 I2C 示例迁移来的 TM1650 四位数码管协议驱动。
当前只提供驱动 API，不会在 `RaceController`、`CarCore` 或主循环中自动初始化、
刷新或显示内容。

## 当前状态

- 数字编码、地址映射、参数校验和错误状态传播已经实现并通过主机测试。
- 用户已人工生成并确认 SCL=PA9、SDA=PA8，真实 MSPM0 GPIO 端口已实现。
- 端口使用“输出低/输入释放”的开漏语义，分别检查地址和数据 ACK。
- 初始化可对 SDA 卡低执行最多 9 个 SCL 恢复脉冲，并对 SCL 卡低和重入调用返回
  显式状态。
- `empty.syscfg` 与生成的 `ti_msp_dl_config.h/.c` 只经过用户操作；迁移代码仅只读回查。

## 公共 API

```c
Tm1650Status TM1650_Init(void);
Tm1650Status IIC_Init(void);
Tm1650Status TM1650_Write(uint8_t address_byte, uint8_t data);
Tm1650Status TM1650_SetDisplay(uint8_t brightness,
                              uint8_t mode,
                              bool enabled);
Tm1650Status TM1650_SetNumber(uint8_t index,
                             uint8_t mode,
                             uint8_t number);
Tm1650Status TM1650_SetRawSegments(uint8_t index, uint8_t segments);
bool TM1650_IsInitialized(void);
```

`TM1650_Write()` 为兼容源例程，地址参数仍使用带写位的 8 位地址字节：控制寄存器
为 `0x48`，四个显示位为 `0x68`、`0x6A`、`0x6C`、`0x6E`。亮度范围为
`1..8`，模式只能是 `TM1650_MODE_7_SEGMENT` 或
`TM1650_MODE_8_SEGMENT`，位置范围为 `1..4`，数字范围为 `0..9`。

## 预期使用方式

端口配置完成后，应用可在前台上下文按需调用：

```c
#include "BSP/Drivers/TM1650/tm1650.h"

if (TM1650_Init() == TM1650_STATUS_OK) {
    (void)TM1650_SetDisplay(3U, TM1650_MODE_8_SEGMENT, true);
    (void)TM1650_SetNumber(1U, TM1650_MODE_7_SEGMENT, 1U);
    (void)TM1650_SetNumber(2U, TM1650_MODE_7_SEGMENT, 0U);
    (void)TM1650_SetNumber(3U, TM1650_MODE_8_SEGMENT, 4U);
    (void)TM1650_SetNumber(4U, TM1650_MODE_7_SEGMENT, 3U);
}
```

不要从 ISR 调用，也不要无延时地重复写入未变化的内容。当前驱动不提供锁；若未来有
多个调用者，应用必须串行化完整事务。

当前生成配置把 PA8/PA9 初始化为输出高。`TM1650_Init()` 首先禁用输出并清零锁存器，
随后才开始开漏事务，因此接线后应在应用前台初始化阶段尽早调用。模块仍然不会由
RaceController 自动初始化。

## 已验证的软件行为

主机测试命令：

```powershell
$exe = Join-Path $env:TEMP 'tm1650_driver_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I. -IBSP/Port/MSPM0 `
  tests/tm1650_driver_test.c BSP/Drivers/TM1650/tm1650.c -o $exe
& $exe
```

测试覆盖两套 0..9 段码、四个显示地址、亮度/模式/位置/数字边界，以及端口未配置、
地址 NACK、数据 NACK、总线卡死、忙和一般端口错误映射。硬件波形与实际显示尚未验证。

端口测试命令：

```powershell
$exe = Join-Path $env:TEMP 'tm1650_port_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs/tm1650 -I. `
  -IBSP/Port/MSPM0 tests/tm1650_port_test.c `
  BSP/Port/MSPM0/bsp_port_tm1650.c -o $exe
& $exe
```

完整迁移差异和验证状态见 [MIGRATION_REPORT.md](MIGRATION_REPORT.md)。
