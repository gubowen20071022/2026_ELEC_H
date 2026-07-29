# Buzzer PWM Migration Report

## Source-to-target API map

| Source API | Target API | Notes |
| --- | --- | --- |
| `PWM_Buzzer_Init()` | `Buzzer_Init()` / compatibility wrapper | Starts the generated PWM timer after `SYSCFG_DL_init()`. |
| `Buzzer_ON()` | `Buzzer_On()` / compatibility wrapper | Sets compare value to `BSP_BUZZER_ON_COMPARE` (`390`). |
| `Buzzer_OFF()` | `Buzzer_Off()` / compatibility wrapper | Sets compare value to `BSP_BUZZER_OFF_COMPARE` (`0`). |
| `Buzzer_Toggle()` | `Buzzer_Toggle()` | Uses explicit module state instead of a local static integer. |

## Resource allocation

The extracted source used `TIMA0` channel 3 on `PB24`, with a 1000-count PWM period and an effective PWM frequency of about 2.46 kHz.

The target project already uses `TIMA0` for `PWM_Servo` on `PB8/PB9` at 50 Hz. The confirmed buzzer allocation uses an independent TimerG PWM resource:

| Resource | Allocation |
| --- | --- |
| PWM instance | `BUZZER_INST` / `TIMG12` |
| PWM channel | `GPIO_BUZZER_C1_IDX` / CCP1 |
| Output pin | PB24 |
| Timer clock | `32000000 Hz` |
| PWM period | `13000` counts |
| PWM frequency | approximately `2461.5 Hz` |
| On compare | `390` counts, approximately 3% |
| Off compare | `0` |
| Interrupts / DMA | Not used |

## Manual SysConfig change request

Manual SysConfig configuration has been applied and confirmed from generated files:

1. DriverLib PWM instance named `BUZZER`.
2. TimerG peripheral `TIMG12`, separate from servo `TIMA0`.
3. PWM channel 1 assigned to PB24.
4. PWM mode edge-aligned up.
5. Clock source `BUSCLK`, divider `1`, generated prescale `0U`.
6. PWM period `13000`, initial compare `0`.
7. No timer interrupts or DMA.
8. Generated symbols confirmed in `Debug/syscfg/ti_msp_dl_config.h`.
9. `BSP_USE_BUZZER_PWM` is enabled in `BSP/Port/MSPM0/bsp_port_config.h`.

```c
#define BUZZER_INST TIMG12
#define GPIO_BUZZER_C1_IDX DL_TIMER_CC_1_INDEX
```

## Files added or modified

- `BSP/Drivers/Buzzer/buzzer.h`
- `BSP/Drivers/Buzzer/buzzer.c`
- `BSP/Port/MSPM0/bsp_port_buzzer.h`
- `BSP/Port/MSPM0/bsp_port_buzzer.c`
- `BSP/Port/MSPM0/bsp_port_config.h`
- `BSP/Portable/CarCore/car_core.c`
- `README.md`

## Verification

The module is now enabled with `BSP_USE_BUZZER_PWM == 1`. Hardware verification still needs:

1. Oscilloscope check on PB24.
2. `Buzzer_On()` output frequency near 2.46 kHz.
3. `Buzzer_On()` compare near `390 / 13000`, approximately 3%.
4. `Buzzer_Off()` inactive output.
5. `Buzzer_Toggle()` state changes without affecting servo PWM, UART, I2C, DMA, or grayscale inputs.
