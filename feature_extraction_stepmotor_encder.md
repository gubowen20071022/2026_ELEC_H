# Feature Extraction: stepmotor_encder

> **Extraction Date:** 2026-07-31  
> **Source Project:** `empty_LP_MSPM0G3507_nortos_ticlang`  
> **Source Project Root:** `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang`  
> **Feature Version:** v1.0 (extracted from the current source tree)  
> **Extractor:** AI-assisted extraction  
> **Source MCU / Framework:** TI MSPM0G3507, MSPM0 SDK 2.1.0.03 DriverLib, no RTOS, TI Clang, SysConfig 1.20.0  
> **Handoff Status:** Extraction is usable as migration input; the current 2026-07-31 source revision still requires a clean build and hardware verification.

The requested feature name `stepmotor_encder` is retained verbatim. In this document, "encoder" refers to the MS42CG GMR encoder.

---

## 1. Feature Overview

### 1.1 Feature Name

Single-axis STEP/DIR stepper motor with GMR encoder position closed loop (`stepmotor_encder`).

### 1.2 Feature Description

This feature drives one D36A stepper driver and MS42CG motor through STEP, DIR, and EN signals. It reads the motor's GMR encoder through three independent feedback paths:

- A/B quadrature feedback is the primary multi-turn closed-loop position source.
- PWM feedback provides a diagnostic 0 to 360 degree absolute angle.
- Z feedback counts signed index crossings and records the A/B position at the last crossing.

The position controller converts a relative target angle to encoder counts, emits short hardware-PWM STEP bursts, waits for each burst to finish, checks the A/B movement, and selects the next burst. It detects missing feedback, reversed feedback direction, and lower-layer driver failures. Four compile-time demo modes cover open-loop motion, encoder observation, automatic closed-loop reciprocation, and UART-commanded positioning.

### 1.3 Main Characteristics

- One motor axis only: `MOTOR_AXIS_X` / `ENCODER_AXIS_X`.
- Hardware STEP generation on TIMA1_CCP1 with finite-pulse counting in the TIMA1 ZERO ISR.
- TIMG8 hardware QEI with 4x decoding; 1000 A/B lines become 4000 counts/revolution.
- Software extension of the 16-bit QEI counter to a signed 32-bit multi-turn position.
- TIMG12 combined capture of encoder PWM period and high time.
- PA25 rising-edge Z index interrupt with direction-aware signed revolution count.
- Non-blocking segmented position loop, nominally called every 5 ms.
- Piecewise speed selection from 400 to 3000 STEP Hz and a maximum burst of 8 pulses at 16 microsteps.
- UART0 115200-8-N-1 command and diagnostic interface in demo mode 4.
- Motor remains enabled after stopping; stopped means STEP low, not power removed.

### 1.4 Use Cases

The source selects `DEMO_SELECT == 4`, so the active use case is UART-commanded relative multi-turn positioning. Commands set an angle, query position, zero the current position, stop, clear a fault, or invert the logical positive DIR level. Demo modes 1 through 3 are retained as commissioning and teaching paths.

Target-neutral requirements are:

- A finite-pulse STEP generator with direction and enable control.
- A quadrature decoder sampled often enough to extend its hardware counter without ambiguity.
- A 5 ms control timebase.
- Optional PWM capture, Z index, and UART diagnostics.
- A motor/encoder pair whose mechanical ratio and count constants are known.

---

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Source Assignment | Purpose | Required / Optional |
|---|---:|---|---|---|
| Advanced timer/PWM | 1 | TIMA1, CCP1 | STEP waveform and finite-pulse ZERO interrupt | Required |
| Quadrature timer | 1 | TIMG8, CCP0/CCP1 | A/B hardware QEI | Required |
| 32-bit capture timer | 1 | TIMG12, input channel 0 | PWM absolute-angle period/high-time capture | Optional for position loop; required to reproduce diagnostics |
| Periodic timer | 1 | TIMG0 | 5 ms encoder/control tick | Required |
| GPIO output | 2 | PA13 DIR, PA12 EN | Driver control | Required |
| GPIO interrupt input | 1 | PA25 Z | Index/revolution tracking | Optional for position loop; required to reproduce diagnostics |
| UART | 1 | UART0 | Commands and status output | Optional for core control; required for demo modes 2/4 |
| DMA | 0 | None | No DMA is used | Not required |
| ADC / SPI / I2C | 0 | None | Not used | Not required |

### 2.2 Pin Requirements

| Signal | Direction | Source Pin / Function | Observed Configuration | Electrical Notes |
|---|---|---|---|---|
| STEP | Output | PA24 / TIMA1_CCP1 | Hardware PWM, 50% duty at runtime | Confirm D36A input accepts 3.3 V logic; source has no voltage specification. |
| DIR | Output | PA13 / GPIO | Low at initialization; changed only while stopped | Logic polarity is calibrated by `AXIS_X_POSITIVE_DIR_LEVEL`. |
| EN | Output | PA12 / GPIO | High at initialization and never deasserted | Source explicitly treats high as enabled; confirm driver polarity before energizing. |
| Encoder A | Input | PA1 / TIMG8_CCP0 | QEI input, non-inverted | Input voltage, output type, and required pull resistor are not documented in source. |
| Encoder B | Input | PA0 / TIMG8_CCP1 | QEI input, non-inverted | On LP-MSPM0G3507, PA0 is also LED1 through J4. Remove/open J4 for a clean QEI input. |
| Encoder PWM | Input | PB20 / TIMG12_CCP0 | Combined capture, non-inverted | Validate PWM level and edge quality on hardware. |
| Encoder Z | Input | PA25 / GPIO | Internal pull-down, rising-edge interrupt | Z is directionless; software samples QEI direction at the edge. |
| UART TX | Output | PA10 / UART0_TX | 115200 baud, FIFO enabled | XDS110 backchannel through J21 in default position. |
| UART RX | Input | PA11 / UART0_RX | 115200 baud, FIFO enabled | XDS110 backchannel through J22 in default position. |
| SWDIO / SWCLK | Bidirectional/input | PA19 / PA20 | DEBUGSS | Keep available for programming/debugging. |

Observed board constraints:

- The motor driver, encoder, LaunchPad, and external supplies must share a logic ground.
- The source does not state D36A motor-supply voltage/current, encoder supply voltage, output drive type, or whether level conversion is required. Verify these against the actual D36A and MS42CG documentation before connection.
- PA10/PA11 are routed to the XDS110 UART by default. Moving J21/J22 to the BoosterPack side disables the corresponding backchannel route.
- PA0 is loaded by LaunchPad LED1 unless J4 is opened; this is a concrete conflict with encoder B.

### 2.3 Clock Requirements

| Clock / Counter | Source Configuration | Requirement / Purpose |
|---|---|---|
| CPU/BUSCLK | SysConfig selects `HSCLKMUX_SYSPLL2X`; source code consistently assumes 80 MHz | DriverLib execution, timers, UART, and `SysTickFre` calculations |
| TIMA1 STEP timer | `clockPrescale = 80`; `MOTOR_STEP_TIMER_CLK_HZ = 1000000U` | Must be exactly 1 MHz unless the macro and frequency conversion are changed |
| TIMG8 QEI | Timer hardware counter, load `0xFFFF` in fallback path | Must preserve both-edge quadrature decoding and a 16-bit or wider position counter |
| TIMG12 PWM capture | 50 ms timer period; fallback load `3999999U` at 80 MHz | Must cover the longest expected encoder PWM period without overflow ambiguity |
| TIMG0 control timer | Periodic, 5 ms, SysConfig prescale 32, auto-start | Must invoke encoder accumulation before closed-loop processing every 5 ms |
| SysTick | Enabled in SysConfig with period 16,777,216 | Not used by the active control path; `board.c` blocking delays assume an 80 MHz SysTick counter |

The exact generated clock macros are unavailable because `ti_msp_dl_config.[ch]` are not present in the current directory. The 80 MHz result is an observed source assumption plus the SysConfig clock-tree selection, not a newly measured clock.

### 2.4 Interrupt Requirements

| Interrupt Source | Source Handler | Trigger / Maximum Nominal Rate | Priority | Work Per Event |
|---|---|---|---|---|
| TIMG0 ZERO | `TIMER_0_INST_IRQHandler` (expands to TIMG0 handler in generated config) | Every 5 ms / 200 Hz | No explicit priority; target default | Increment time, extend QEI, age PWM validity, execute one control decision |
| TIMA1 ZERO | `TIMA1_IRQHandler` | Once per finite STEP period, up to `MOTOR_MAX_FREQ_HZ` = 5000 Hz | No explicit priority | Decrement remaining pulses and stop at zero |
| TIMG12 CC1_DN / CC0_DN | `TIMG12_IRQHandler` | Encoder PWM rising/falling capture events | No explicit priority | Compute wrapped period/high time and publish validity |
| GPIOA PA25 rising edge | `GROUP1_IRQHandler` | One Z event per mechanical revolution | No explicit priority | Update signed Z count and snapshot A/B count |

UART reception is polled and has no ISR. QEI position is sampled by TIMG0 and has no QEI interrupt. The target must resolve vector ownership if other modules also use TIMA1, TIMG12, TIMG0, or the shared GPIO group handler.

### 2.5 DMA Requirements

No DMA channel, trigger, descriptor, or transfer is used.

### 2.6 Estimated Resource Usage

- **Pins:** 7 for the core motor plus all encoder feedback; 9 when UART commands are included; SWD uses another 2 board pins.
- **Timers:** 4 hardware timers (`TIMA1`, `TIMG8`, `TIMG12`, `TIMG0`).
- **UART:** 1 (`UART0`) when demo commands/printing are included.
- **Interrupt vectors:** 4 (`TIMA1`, `TIMG12`, `TIMG0`, and GPIO group 1).
- **Feature object footprint from the 2026-07-20 map:** core `closed_loop.o + motor.o + encoder.o` = 4114 bytes code and 78 bytes read/write data. `app_demo.o` adds 1216 bytes code, 1182 bytes read-only data, and 56 bytes read/write data. `board.o` adds 154 bytes code.
- **Whole-image footprint from that map:** FLASH used `0x62B0` = 25,264 bytes; SRAM used `0x12B6` = 4,790 bytes, including a 4096-byte stack.
- **Evidence limitation:** the map predates the current core source timestamps by 11 days. These numbers are estimates for a related compiled revision, not measurements of the current revision.

---

## 3. Code File List

### 3.1 File Structure

```text
empty_LP_MSPM0G3507_nortos_ticlang/
+-- empty.c                    # Initialization, main loop, 5 ms ISR
+-- empty.syscfg               # Read-only source hardware configuration
+-- Control/
|   +-- closed_loop.h/.c       # Position loop and feedback fault detection
|   +-- app_demo.h/.c          # Four demos, UART parser, scheduling
+-- Hardware/
|   +-- motor.h/.c             # STEP/DIR/EN pulse driver
|   +-- encoder.h/.c           # A/B QEI, PWM capture, Z index
|   +-- demo_config.h          # User and controller constants
|   +-- board.h/.c             # Generated-config include, UART printf retarget
+-- Debug/
    +-- empty_LP_MSPM0G3507_nortos_ticlang.map  # Older link evidence only
```

### 3.2 File Mapping to the Target Project

| Source File | Role | Suggested Target Layer / Path |
|---|---|---|
| `Control/closed_loop.h/.c` | Platform-light closed-loop policy | `Control/StepperClosedLoop/` |
| `Hardware/motor.h/.c` | MSPM0 DriverLib motor port | `BSP/Drivers/Stepper/` or replace with target HAL |
| `Hardware/encoder.h/.c` | MSPM0 DriverLib encoder port | `BSP/Drivers/Encoder/` or replace with target HAL |
| `Hardware/demo_config.h` | Shared mechanical/control constants | `Config/stepmotor_encoder_config.h` |
| `Control/app_demo.h/.c` | Optional demonstration/application layer | `Application/StepperDemo/` |
| `empty.c` | Integration reference | Merge calls and ISR dispatch into target startup/application |
| `Hardware/board.h/.c` | MSPM0 include and UART `printf` support | Reuse only in a compatible MSPM0 BSP; otherwise replace |
| `empty.syscfg` | Read-only configuration evidence | Recreate settings manually in the target project's configuration system |

### 3.3 Dependent External Libraries / Header Files

```c
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ti_msp_dl_config.h"  /* SysConfig-generated; target-specific */
#include <ti/driverlib/...>     /* Included transitively by generated config */
```

Platform-specific dependencies are TI MSPM0 DriverLib timer, GPIO, UART, NVIC/CMSIS, and generated instance macros. The application also depends on TI C runtime implementations of `printf`, `sscanf`, floating-point conversion, and string functions. No RTOS, third-party algorithm library, firmware blob, binary table, or DMA library is used.

### 3.4 Required Source-Asset Loading Manifest

All paths below were verified readable on 2026-07-31. No migration-required source file is embedded verbatim in this document, so each is listed here. SHA-256 is the exact identifier for the extracted revision.

The common absolute root prefix is:

```text
D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang
```

| Required Source File | Source-Relative Path | Verified Absolute Project Path | Required Content / Purpose | Size / SHA-256 | Appendix Status |
|---|---|---|---|---|---|
| Main integration | `empty.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\empty.c` | Init order, main-loop call, TIMG0 ISR | 1303 B / `7573A335943AE000620A22891DCABC8CBC1D8A1396103CECC8A290E327F0037B` | Listed, not embedded |
| Hardware configuration evidence | `empty.syscfg` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\empty.syscfg` | Exact source peripheral instances, pins, periods, clock-tree settings | 5341 B / `3D33CAAD758DAC5FDC9BC5916D27111B1AE0390A291A237A5BF459672CB955BD` | Listed, not embedded; strictly read-only |
| Demo interface | `Control/app_demo.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\app_demo.h` | Scheduler public API | 860 B / `B1AB169C1B768176C295B37A761C6D8E9418A1D7879D480574407F292C4DB676` | Listed, not embedded |
| Demo implementation | `Control/app_demo.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\app_demo.c` | Modes 1-4, UART parser, status output | 16,289 B / `79C07033B23CE69CB6B6EB8F24DB0C33CF3AB26F6265B4436D702ED97963D9DF` | Listed, not embedded |
| Closed-loop interface | `Control/closed_loop.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\closed_loop.h` | Fault/status types and public controller API | 2518 B / `D941C5605A060C647DB222BC974C3FD133D733E34AF9408466EC621589E02AA7` | Listed, not embedded |
| Closed-loop implementation | `Control/closed_loop.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\closed_loop.c` | Burst controller and feedback checks | 9882 B / `EBE622CD120BF081A62FB96046BB9EEDB64FBE39151DCF3144712ED7F2F4F92B` | Listed, not embedded |
| Motor interface | `Hardware/motor.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.h` | Motor types, limits, public pulse API | 2386 B / `982BF7E819E57D0513CFDD4861B9ECB59261D2C7CBB44A8A330F142EE2F11407` | Listed, not embedded |
| Motor implementation | `Hardware/motor.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.c` | TIMA1 PWM, pulse counting, critical sections | 6632 B / `5F659153FD49510CF05F5C3A6C364E84293722CC0E91D4EF3FE0E9D8E79FCB72` | Listed, not embedded |
| Encoder interface | `Hardware/encoder.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.h` | Position, speed, PWM, Z public API | 1784 B / `3074B39C10BA4FD9BBE7B8A69874C50E8C75B78D385537A3BA8EB71481DA3C0F` | Listed, not embedded |
| Encoder implementation | `Hardware/encoder.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.c` | QEI extension, PWM capture, Z ISR | 11,119 B / `9D7722DEC9B62767E28631CD6638057CF76C531E56F6A6BD7B5122BD26499CEE` | Listed, not embedded |
| Shared configuration | `Hardware/demo_config.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\demo_config.h` | Encoder CPR, signs, periods, demo constants | 2292 B / `09291C52E811C6E9D04192A5BA6590A19490F17C72C1949D9CD92810573F9324` | Listed, not embedded |
| Board interface | `Hardware/board.h` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\board.h` | Generated config include and basic types | 2242 B / `FC6FF438013B7D9ABE51D6B4CC93E526ACD5499B2D1D174B7A82AFF11DF2767D` | Listed, not embedded |
| Board implementation | `Hardware/board.c` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\board.c` | UART `printf` retarget and optional delays | 3015 B / `99C1BA51AF69EA07BE31E1FB8A1FF76E45A40D278455062524A8D74CE11192C3` | Listed, not embedded |

Configuration/build evidence, useful but not copied into a target project:

| Evidence File | Verified Absolute Project Path | Purpose | Size / SHA-256 |
|---|---|---|---|
| `.cproject` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\.cproject` | Confirms MSPM0G3507, MSPM0-SDK 2.1.0.03, SysConfig 1.20.0, Cortex-M0+ TI Clang build | 16,150 B / `BA238FECE9E35561AE635EFD202E660991822585FEF75A1409EDC3B51FEBE4F1` |
| `.ccsproject` | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\.ccsproject` | Confirms CCS project identity and XDS110 target connection | 909 B / `2A39EB4B64DAEC860B4C2C4F3AF65876A44B7206758C7719EA832800A9E79D96` |
| Link map | `D:\desktop\百度网盘\WHEELTEC 步进电机原理与驱动教程视频\WHEELTEC MS42CG步进电机GMR编码器附送资料\1.例程源码\MSPM0G3507+步进电机+编码器闭环例程+使用文档说明\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Debug\empty_LP_MSPM0G3507_nortos_ticlang.map` | Older compiled symbol and footprint evidence | 64,681 B / `2D4088A1B1087FE72DF1600A36CF7FAF574D9A83CABBCAD4C23EF8EBA7F49636` |

`ti_msp_dl_config.h`, `ti_msp_dl_config.c`, and the `.out` image are not currently present. They are generated/build outputs and are intentionally not required migration assets. The target must create its own validated generated configuration from the manual settings in section 7; do not copy or edit generated files.

---

## 4. Interface Function Documentation

### 4.1 Motor Driver Interfaces

```c
typedef enum { MOTOR_AXIS_X = 0 } MotorAxis_t;
typedef enum { MOTOR_OK = 0, MOTOR_ERROR, MOTOR_BUSY } MotorStatus_t;

void Motor_Init(void);
MotorStatus_t Motor_SetDirection(MotorAxis_t axis, uint8_t high_level);
uint8_t Motor_GetDirection(MotorAxis_t axis);
MotorStatus_t Motor_Start(MotorAxis_t axis, uint32_t steps,
                          uint32_t frequency_hz);
void Motor_StartContinuous(uint32_t frequency_hz, uint8_t high_level);
void Motor_Stop(MotorAxis_t axis);
void Motor_StopAll(void);
uint8_t Motor_IsBusy(MotorAxis_t axis);
uint32_t Motor_GetRemainingSteps(MotorAxis_t axis);
```

- `Motor_Init()` enables the driver with EN high, sets DIR low, stops/forces STEP low, and enables the TIMA1 NVIC line.
- `Motor_SetDirection()` accepts only axis X and levels 0/1; it returns `MOTOR_BUSY` if STEP generation is active.
- `Motor_Start()` accepts 16 to 5000 Hz. A zero-step request stops the axis and succeeds. A second request while busy returns `MOTOR_BUSY`.
- `Motor_StartContinuous()` is for demo mode 2. It stops first, sets direction, disables pulse-count interrupts, and runs until stopped.
- `Motor_Stop()` protects shared motor state with PRIMASK, stops the timer, sets compare to zero, and forces STEP low.

### 4.2 Encoder Interfaces

```c
typedef enum { ENCODER_AXIS_X = 0 } EncoderAxis_t;

void Encoder_Init(void);
void Encoder_Tick(uint32_t elapsed_ms);
int32_t Encoder_GetCount(EncoderAxis_t axis);
float Encoder_GetAngle(EncoderAxis_t axis);
float Encoder_CalcSpeedDps(EncoderAxis_t axis, uint32_t period_ms);
void Encoder_SetZero(EncoderAxis_t axis);
void Encoder_SetZeroAll(void);
int32_t Encoder_GetZCount(EncoderAxis_t axis);
int32_t Encoder_GetCountAtLastZ(EncoderAxis_t axis);
uint8_t Encoder_GetPwmAngle(EncoderAxis_t axis, float *angle_deg);
```

- `Encoder_Tick()` must be called at a known interval. It extends the QEI count and invalidates stale PWM data.
- `Encoder_GetCount()` returns signed A/B counts relative to the last software zero.
- `Encoder_GetAngle()` returns relative multi-turn degrees; it is not the PWM absolute angle.
- `Encoder_CalcSpeedDps()` is a stateful delta calculation. Call it at the supplied `period_ms` interval from one owner.
- `Encoder_SetZero()` changes only software offsets/state; it does not reset the running QEI counter.
- `Encoder_GetPwmAngle()` returns 1 only when capture data is fresh and `0 < high < period`.

### 4.3 Closed-Loop Interfaces

```c
typedef enum {
    CL_FAULT_NONE = 0,
    CL_FAULT_NO_ENCODER,
    CL_FAULT_DIRECTION,
    CL_FAULT_DRIVER
} CL_Fault_t;

typedef struct {
    int32_t current_count;
    int32_t target_count;
    int32_t error_count;
    float current_angle_deg;
    float target_angle_deg;
    uint8_t active;
    uint8_t reached;
    CL_Fault_t fault;
} CL_Snapshot_t;

void CL_Init(void);
void CL_Process(void);
MotorStatus_t CL_SetTargetAngle(MotorAxis_t axis, float target_deg);
void CL_SetZero(MotorAxis_t axis);
void CL_SetZeroAll(void);
void CL_Stop(MotorAxis_t axis);
void CL_StopAll(void);
void CL_ClearFault(MotorAxis_t axis);
MotorStatus_t CL_TogglePositiveDirLevel(MotorAxis_t axis);
uint8_t CL_IsReached(MotorAxis_t axis);
CL_Fault_t CL_GetFault(MotorAxis_t axis);
float CL_GetCurrentAngle(MotorAxis_t axis);
void CL_GetSnapshot(MotorAxis_t axis, CL_Snapshot_t *snapshot);
```

- `CL_Init()` makes the current position software zero and initializes an idle/reached state.
- `CL_Process()` is non-blocking but must run periodically. It returns immediately while a motor burst is active.
- `CL_SetTargetAngle()` accepts finite values from -100000 to +100000 degrees and rejects commands while faulted.
- `CL_Stop()` cancels control and sets `reached = 0`; `CL_ClearFault()` stops, targets the current position, and sets idle/reached.
- `CL_TogglePositiveDirLevel()` is a runtime commissioning aid and is rejected while the motor is busy.
- `CL_GetSnapshot()` does nothing for an invalid axis, null pointer, or uninitialized controller; the caller must not consume an uninitialized output structure in those cases.

### 4.4 Application Interfaces and Commands

```c
void Demo_Init(void);
void Demo_Tick5ms(void);
void Demo_Process(void);
```

With `DEMO_SELECT == 4`, line-oriented UART commands are:

| Command | Result |
|---|---|
| `A1 <angle>` | Set relative multi-turn target in degrees |
| `S` | Print target, A/B angle, error, status, fault, PWM angle, and Z count |
| `Z` | Stop and set current A/B position as zero |
| `X` | Stop the closed-loop target |
| `C1` | Clear fault and hold current position as the internal target |
| `D1` | Invert logical positive DIR level while stopped |
| `H` or `?` | Print help |

### 4.5 Global State and Ownership

There are no public feature globals. Important private shared state is:

- `motor.c`: volatile remaining steps, busy, continuous, and direction; written by main/control code and TIMA1 ISR.
- `encoder.c`: QEI accumulation/zero/Z state plus volatile PWM capture state; written by TIMG0, TIMG12, and GPIO ISRs and read by foreground code.
- `closed_loop.c`: target, state, and feedback statistics; normally updated in TIMG0 ISR, but UART command functions update it from the foreground.
- `app_demo.c`: volatile `s_ms` is written by TIMG0 and read in the foreground.

Motor start/stop uses IRQ masking for multi-field state transitions. Closed-loop and encoder command-side multi-field updates do not use a critical section; section 9 records this concurrency limitation.

---

## 5. Implementation Details

### 5.1 Initialization and Data Flow

Observed initialization order:

```text
SYSCFG_DL_init()
  -> Motor_Init()
  -> Encoder_Init()
  -> Demo_Init() [calls CL_Init() for modes 3/4]
  -> enable TIMER_0 interrupt
  -> foreground: Demo_Process() forever
```

Closed-loop event flow:

```text
UART/demo target
  -> CL_SetTargetAngle()
  -> every 5 ms: Encoder_Tick() then CL_Process()
  -> target count - A/B count = error
  -> select DIR, burst steps, and STEP frequency
  -> TIMA1 hardware PWM emits pulses
  -> TIMA1 ZERO ISR counts finite pulses and stops at zero
  -> next CL_Process() checks measured A/B movement
  -> repeat until tolerance is stable or a fault is latched
```

PWM and Z are diagnostic side channels. They do not correct the closed-loop position.

### 5.2 Position and Speed Conversions

At the default values:

```c
target_count = round(target_deg * 4000 / 360);
angle_deg = count * 360 / 4000;
speed_dps = delta_count * 360000 / (4000 * period_ms);
```

One A/B count is 0.09 degree. A two-count tolerance is approximately 0.18 degree. The target is relative to the software zero established at initialization or by `CL_SetZero()`.

The 16-bit QEI extension uses:

```c
int16_t delta = (int16_t)(now_u16 - previous_u16);
accumulated_i32 += delta;
```

This correctly handles one wrap only when the signed movement between samples is strictly within the `int16_t` unambiguous range. At 4000 counts/revolution and 5 ms, the theoretical limit is less than 32768 counts per tick, or less than 8.192 revolutions per tick; delayed ticks reduce the safe speed proportionally.

### 5.3 STEP Burst Algorithm

The required pulses for the current error are rounded upward:

```c
steps = ceil(error_counts * MOTOR_STEPS_PER_REV / ENCODER_COUNTS_PER_REV);
steps = clamp(steps, 1, CL_MAX_BURST_STEPS);
```

Defaults are `MOTOR_STEPS_PER_REV = 200 * 16 = 3200` and `CL_MAX_BURST_STEPS = 8`. Scaling `CL_MAX_BURST_STEPS` with `D36A_MICROSTEP` keeps the maximum mechanical burst angle approximately constant when the driver microstep setting changes.

| Absolute Error | Approx. Angular Error | STEP Frequency |
|---:|---:|---:|
| > 800 counts | > 72 degrees | 3000 Hz |
| > 200 counts | > 18 degrees | 1800 Hz |
| > 50 counts | > 4.5 degrees | 900 Hz |
| > 15 counts | > 1.35 degrees | 450 Hz |
| 3 to 15 counts | 0.27 to 1.35 degrees | 400 Hz |
| <= 2 counts | <= 0.18 degree | No new burst; settle check |

There is no acceleration ramp. Frequency changes discontinuously between bands.

### 5.4 STEP PWM Generation

The runtime timer period is:

```c
period = round(1000000 / frequency_hz);
load = period - 1;
compare = period / 2;
```

The accepted frequency range is 16 to 5000 Hz. Period is also clamped to 100 through 65535 timer counts. Finite mode enables the TIMA1 ZERO event, treats each completed PWM period as one STEP, and stops/forces STEP low when the remaining count reaches zero. Continuous mode disables the ZERO counting interrupt.

### 5.5 Feedback and Fault Logic

After starting a burst, the controller records the expected sign, starting A/B position, and cumulative commanded steps. It evaluates feedback only after the motor driver reports idle.

- Movement of at least 2 counts in the expected direction clears missing/reverse accumulators.
- Movement of at least 3 counts in the opposite direction adds the commanded steps to a reverse accumulator.
- Accumulating 64 reverse-commanded pulses latches `CL_FAULT_DIRECTION`.
- Accumulating 64 commanded pulses without confirmed movement latches `CL_FAULT_NO_ENCODER`.
- A direction/start API failure latches `CL_FAULT_DRIVER`.
- A latched fault stops STEP generation, cancels active control, and rejects new targets until cleared.

The thresholds are pulse counts, so fault-detection latency varies with requested frequency and burst scheduling.

### 5.6 Reached / Active State

| State | `active` | `reached` | Behavior |
|---|---:|---:|---|
| Initialized/cleared | 0 | 1 | Idle at the current zero/target |
| New target | 1 | 0 | Issue and evaluate bursts |
| In tolerance < 3 checks | 1 | 0 | No pulse; count consecutive 5 ms checks |
| Reached | 1 | 1 | Continue evaluating error and correct later drift |
| Explicit stop | 0 | 0 | No control correction |
| Fault | 0 | 0 | Motor stopped; target commands rejected |

At least three consecutive in-tolerance control calls are required, nominally 15 ms after the last burst finishes.

### 5.7 PWM Absolute Angle

TIMG12 is a down-counter. The ISR captures adjacent rising edges for the period and rising-to-falling time for the high interval, including timer wrap. Data is valid for 100 ms after the last valid pair.

```c
duty = high / period;
position_code = duty * 4115 - 1;
angle_deg = position_code * 360 / 4115;
```

The result is clamped/wrapped into 0 to less than 360 degrees. This MT6816-style formula and the 4115 scale are observed in source but are not backed by a bundled datasheet.

### 5.8 Error, Timeout, and Concurrency Rules

- PWM capture alone has a 100 ms stale-data timeout.
- Motor finite motion has no elapsed-time timeout; loss of the TIMA1 interrupt can leave `busy` set indefinitely.
- Closed-loop feedback faults depend on completed STEP bursts, not a wall-clock watchdog.
- UART printing is foreground-only but blocking: `fputc()` waits for UART not busy for every character. Hardware-control interrupts continue while printing.
- `volatile` is used for ISR-visible scalar state. It does not make multi-field controller/encoder updates atomic.
- No RTOS locking, event queue, DMA, watchdog recovery, hardware driver fault pin, or limit-switch logic exists.

---

## 6. Configuration Parameter Table

### 6.1 Mechanical and Control Parameters

| Macro / Constant | Default | Unit / Valid Range | Owner | Operational Consequence |
|---|---:|---|---|---|
| `D36A_MICROSTEP` | 16 | Driver-supported microstep factor | `motor.h` | Must match D36A DIP switches; determines 3200 pulses/rev and burst scaling |
| `MOTOR_STEPS_PER_REV` | `200 * D36A_MICROSTEP` = 3200 | pulses/rev | `motor.h` | Motor command-to-angle conversion |
| `ENCODER_COUNTS_PER_REV` | 4000 | QEI counts/rev | `demo_config.h` | All count/angle and motor/encoder ratio calculations |
| `ENCODER_AXIS_X_SIGN` | 1 | `1` or `-1` | `demo_config.h` | Inverts public A/B count and QEI direction interpretation |
| `AXIS_X_POSITIVE_DIR_LEVEL` | 1 | `0` or `1` | `demo_config.h` | DIR level expected to increase encoder count |
| `CL_PERIOD_MS` | 5 | ms; must equal actual scheduler period | `demo_config.h` | PWM timeout aging and controller cadence |
| `CL_TOLERANCE_COUNTS` | 2 | counts | `demo_config.h` | Default position tolerance, about 0.18 degree |
| `CL_SETTLE_CYCLES` | 3 | control calls | `closed_loop.c` | Consecutive in-tolerance checks before reached |
| `CL_MAX_BURST_STEPS` | 8 at 16x | STEP pulses | `closed_loop.c` | Responsiveness versus interrupt/decision overhead |
| `CL_CHECK_STEP_LIMIT` | 64 | commanded pulses | `closed_loop.c` | Missing-feedback fault threshold |
| `CL_MOVE_CONFIRM` | 2 | encoder counts | `closed_loop.c` | Minimum expected-direction movement |
| `CL_REVERSE_LIMIT` | 64 | commanded pulses | `closed_loop.c` | Direction-fault threshold |
| `CL_REVERSE_COUNTS` | 3 | encoder counts | `closed_loop.c` | Minimum opposite-direction movement |
| Target limit | +/-100000 | degrees | `closed_loop.c` | Input validation; still requires target-specific mechanical limits |

`AXIS_Y_POSITIVE_DIR_LEVEL` and `MOTOR_COUNT` allow values suggesting two axes, but all public enums and implementations contain only axis X. They do not provide second-axis support.

### 6.2 Motor Timing Parameters

| Macro | Default | Unit / Range | Consequence |
|---|---:|---|---|
| `MOTOR_STEP_TIMER_CLK_HZ` | 1,000,000 | Hz | Must match TIMA1 post-prescaler clock |
| `MOTOR_MIN_FREQ_HZ` | 16 | Hz | Lowest accepted runtime STEP frequency |
| `MOTOR_MAX_FREQ_HZ` | 5000 | Hz | Highest accepted runtime STEP frequency and finite-mode ISR rate |
| Internal period clamp | 100 to 65535 | timer counts | Absolute waveform bound independent of public limits |
| PWM duty | 50 | percent | STEP waveform high/low ratio |

### 6.3 Encoder Parameters

| Constant | Default | Unit | Consequence |
|---|---:|---|---|
| QEI hardware load | `0xFFFF` | counts | 16-bit wrap interval |
| `ENCODER_PWM_LOAD` fallback | 3,999,999 | timer counts | 50 ms at 80 MHz |
| `ENCODER_PWM_TIMEOUT_MS` | 100 | ms | PWM diagnostic validity timeout |
| PWM position scale | 4115 | code units/rev | Absolute-angle conversion |

### 6.4 Demo Parameters

| Macro | Default | Meaning |
|---|---:|---|
| `DEMO_SELECT` | 4 | UART closed-loop mode |
| `MOTOR_COUNT` | 1 | Informational/current supported count |
| `DEMO1_STEPS` | 800 | Quarter revolution at 16x microstep |
| `DEMO1_FREQ_HZ` | 800 Hz | Open-loop demo speed |
| `DEMO2_FREQ_HZ` | 800 Hz | Continuous encoder demo speed |
| `DEMO2_PRINT_MS` | 200 ms | Encoder status interval |
| `DEMO3_TARGET_DEG` | 5.0 degrees | Automatic target amplitude |
| `DEMO3_SWITCH_MS` | 4000 ms | Automatic target dwell |
| `DEMO3_OUTPUT_MODE` | 0 | Text; 1 selects waveform framing |
| `DEMO3_OUTPUT_MS` | 20 ms | Internal sampling/output scheduler interval |

---

## 7. Integration Steps

### 7.1 Load and Separate the Layers

1. Load every required asset in section 3.4 and verify its SHA-256 before adapting it.
2. Retain `closed_loop.[ch]` as the control policy, then port the `Motor_*` and `Encoder_*` contracts to the target hardware.
3. Copy mechanical/control constants only after confirming motor step angle, D36A microstep DIP settings, encoder counts/revolution, and direction polarity.
4. Treat `app_demo.[ch]`, UART parsing, PWM absolute angle, and Z diagnostics as optional around the required A/B position loop.
5. Do not copy source-project generated files. Create target-native timer/GPIO/UART configuration and regenerate only through the target configuration tool.

### 7.2 Manual MSPM0 SysConfig Recreation

The following is an observed transcription of `empty.syscfg`, not an instruction to edit a generated file:

| Instance | Manual Settings to Recreate |
|---|---|
| Device | MSPM0G350X, LQFP-64(PM), MSPM0 SDK 2.01.00.03-compatible configuration |
| Clock tree | PLL_PDIV /2, PLL_QDIV x5, UDIV /2, HSCLK mux `SYSPLL2X`, MFCLK gate enabled, default clock config forced |
| `PWM_0` | TIMA1, CCP index 1, PA24, clock prescale 80; runtime code sets period/duty; ZERO interrupt enabled dynamically |
| `QEI_0` | TIMG8, CCP0 PA1, CCP1 PA0, auto-start, two-input quadrature mode |
| `ENCODER_PWM` | TIMG12, combined capture, input channel 0/CCP0 PB20, 50 ms period, auto-start, `CC0_DN` and `CC1_DN` interrupts |
| `TIMER_0` | TIMG0, periodic, 5 ms, prescale 32, auto-start, ZERO interrupt |
| `DIR.A` | GPIOA PA13 output |
| `EN.MA` | GPIOA PA12 output; runtime code initializes output features and drives high |
| `ENCODER_Z.Z` | GPIOA PA25 input, pull-down, rising-edge interrupt |
| `UART_0` | UART0, TX PA10, RX PA11, 115200 baud, FIFO enabled |
| SysTick | Enabled, period 16,777,216; not required by the active loop |
| Debug | SWDIO PA19, SWCLK PA20 |

After manual configuration, verify generated identifiers or adapt the port. The source expects `PWM_0_INST`, `PWM_0_INST_INT_IRQN`, `QEI_0_INST`, `ENCODER_PWM_INST`, `ENCODER_PWM_INST_LOAD_VALUE`, `ENCODER_PWM_INST_INT_IRQN`, `ENCODER_Z_PORT`, `ENCODER_Z_INT_IRQN`, `ENCODER_Z_Z_IIDX`, `TIMER_0_INST`, `TIMER_0_INST_INT_IRQN`, `UART_0_INST`, `CPUCLK_FREQ`, and relevant pin/IOMUX definitions.

### 7.3 Initialization Order

Representative MSPM0 integration:

```c
int main(void)
{
    SYSCFG_DL_init();
    Motor_Init();
    Encoder_Init();
    CL_Init();

    NVIC_ClearPendingIRQ(TIMER_0_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);

    for (;;) {
        /* Optional command/UI work; do not block control interrupts. */
    }
}

void TIMER_0_INST_IRQHandler(void)
{
    if (DL_TimerG_getPendingInterrupt(TIMER_0_INST) == DL_TIMER_IIDX_ZERO) {
        Encoder_Tick(CL_PERIOD_MS);
        CL_Process();
    }
}
```

The target-neutral equivalent must initialize the STEP output disabled/low before enabling the driver, initialize and zero the encoder before accepting targets, and call encoder accumulation before the controller on every tick.

### 7.4 ISR Integration

- Dispatch one timer-period event per emitted finite STEP pulse to the motor remaining-step logic.
- Dispatch PWM rising/falling captures to the encoder capture logic, preserving edge association and wrap calculation.
- Dispatch the Z rising edge with a QEI direction snapshot.
- If the target shares IRQ handlers, add explicit source dispatch rather than defining duplicate vector symbols.
- Keep UART formatting and command parsing out of ISRs.
- Assign priorities based on latency needs. TIMA1 pulse accounting is the highest-rate path; TIMG0 control must not be starved. The source sets no explicit peripheral priorities.

### 7.5 Target-Neutral Port Contracts

A non-MSPM0 target can preserve `closed_loop.c` if its motor and encoder ports retain these semantics:

- `Motor_Start(axis, steps, hz)` is non-blocking, emits exactly `steps` pulses, and makes `Motor_IsBusy()` true until physically complete.
- `Motor_Stop()` promptly suppresses further STEP edges and leaves the output at a defined inactive level.
- `Motor_SetDirection()` rejects changes while busy.
- `Encoder_GetCount()` is a signed, relative, multi-turn count with `ENCODER_COUNTS_PER_REV` units.
- `Encoder_Tick()` updates that count before every `CL_Process()` call.
- All shared ISR/foreground state has target-appropriate atomicity or locking.

### 7.6 Build Integration

- Add the source directories to the target build and enable the C runtime features needed by float `printf`/`sscanf`, or replace the demo parser/formatting with fixed-point code.
- Provide DriverLib/CMSIS headers for MSPM0 or replace every `DL_*` and NVIC operation in the hardware layer.
- Ensure only one definition exists for each vector.
- Enable linker stack space suitable for formatted floating-point I/O. The old source map reserved 4096 bytes, but no stack high-water measurement is available.
- Build through CCS project tooling for a CCS project. Do not invoke or modify SysConfig-generated files directly.

---

## 8. Testing and Verification

### 8.1 Available Evidence

Observed evidence:

- All migration-required source assets in section 3.4 were readable and hashed.
- The 2026-07-20 link map contains `CL_Process`, `Motor_Start`, `Encoder_Tick`, `Demo_Process`, `TIMA1_IRQHandler`, `TIMG12_IRQHandler`, `GROUP1_IRQHandler`, and their corresponding object modules.
- That map reports a successfully linked image footprint, but the `.out` image is no longer present.
- The current `motor.c`, `encoder.c`, and `closed_loop.c` timestamps are 2026-07-31, later than the map. Therefore the current revision has not been proven by that map.

Not performed during extraction:

- No SysConfig generation or generated-file modification.
- No clean CCS build, because a CCS project build interface is not available in this session and direct make invocation is disallowed by the project guidance.
- No flash/debug session, UART capture, oscilloscope measurement, or mechanical test.
- No automated unit-test sources were found.

### 8.2 Build and Static Integration Test

1. Open the target CCS project with compatible MSPM0 SDK/SysConfig products.
2. Recreate section 7.2 manually and inspect pin conflicts, especially PA0/J4.
3. Perform a clean CCS build.
4. Require zero compiler warnings for duplicate ISR symbols, implicit declarations, format mismatches, and generated macro mismatches.
5. Inspect the new map for all feature objects/symbols and record current FLASH/RAM/stack sizes.
6. Confirm the vector table maps TIMA1, TIMG12, TIMG0, and GPIO group 1 to the intended handlers.

Expected result: a current `.out` and map whose timestamps are newer than all source/config inputs.

### 8.3 Motor Driver Tests

**STEP frequency and duty:** Request 16, 400, 450, 900, 1800, 3000, and 5000 Hz finite moves. Measure PA24 with an oscilloscope/logic analyzer. Expected frequency error should match timer quantization and duty should be approximately 50%.

**Exact pulse count:** Request 1, 8, 64, 800, and 3200 pulses. Expected number of STEP active edges equals the request; after completion PA24 remains low and `Motor_IsBusy()` is 0.

**DIR/EN:** Confirm PA12 goes high only when high truly enables the installed D36A. Confirm PA13 cannot change through the API while busy and that opposite level reverses motion.

**Stop:** Stop during finite and continuous motion. Confirm no extra sustained pulses and STEP settles low.

### 8.4 Encoder Tests

**A/B count:** Rotate exactly one motor revolution in each direction at low speed. Expected change is approximately +4000 and -4000 counts after sign configuration.

**QEI wrap:** Drive the hardware QEI counter across 0/65535 in both directions. Expected software count remains continuous. Then deliberately delay `Encoder_Tick()` to characterize the ambiguity boundary.

**Speed:** At a known constant mechanical speed, call `Encoder_CalcSpeedDps()` at its declared interval and compare sign/magnitude against an independent measurement.

**PWM angle:** Measure the encoder PWM period/duty with a logic analyzer and compare `Encoder_GetPwmAngle()` at known shaft angles. Disconnect PWM and confirm validity becomes 0 after more than 100 ms.

**Z index:** Cross Z repeatedly in both directions. Expected signed Z count changes by direction and adjacent `Encoder_GetCountAtLastZ()` values differ by approximately 4000 counts per same-direction revolution.

### 8.5 Closed-Loop Integration Tests

1. Start with `DEMO3_TARGET_DEG = 5.0f`, no mechanism attached or with verified clearance.
2. Command +5, 0, -5, and 0 degrees. Confirm actual A/B angle converges within +/-2 counts for at least three control ticks.
3. Test +90, -45.5, and multi-turn targets only after the small-angle test passes.
4. Apply a small recoverable disturbance after reaching. Expected behavior is renewed correction because `active` remains 1.
5. Disconnect A/B feedback while commanding motion. Expected `CL_FAULT_NO_ENCODER` after 64 unconfirmed STEP pulses and immediate STEP stop.
6. Swap A/B or invert DIR expectation. Expected `CL_FAULT_DIRECTION` after the reverse threshold.
7. Clear a fault. Expected state is stopped, idle, reached, and targeted at the current count; no jump to the old target.
8. Send commands close to each 5 ms tick while monitoring state to expose foreground/ISR race behavior.

### 8.6 UART and Long-Run Tests

- Verify 115200-8-N-1 on the XDS110 COM port with J21/J22 in backchannel positions.
- Exercise all commands, lowercase input, CR, LF, CRLF, malformed angles, NaN text, values beyond +/-100000, and lines longer than 39 characters.
- Run bidirectional closed-loop motion long enough to cross many QEI and Z wraps.
- Measure worst-case TIMA1 and TIMG0 ISR latency at 5000 STEP Hz while continuously printing float status.
- Monitor stack high-water usage; float `printf` and `sscanf` dominate the old image and may require more stack/runtime support on the target.

---

## 9. Notes and Known Issues

### 9.1 Usage and Safety Notes

1. Verify EN polarity before calling `Motor_Init()`. The source immediately drives EN high and can energize/lock the motor at boot.
2. Open LaunchPad jumper J4 before using PA0 as encoder B, or validate that the LED circuit does not corrupt QEI levels.
3. Match `D36A_MICROSTEP` to the physical driver DIP switches with power removed.
4. Begin with small angles and low frequency. The feature has no homing, limit switch, travel envelope, or collision avoidance.
5. Software zero is the power-up/current position. Z is diagnostic only and is not used to establish an absolute home.
6. The A/B channel is the control feedback. PWM angle and Z count do not rescue a failed A/B loop.
7. Stop leaves EN high, so the driver remains powered and the motor may hold torque and heat.

### 9.2 Known Limitations and Risks

| Issue / Risk | Evidence and Consequence | Migration Action |
|---|---|---|
| Current revision lacks build evidence | Map is older than current core source; no current `.out` | Clean-build and regenerate a current map before claiming validation |
| No hardware validation evidence | No test logs, scope captures, or test sources are present | Execute section 8 on the actual motor/driver/encoder |
| Foreground/ISR multi-field races | `CL_SetTargetAngle`, zero/stop/clear, and encoder zero can interleave with TIMG0/GPIO ISR updates | Add a short critical section, command queue, or single-owner control-task model |
| No motor busy timeout | A lost TIMA1 event/vector error can leave `s_busy` set indefinitely | Add elapsed-time supervision based on steps/frequency plus margin |
| No acceleration/deceleration ramp | Frequency jumps between fixed bands | Add a motion profile if inertia/load can cause stall or lost steps |
| No mechanical safety inputs | +/-100000 degree software limit is not a travel limit | Add homing, limit inputs, and application-specific bounds |
| Fault latency depends on STEP rate | Fault thresholds count pulses, not time | Validate acceptable detection time at 400 through 3000 Hz or add a wall-clock timeout |
| QEI extension sampling assumption | More than +/-32767 counts between ticks aliases movement | Guarantee tick latency/speed bound or use hardware overflow/cascade support |
| Signed count overflow | 32-bit accumulated/target/error arithmetic can overflow during extreme long-running motion | Use 64-bit position or controlled rebasing for indefinite multi-turn operation |
| PWM snapshot is not atomic as a pair | `period` and `high` can be updated by TIMG12 between foreground reads | Snapshot under a critical section or publish a versioned sample |
| Input-capture erratum exposure | Source does not explicitly apply the MSPM0 TIMER_ERR_01 manual-reload pattern mentioned by the installed SDK timer guide | Check the exact MSPM0G3507 revision/errata and apply the documented workaround if applicable |
| Direct vector names reduce portability | `TIMA1_IRQHandler`, `TIMG12_IRQHandler`, and `GROUP1_IRQHandler` are hard-coded | Route through target instance macros or a central IRQ dispatcher |
| Shared GPIO group handler | `GROUP1_IRQHandler` consumes only encoder Z and ignores other group sources | Add dispatch for every enabled source when integrating other GPIO interrupts |
| Blocking formatted I/O | UART `fputc()` busy-waits; float scan/print adds substantial code/stack | Use buffered UART/fixed-point parsing for production systems |
| `CL_GetSnapshot()` silent invalid-input return | Caller output remains unchanged/uninitialized | Return a status or initialize output before calling |
| `MOTOR_COUNT`/axis-Y macro imply unsupported scale | Implementation enums and state are single-axis only | Duplicate/refactor state and allocate separate peripherals before adding axes |
| Encoder electrical data absent | Source does not specify supply voltage, logic thresholds, output topology, or bandwidth | Load the actual MS42CG/GMR documentation before wiring or selecting pulls |
| PWM formula provenance incomplete | 4115 conversion is source-observed without a bundled datasheet | Validate against the exact encoder model and calibrate offset/polarity |

### 9.3 Observed Facts Versus Assumptions

Observed facts are exact source APIs, constants, state transitions, pin/peripheral assignments in `empty.syscfg`, and symbols/footprints in the old link map. The following remain assumptions until measured or documented externally:

- The configured clock tree produces the intended 80 MHz CPU/BUSCLK under all startup conditions.
- D36A accepts 3.3 V STEP/DIR/EN and is active-high on EN in the installed wiring.
- MS42CG outputs are electrically compatible with MSPM0 inputs.
- 4000 A/B counts/revolution and the 4115 PWM conversion match the exact delivered encoder variant.
- Default NVIC priorities provide adequate worst-case latency at 5000 STEP Hz.

---

## 10. Appendix

### 10.1 Representative Integration Snippet

This target-neutral skeleton preserves the ordering and ownership contract without copying generated MSPM0 configuration:

```c
void StepperEncoderFeature_Init(void)
{
    platform_stepper_timer_init_disabled();
    platform_stepper_gpio_init();
    platform_encoder_qei_init();
    platform_encoder_optional_pwm_z_init();

    Motor_Init();
    Encoder_Init();
    CL_Init();
    platform_control_tick_start(CL_PERIOD_MS);
}

void StepperEncoderFeature_Tick5ms(void)
{
    Encoder_Tick(CL_PERIOD_MS);
    CL_Process();
}

MotorStatus_t StepperEncoderFeature_SetTarget(float degrees)
{
    return CL_SetTargetAngle(MOTOR_AXIS_X, degrees);
}
```

The actual complete code remains in the verified manifest paths in section 3.4. No large arrays, binary blobs, or firmware images exist for this feature.

### 10.2 Source ISR Inventory

```c
void TIMER_0_INST_IRQHandler(void); /* 5 ms schedule */
void TIMA1_IRQHandler(void);        /* finite STEP pulse count */
void TIMG12_IRQHandler(void);       /* PWM combined capture */
void GROUP1_IRQHandler(void);       /* PA25 encoder Z */
```

### 10.3 Related Documents and Toolchain Evidence

- Source project `README.md`: generic TI empty-project notes; it does not document the added motor/encoder feature.
- Source project `README.html`: SysConfig-generated project report; use only as read-only evidence.
- LP-MSPM0G3507 board information: TI LaunchPad user guide referenced by the source README (`SLAU873`).
- Installed SDK location observed in the old map: `D:\ti\mspm0_sdk_2_01_00_03`.
- Old compiler path observed in the map: TI Arm Clang 4.0.3 LTS under a CCS 20.2 installation; the current local CCS installation recorded by project guidance is `D:\ti\ccs2051`.

### 10.4 Licensing and Redistribution

The feature source files contain descriptive headers but no explicit license grant. TI DriverLib and generated configuration are external SDK dependencies governed by TI licensing. Before redistributing a migrated implementation, confirm the WHEELTEC example-package license and the applicable TI SDK terms. No vendor firmware blob is embedded in this feature.

### 10.5 Migration Handoff Summary

- **Source-specific dependencies:** MSPM0G3507 DriverLib, TIMA1/TIMG8/TIMG12/TIMG0, GPIO group 1, UART0, SysConfig instance macros, CMSIS NVIC/PRIMASK.
- **Target-neutral core:** segmented position-error controller, motor/encoder count ratio, feedback confirmation/fault policy, reached-state policy.
- **Mandatory target work:** reproduce hardware configuration manually, port motor/encoder contracts, resolve ISR ownership, validate electrical levels/directions, clean-build, and run section 8 tests.
- **Optional components:** PWM absolute angle, Z revolution diagnostics, UART command demo, formatted output.
- **Extraction completeness:** every required source asset is readable and identified by absolute path, byte size, and SHA-256. No required large asset is omitted.

---

**End of document**
