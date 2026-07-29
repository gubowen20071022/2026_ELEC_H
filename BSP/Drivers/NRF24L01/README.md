# NRF24L01 驱动（迁移进行中）

本目录是 `feature_extraction_nrf24l01_stm32_to_mspm0g3507.md` 的目标驱动层实现。当前已经完成协议命令、固定包长收发、超时、错误恢复和主机单元测试；MSPM0 GPIO 端口仍是安全占位实现，等待人工完成 SysConfig 后再绑定。

后续手工配置请按 [`SYSCONFIG_GUIDE.md`](SYSCONFIG_GUIDE.md) 操作。该文档记录了建议引脚、CCS/SysConfig GUI 步骤、预期生成宏、接线和生成后回读清单。

## 当前边界

- 保留源例程的 5 字节地址、默认 4 字节载荷、2.402 GHz 信道配置、2 Mbps/0 dBm 寄存器值和 RX FIFO 读一包后清空策略。
- 首次移植使用 GPIO 软件 SPI：模式 0、MSB first、8 bit。
- 不使用 NRF IRQ、DMA、硬件 SPI 或 RTOS。
- 发送超时由原来的 `10000` 次轮询改为默认 20 ms 单调时限。
- 驱动头文件自包含，写入参数使用 `const`，并检查空指针、包长和初始化状态。
- 初始化会读回 `CONFIG`、`SETUP_AW` 和 `RX_PW_P0`，MISO 恒高时返回 `NRF24L01_STATUS_DEVICE_ABSENT`。

## API

```c
Nrf24l01Config config;
uint8_t tx[NRF24L01_SOURCE_PAYLOAD_WIDTH] = {1U, 2U, 3U, 4U};
uint8_t rx[NRF24L01_SOURCE_PAYLOAD_WIDTH];
uint8_t rx_length;

NRF24L01_GetDefaultConfig(&config);
if (NRF24L01_Init(&config) == NRF24L01_STATUS_OK) {
    (void)NRF24L01_Send(tx, sizeof(tx));
    if (NRF24L01_Receive(rx, sizeof(rx), &rx_length) ==
        NRF24L01_STATUS_OK) {
        /* 使用 rx[0..rx_length-1]。 */
    }
}
```

主要返回值：

| 状态 | 含义 |
|---|---|
| `NRF24L01_STATUS_OK` | 操作成功 |
| `NRF24L01_STATUS_NO_DATA` | 当前没有接收包，不是故障 |
| `NRF24L01_STATUS_MAX_RETRIES` | 已达到射频自动重传上限 |
| `NRF24L01_STATUS_TIMEOUT` | 发送在配置时限内未结束 |
| `NRF24L01_STATUS_DEVICE_ABSENT` | 总线读回全 `0xFF`，模块、接线或引脚配置异常 |
| `NRF24L01_STATUS_PORT_ERROR` | MSPM0 端口尚未配置或底层访问失败 |

## 当前验证

主机测试覆盖初始化寄存器序列、地址切换与恢复、发送成功、MAX_RT、时间超时、接收、RX FIFO 策略、掉电恢复、参数边界和 MISO 恒高场景：

```powershell
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I. `
  tests/nrf24l01_driver_test.c `
  BSP/Drivers/NRF24L01/nrf24l01.c `
  -o tests/nrf24l01_driver_test.exe
```

当前尚未完成真实 MSPM0 GPIO 波形、射频通信、电源完整性和双节点测试。详见 `MIGRATION_REPORT.md`。
