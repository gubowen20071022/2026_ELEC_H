# MOSFET_DRIVER SysConfig 配置记录

该配置已由用户在 2026-07-23 人工完成并生成，本文只记录回读结果。AI 未编辑或
重新生成 `empty.syscfg`、`ti_msp_dl_config.h`、`ti_msp_dl_config.c`。

## 已应用配置

| 项目 | 实际值 |
|---|---|
| GPIO 实例 | `MOSFET_DRIVER` |
| SysConfig 引脚名 | `PIN_10` |
| 物理引脚 | PB2，封装引脚 50 |
| IOMUX | `IOMUX_PINCM15` |
| 方向 | 普通数字输出 |
| 初始值 | 低电平 |
| 中断 / DMA | 无 / 无 |

回读到的生成宏：

```c
MOSFET_DRIVER_PORT
MOSFET_DRIVER_PIN_10_PIN
MOSFET_DRIVER_PIN_10_IOMUX
```

生成初始化先调用 `DL_GPIO_initDigitalOutput()`，随后清除 PB2 输出锁存器，最后
调用 `DL_GPIO_enableOutput()`。如果以后修改实例名、引脚名、极性或物理引脚，
必须由人工重新配置并生成，然后同步更新 `bsp_port_config.h`；不得直接编辑生成文件。
