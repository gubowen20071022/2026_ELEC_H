# YbImu I2C 驱动

## 功能与迁移范围

本目录迁移自 `YbImu_IIC` 的寄存器协议驱动。外部模块地址为 `0x23`，提供
加速度、角速度、磁场、四元数、欧拉角、气压以及三类校准接口。姿态融合在外部
模块内完成，本驱动不实现本地 AHRS。

本次迁移只提供驱动 API，没有接入 `empty.c`、CarCore、RaceController、
HeadingHold 或 Attitude，也没有修改 SysConfig 和生成文件。

## 资源与接线

| 信号 | MSPM0G3507 | 配置 | 说明 |
| --- | --- | --- | --- |
| SDA | PA0 | `I2C_SDA_PIN` | 与 MPU6050 共线，YbImu 地址 `0x23` |
| SCL | PA1 | `I2C_SCL_PIN` | 与 MPU6050 共线，开漏拉低/释放 |
| 日志 | UART0 PA10 | 现有 `printf` | 版本和校准状态文本 |

PA0/PA1 必须使用到 3.3 V 的外部上拉。若两个模块板载上拉并联，应测量等效阻值、
空闲电压和上升时间。驱动没有互斥锁，调用者必须保证一笔 YbImu 事务期间没有
MPU6050 访问。禁止从中断服务函数调用。

## 架构与源文件映射

| 源功能 | 目标文件 | 处理方式 |
| --- | --- | --- |
| `imu_i2c_driver.h/.c` | `imu_i2c_driver.h/.c` | 保留公共 API、换算和校准行为 |
| `IOI2C.h/.c` | `../../Port/MSPM0/bsp_port_ybimu.h/.c` | 独立开漏位操作，保留细分 NACK 错误码 |
| `delay.h/.c` | `bsp_port_delay` | 复用现有 SysTick 阻塞延时 |
| `usart.h/.c` | 现有 UART0 `printf` | 不复制 UART 初始化和 ISR |
| `empty.c` 示例 | 不迁移 | 仅由应用按需主动调用 |

板级别名和时序位于 `BSP/Port/MSPM0/bsp_port_config.h`。本功能不需要新的中断、
DMA、定时器或 SysConfig 配置。

## 基本使用

```c
#include "BSP/Drivers/YbImu/imu_i2c_driver.h"

imu_measurement_t sample;

if (IMU_I2C_ReadVersion() == 0) {
    /* 版本通过 printf 输出。 */
}

if (IMU_I2C_ReadAll(&sample) == 0) {
    /* 使用 sample.accel、gyro、mag、quat、euler 和 baro。 */
}
```

无需单独初始化 API；调用前必须已经执行系统 `SYSCFG_DL_init()`，且 PA0/PA1
处于工程当前的开漏 GPIO 配置。

## 兼容行为

- `IMU_ReadBytes()` 和 `IMU_WriteBytes()` 保留 `uint16_t` 长度向 `uint8_t` 截断。
- 写地址、寄存器、重复起始后的读地址 NACK 分别返回 `1`、`2`、`3`；第 `i`
  个写数据字节 NACK 返回 `3+i`。
- 单项测量 API 把任意总线错误转换为 `-1`；传入 `NULL` 仍完成总线读取。
- `IMU_I2C_ReadAll()` 按 accel、gyro、mag、quat、euler、baro 顺序执行六笔事务，
  中途失败不会回滚先前字段。
- `IMU_I2C_ReadVersion()` 只打印三个版本字节，不填写 `version[8]`。
- Euler 源注释写弧度，但实现乘以 `57.2957795`，实际输出按角度处理。
- IMU 和温度校准超时分别为 7 s 和 2 s；磁力计校准没有超时。
- 零长度读取会进入源兼容的危险路径，调用者必须保证 `1 <= len <= 255`。

## 验证与未验证项

主机测试位于 `tests/ybimu_driver_test.c` 和 `tests/ybimu_port_test.c`，覆盖换算、
读取顺序、错误传播、校准状态、ACK/NACK、重复 START、末字节 NACK 和开漏释放。
目标侧使用现有 `Debug/syscfg/device.opt` 做 TI ARM Clang 编译，不运行 SysConfig。

仍需实物验证：`0x46/0x47` 地址字节、SCL/SDA 波形、模块启动时间、轴顺序、
Euler/气压单位、与 MPU6050 交替访问、断线错误码和长时间抗电机干扰表现。

源工程未包含明确的软件再分发许可证；向当前工程之外分发前应核对原始资料授权。
