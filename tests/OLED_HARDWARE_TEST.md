# OLED 独立硬件测试

当前 `empty.c` 是带 OLED 状态显示的 L520 双电机开环测试入口。OLED 初始化或刷新
失败不会阻塞电机按键控制和 10 秒安全停机；可在 CCS Expressions 中观察
`g_l520_open_loop_oled_ready` 和 `g_l520_open_loop_oled_error_count`。独立 I2C/OLED
诊断仍保存在 `tests/oled_hardware_test.c`，需要排查显示硬件时应作为单独测试入口
构建；该测试不会初始化任何电机模块。

## 当前资源

- I2C1 SDA：PA16
- I2C1 SCL：PA15
- I2C速度：400 kHz（沿用当前SysConfig）
- 默认OLED 7位地址：`0x3C`
- 可选调试串口：UART0 TX=PA10，115200 8N1
- 默认屏幕：SSD1306，128x64

本测试不要求修改SysConfig，也不得直接修改 `empty.syscfg` 或
`Debug/syscfg/ti_msp_dl_config.[ch]`。

## 在CCS中运行

1. 将 `tests/oled_hardware_test.c` 作为独立测试入口构建。
2. 下载并运行后检查诊断输出和OLED显示。
3. 测试完成后恢复默认的安全空闲入口。

`tests/` 目录仍由CCS默认排除；不要单独取消
`tests/oled_hardware_test.c` 或 `tests/encoder_closed_loop_main.c` 的排除，否则会产生
重复 `main()`。

## 正常显示顺序

1. 全屏点亮约1.5秒。
2. 全屏熄灭约1.5秒。
3. 显示棋盘格约1.5秒。
4. 两种相反棋盘格持续交替。

UART0同时输出各阶段文字。没有串口也可以在CCS Expressions窗口观察：

- `g_oled_test_state`
- `g_oled_test_last_i2c_result`
- `g_oled_test_failed_transfer`
- `g_oled_test_transfer_count`
- `g_oled_test_pattern_cycles`

## 结果判断

| 状态 | 含义 | 下一步 |
| --- | --- | --- |
| `OLED_TEST_STATE_NO_ACK` | 第一个命令就失败 | 确认地址0x3C/0x3D、SDA/SCL空闲电压和上拉 |
| `OLED_TEST_STATE_INIT_ERROR` | 地址有响应，但初始化中断 | 查看失败传输编号并抓取I2C波形 |
| `OLED_TEST_STATE_DATA_ERROR` | 初始化成功，但显存写入失败 | 检查400 kHz波形、上拉和供电稳定性 |
| `OLED_TEST_STATE_PASS` 且屏幕仍黑 | I2C层认为全部成功 | 核对SSD1306/SH1106、128x64/128x32及RES脚 |
| 棋盘格正常 | OLED硬件与基本I2C链路正常 | 原程序问题位于显示调用或实时调度，而非接线 |

如果模块地址确认是 `0x3D`，只修改测试源码顶部的
`OLED_TEST_I2C_ADDRESS`。如果是128x32，修改 `OLED_TEST_HEIGHT` 为 `32U`。
SH1106图像横向偏移时可尝试把 `OLED_TEST_COLUMN_OFFSET` 改为 `2U`；偏移设置不会
修复完全无ACK的问题。
