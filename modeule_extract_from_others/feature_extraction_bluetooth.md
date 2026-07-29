# Feature Extraction: WHEELTEC APP Bluetooth Remote-Control Module

> **Extraction Date:** 2026-07-23  
> **Source Project:** `empty_LP_MSPM0G3507_nortos_ticlang`  
> **Source Project Root:** `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang`  
> **Feature Version:** v1.0 (extraction document)  
> **Extractor:** AI-assisted extraction  
> **Source MCU / Framework:** TI MSPM0G3507, bare-metal/no-RTOS, TI DriverLib + SysConfig, TI Arm Clang 4.0.3.LTS  
> **Evidence Legend:** **Observed** = directly verified in source/config/build artifact; **Inference** = engineering conclusion from source; **Recommendation** = target-side action not present in the source project.

---

## 1. Feature Overview

### 1.1 Feature Name

WHEELTEC APP Bluetooth remote-control and telemetry module (HC-05-class UART transparent link).

### 1.2 Feature Description

The feature uses MSPM0G3507 `UART1` as a 9600 bit/s, 8-N-1, full-duplex serial link to a Bluetooth serial module. Receive bytes are intended to be moved from the UART RX register to a 200-byte RAM buffer by `DMA_CH0`. The main loop polls the remaining DMA transfer count, feeds newly received bytes to `bt_control()`, and converts APP commands into direction flags, speed, and velocity-loop parameters. A 5 ms control interrupt consumes those states through `Get_RC()` and produces left/right wheel targets. Telemetry and parameter responses are formatted by `APP_Show()` and transmitted through `printf()` redirected to the same UART.

The source contains no HC-05 AT-command setup, role switching, pairing management, connection-state input, or Bluetooth stack. Therefore, the radio module is treated as an already configured transparent UART bridge.

### 1.3 Main Characteristics

- **Observed:** UART data mode is 9600 bit/s, 8 data bits, no parity, 1 stop bit, no hardware flow control.
- **Observed:** UART RX uses `DMA_CH0` with fixed source address, incrementing byte destination, and external trigger `DMA_UART1_RX_TRIG`.
- **Observed:** Supports single-byte motion/interface commands, digit-only parameter frames, and three outbound APP frame types (`A`, `B`, `C`).
- **Observed:** Direction/speed commands are converted to differential-drive wheel targets and consumed in a 5 ms timer interrupt.
- **Observed:** No checksum, acknowledgement, reconnect handling, link timeout, or emergency-stop/failsafe is implemented.
- **Observed gap:** the current `main()` does not call `BT_DAMConfig()`, so the source does not establish the DMA source address, destination address, transfer count, or channel enable during startup.

### 1.4 Use Cases

In the source project, a WHEELTEC mobile APP sends motion and tuning commands through a serial Bluetooth bridge. The firmware displays `Bluetooth_RC` on the OLED, drives a differential two-wheel car, and returns wheel-speed/parameter data to the APP. The transport and parser can be migrated independently, while `Get_RC()`, encoder feedback, PI control, and motor PWM are downstream car-specific consumers.

---

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Purpose | Required/Optional |
|---|---:|---|---|
| UART | 1 | Full-duplex transparent serial link to Bluetooth module | Required |
| DMA channel | 1 | Move UART RX bytes into `gBTPacket[]` | Required by source design |
| SysTick/free-running counter | 1 | Detect an intended 1 ms receive-idle gap | Required by source implementation; replaceable |
| UART interrupt | 1 | Handle `DMA_DONE_RX`; RX-byte case also exists in ISR | Required by source design |
| General-purpose timer | 1 | 5 ms car-control consumer (`Get_RC()` and motor PI), not core transport | Optional for transport; required for complete car behavior |
| GPIO | 0 dedicated | UART pins use peripheral alternate functions | - |
| ADC / SPI / I2C | 0 | Not used by Bluetooth feature | - |

### 2.2 Pin Requirements

| Signal Name | MCU Direction | Source Pin / Function | Connection | Electrical Characteristics |
|---|---|---|---|---|
| `UART_1_TX` | Output | `PB6`, `IOMUX_PINCM23_PF_UART1_TX` | Connect to Bluetooth-module RXD | Source project does not document module RX voltage tolerance or a level shifter |
| `UART_1_RX` | Input | `PB7`, `IOMUX_PINCM24_PF_UART1_RX` | Connect to Bluetooth-module TXD | Source project does not configure an internal pull-up/pull-down for this peripheral input |
| GND | - | Board ground | Common ground with module | Required |
| Module VCC | Power | Not controlled or documented in firmware | Use the voltage required by the exact breakout/module variant | Must be verified from its hardware manual; do not infer from the UART logic level |

**Observed:** no `KEY/EN`, `STATE`, reset, or connection-status signal is assigned. **Recommendation:** verify the exact WHEELTEC module power and TTL-level requirements before wiring; firmware inspection alone cannot establish them.

### 2.3 Clock Requirements

| Clock Source | Verified Value | Purpose |
|---|---:|---|
| CPU clock | 80 MHz (`CPUCLK_FREQ`) | Application and SysTick time base |
| UART1 clock | 40 MHz `BUSCLK`, divide ratio 1 | UART baud generation |
| UART1 oversampling | 16x | UART receive/transmit sampling |
| UART1 target / generated actual baud | 9600 / 9599.81 bit/s | Bluetooth data link |
| SysTick reload | 16,777,216 cycles | 24-bit down counter; generated comment reports 209.72 ms at 80 MHz |
| TIMG0 control clock | 1.25 MHz | Downstream 5 ms control loop, not Bluetooth transport itself |

### 2.4 Interrupt Requirements

| Interrupt Source | Source Priority | Trigger Condition | Handler / Work |
|---|---:|---|---|
| `UART1_INT_IRQn` | 1 | Enabled source is `DL_UART_MAIN_INTERRUPT_DMA_DONE_RX` | `UART_1_INST_IRQHandler()` / macro-expanded `UART1_IRQHandler()` re-arms DMA |
| UART RX byte | Not enabled in current SysConfig | ISR contains a `DL_UART_IIDX_RX` case | Writes into `gBTPacket[gBTCounts++]`; currently a dormant path |
| `TIMG0_INT_IRQn` | No explicit generated priority found | 5 ms zero event | Consumes remote state in `Get_RC()` and updates motor PI/PWM |

`main()` clears and enables `UART_1_INST_INT_IRQN`. No standalone DMA IRQ is configured; DMA completion is routed through the UART interrupt source.

### 2.5 DMA Requirements

| DMA Channel | Purpose | Direction | Verified Configuration |
|---|---|---|---|
| `DMA_CH0_CHAN_ID` (0) | UART1 RX buffering | `UART_1_INST->RXDATA` to `gBTPacket[]` | Single-transfer mode, normal mode, source fixed, destination increments, byte-to-byte, external `DMA_UART1_RX_TRIG`, transfer count 200 when armed |

### 2.6 Estimated Resource Usage

The values below come from the existing linked map dated 2025-07-29; no rebuild was run because extraction keeps SysConfig-generated files strictly read-only.

- **Direct `uart_callback.o` footprint:** 1,394 bytes code and 281 bytes read/write data.
- **Key RX/parser RAM:** `gBTPacket[200]` = 200 bytes; `Receive[50]` = 50 bytes; parser/DMA flags and values make up the remainder of the 281-byte object total.
- **Math-library consequence:** `bt_control()` calls `pow()`. The linked map includes a 2,704-byte `e_pow.c.obj` plus double-precision helper routines. This is not a clean feature-only total, but it is a material migration cost.
- **Pins/peripherals:** 2 UART pins, 1 UART instance, 1 DMA channel, 1 UART IRQ, and a free-running time base.
- **Whole existing image:** 0x4ED8 = 20,184 bytes flash used and 0x93D = 2,365 bytes SRAM region used, including a 512-byte stack. These totals include OLED, motor, encoder, ADC, and other unrelated functions.

---

## 3. Code File List

### 3.1 File Structure

```text
empty_LP_MSPM0G3507_nortos_ticlang/
+-- empty.c                         # System init, main-loop calls, 5 ms control ISR
+-- empty.syscfg                    # Read-only SysConfig source/configuration evidence
+-- Control/
|   +-- uart_callback.h             # Bluetooth receive API and direction flags
|   +-- uart_callback.c             # DMA setup, polling, ISR, command parser
|   +-- control.h/.c                # APP state to differential wheel-target conversion
|   +-- show.h/.c                   # APP telemetry and parameter response frames
+-- Hardware/
|   +-- board.h/.c                  # SysTick helpers and printf-to-UART1 redirection
|   +-- motor.h/.c                  # Downstream PWM consumer
|   +-- encoder.h/.c                # Downstream wheel-speed feedback
+-- Debug/
    +-- ti_msp_dl_config.h/.c       # Read-only generated UART/DMA/clock evidence
    +-- empty_LP_MSPM0G3507_nortos_ticlang.map
                                      # Existing link/resource evidence
```

### 3.2 File Mapping to the Target Project

| Source File | Target Project Layer | Suggested Target Location / Treatment |
|---|---|---|
| `Control/uart_callback.h/.c` | Portable protocol + MSPM0 port currently mixed | Split into `BluetoothProtocol/` and a target UART/DMA port |
| `Hardware/board.c` UART/SysTick excerpts | Port/HAL | Implement as `bluetooth_port_uart.*` and monotonic-time API |
| `Control/control.c` `Get_RC()` / `Get_Target_Encoder()` | Application consumer | Adapt to target vehicle kinematics; do not couple to transport |
| `Control/show.c` `APP_Show()` | Application telemetry | Preserve frame grammar, replace global telemetry sources as needed |
| `empty.c` integration excerpts | Application startup/scheduler | Recreate initialization order, polling, and periodic consumer calls |
| `empty.syscfg` and generated `ti_msp_dl_config.*` | Hardware configuration evidence | Re-enter configuration manually on target; never copy or edit generated files as source code |

### 3.3 Dependent External Libraries / Header Files

```c
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>   /* Required by pow(); missing explicitly from uart_callback.c. */
#include <ti/driverlib/driverlib.h>
```

Platform-specific dependencies are `UART_1_INST`, `UART_1_INST_INT_IRQN`, `DMA`, `DMA_CH0_CHAN_ID`, `SysTick`, TI DriverLib UART/DMA calls, and generated SysConfig identifiers. Application-specific dependencies are `RC_Velocity`, `Velocity_KP`, `Velocity_KI`, `PID_Send`, motion flags, wheel geometry, motor state, encoder state, and `Set_PWM()`.

### 3.4 Required Source-Asset Loading Manifest

Every path below was verified readable on 2026-07-23. Files marked generated or SysConfig are evidence only and must remain read-only. No firmware blob or binary radio firmware is present.

| Required Source File | Source-Relative Path | Verified Absolute Project Path | Required Content / Purpose | Size / Identifier | Appendix Status |
|---|---|---|---|---:|---|
| `uart_callback.c` | `Control/uart_callback.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\uart_callback.c` | Complete DMA RX, poller, ISR, parser | 5,326 bytes | Listed, not embedded |
| `uart_callback.h` | `Control/uart_callback.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\uart_callback.h` | Exact public declarations and flags | 208 bytes | Embedded in 10.1 |
| `empty.c` | `empty.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\empty.c` | Initialization, main polling, 5 ms consumer ISR | 3,145 bytes | Listed, not embedded |
| `board.c` | `Hardware/board.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\board.c` | UART TX redirection and SysTick access | 1,826 bytes | Listed, not embedded |
| `board.h` | `Hardware/board.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\board.h` | Shared types, state declarations, time macros | 3,258 bytes | Listed, not embedded |
| `control.c` | `Control/control.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\control.c` | `Get_RC()`, kinematics, PI parameters | 6,073 bytes | Listed, not embedded |
| `control.h` | `Control/control.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\control.h` | Motor types, geometry, exact APIs | 1,959 bytes | Listed, not embedded |
| `show.c` | `Control/show.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\show.c` | APP outbound frame formatting | 4,390 bytes | Listed, not embedded |
| `show.h` | `Control/show.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Control\show.h` | Telemetry API declarations | 224 bytes | Listed, not embedded |
| `empty.syscfg` | `empty.syscfg` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\empty.syscfg` | Authoritative UART/DMA/pin/clock configuration evidence | 8,563 bytes; read-only | Listed, not embedded |
| `ti_msp_dl_config.c` | `Debug/ti_msp_dl_config.c` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Debug\ti_msp_dl_config.c` | Generated actual baud, DMA mode, interrupt and init evidence | 15,642 bytes; generated/read-only | Listed, not embedded |
| `ti_msp_dl_config.h` | `Debug/ti_msp_dl_config.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Debug\ti_msp_dl_config.h` | Generated pin/instance/baud/DMA identifiers | 14,179 bytes; generated/read-only | Listed, not embedded |
| Link map | `Debug/empty_LP_MSPM0G3507_nortos_ticlang.map` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Debug\empty_LP_MSPM0G3507_nortos_ticlang.map` | Existing build/resource/symbol evidence | 59,396 bytes; linked 2025-07-29 | Listed, not embedded |
| `motor.c/.h` | `Hardware/motor.c/.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.c` and `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\motor.h` | Only for complete source-car PWM behavior | 1,442 + 245 bytes | Optional downstream assets |
| `encoder.c/.h` | `Hardware/encoder.c/.h` | `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.c` and `D:\desktop\百度网盘\WHEELTEC HC-05主从一体蓝牙模块资料\5.WHEELTEC-APP-MSPM0G3507例程\CCS\empty_LP_MSPM0G3507_nortos_ticlang\Hardware\encoder.h` | Only for complete source-car feedback/telemetry behavior | 1,655 + 154 bytes | Optional downstream assets |

---

## 4. Interface Function Documentation

### 4.1 Core Receive Interfaces

#### 4.1.1 DMA Arm/Re-arm

```c
void BT_DAMConfig(void);
```

Exact source spelling is `DAM`, not `DMA`. It disables channel 0, sets UART1 RXDATA as the fixed source, sets `gBTPacket[0]` as destination, sets transfer size to 200 bytes, and enables the channel. It returns no status and performs no timeout/error reporting.

#### 4.1.2 Main-Loop Receive Poller

```c
void BTBufferHandler(void);
```

Reads the DMA remaining-transfer count, finds newly received bytes, attempts to wait for a 1 ms idle gap, and invokes `bt_control()` once for each unprocessed byte. At 100 received bytes it resets offsets and re-arms the 200-byte DMA buffer.

#### 4.1.3 Byte Parser

```c
void bt_control(uint8_t recv);
```

This symbol has external linkage in `uart_callback.c` but is not declared in `uart_callback.h`; it should be treated as an internal parser. It updates motion flags, remote speed, `Velocity_KP`, `Velocity_KI`, and `PID_Send`.

#### 4.1.4 UART Interrupt Handler

```c
void UART_1_INST_IRQHandler(void);
```

`UART_1_INST_IRQHandler` is generated as `UART1_IRQHandler`. The current enabled event is DMA RX completion; the handler calls `BT_DAMConfig()` to re-arm reception. A dormant direct-RX case stores one byte at `gBTPacket[gBTCounts++]`.

### 4.2 Outbound Interfaces

```c
int fputc(int ch, FILE *stream);
int fputs(const char * restrict s, FILE * restrict stream);
int puts(const char *_ptr);
void APP_Show(void);
```

`fputc()` waits while `DL_UART_isBusy(UART_1_INST)` and then uses `DL_UART_Main_transmitDataBlocking()`. `fputs()` transmits each byte blocking. `APP_Show()` alternates `A` and `B` frames on successive calls; when `PID_Send == 1`, it sends a `C` parameter frame first.

### 4.3 Application Consumer Interfaces

```c
void Get_RC(void);
void Get_Target_Encoder(float Vx, float Vz);
```

`Get_RC()` maps parser flags to longitudinal velocity `Move_X` and yaw-rate-like value `Move_Z`, converts mm/s to m/s, scales turning by `RC_Velocity / 200`, and calls `Get_Target_Encoder()` for differential kinematics.

### 4.4 Feature Global State

```c
#define BT_PACKET_SIZE (200)
volatile uint8_t gBTPacket[BT_PACKET_SIZE];
volatile uint8_t gBTCounts;
volatile uint8_t lastBTCounts; /* declared but unused */
volatile bool gCheckBT;        /* declared but unused */
uint8_t RecvOverFlag;          /* declared but unused */

int Flag_Left;
int Flag_Right;
int Flag_Direction;
int Turn_Flag;

extern uint8_t PID_Send;
extern float RC_Velocity;
extern float Velocity_KP;
extern float Velocity_KI;
```

`gBTPacket` and counter variables are volatile, but motion flags and float parameters shared between main context and the 5 ms interrupt are not volatile and are not protected by a critical section.

---

## 5. Implementation Details

### 5.1 Initialization Path

Observed source path:

1. `main()` calls `SYSCFG_DL_init()`.
2. Generated init powers/configures UART1, sets 9600 8-N-1, enables `DMA_DONE_RX`, enables the UART RX DMA event, initializes DMA channel mode, and starts SysTick.
3. `main()` clears and enables `UART_1_INST_INT_IRQN`.
4. **Gap:** neither generated init nor `main()` sets DMA source/destination/transfer size or enables DMA channel 0. Only `BT_DAMConfig()` does so, but its only call site is the DMA-complete ISR that cannot occur before reception is armed.

Therefore, static evidence does not support claiming that the checked-in startup path can receive Bluetooth bytes by DMA.

### 5.2 Receive Data Flow

```text
Bluetooth UART byte
  -> UART1 RXDATA
  -> DMA_CH0 external RX trigger
  -> gBTPacket[0..199]
  -> BTBufferHandler() polls remaining count
  -> bt_control(each new byte)
  -> flags / RC_Velocity / PI parameters
  -> TIMG0 5 ms ISR calls Get_RC()
  -> MotorA.Target_Encoder / MotorB.Target_Encoder
  -> PI and PWM (downstream, not core Bluetooth transport)
```

The intended idle rule is “process after the DMA count has stopped changing for 1 ms.” The source declares `tick` as a non-static automatic local variable, so its value does not persist between calls. This invalidates the intended timing state machine; see section 9.

### 5.3 Motion Command Protocol

All values below are source-observed byte values.

| Input byte | Hex | Effect |
|---|---:|---|
| `I` or `J` | `0x49` / `0x4A` | Select direction/rocker interface (`Turn_Flag = 0`) |
| `K` | `0x4B` | Select steering interface (`Turn_Flag = 1`) |
| `A`..`H` | `0x41`..`0x48` | In direction mode, set direction 1..8 |
| binary 1..8 | `0x01`..`0x08` | In direction mode, also set direction 1..8 |
| `X` | `0x58` | Increase `RC_Velocity` by 100 mm/s |
| `Y` | `0x59` | Decrease `RC_Velocity` by 100 mm/s |
| Any unmatched byte | varies | Usually clears `Flag_Direction`; in steering mode also clears left/right rotation flags |

Direction mapping used by `Get_RC()`:

| Direction | Source command | `Move_X` before unit conversion | `Move_Z` before speed scaling | Interpreted motion |
|---:|---|---:|---:|---|
| 1 | `A` / `0x01` | `+RC_Velocity` | 0 | Forward |
| 2 | `B` / `0x02` | `+RC_Velocity` | `-PI/2` | Forward + source-defined right turn |
| 3 | `C` / `0x03` | 0 | `-PI/2` | Right rotation |
| 4 | `D` / `0x04` | `-RC_Velocity` | `-PI/2` | Reverse + source-defined right turn |
| 5 | `E` / `0x05` | `-RC_Velocity` | 0 | Reverse |
| 6 | `F` / `0x06` | `-RC_Velocity` | `+PI/2` | Reverse + source-defined left turn |
| 7 | `G` / `0x07` | 0 | `+PI/2` | Left rotation |
| 8 | `H` / `0x08` | `+RC_Velocity` | `+PI/2` | Forward + source-defined left turn |
| 0/default | other | 0 | 0 | Stop target |

In steering mode, `C` sets right rotation, `G` sets left rotation, `A` selects forward, and `E` selects reverse. Other bytes clear the relevant state.

### 5.4 Parameter Command Protocol

The parser collects bytes from `{` through the byte before `}` into `Receive[50]`. The observed digit parser assumes a frame shaped like:

```text
{<index>#<unsigned decimal digits>}
```

Examples derived from the exact indexing logic:

| Frame | Effect |
|---|---|
| `{0#450}` | `Velocity_KP = 450` |
| `{1#320}` | `Velocity_KI = 320` |
| `{2#600}` | `RC_Velocity = 600` mm/s |
| `{0#P}` | `PID_Send = 1`; requests a `C` parameter response because `Receive[3] == 'P'` |
| Index `3`..`8` | Parsed but switch cases currently do nothing |

Only ASCII digits are valid in the implemented numeric calculation. There is no sign, decimal-point, length, character, overflow, or checksum validation.

### 5.5 Telemetry Protocol

`APP_Show()` emits ASCII frames ending in `}$`:

```text
{A<abs_left_mm_s>:<abs_right_mm_s>:0:0}$
{B<abs_left_mm_s>:<abs_right_mm_s>:0}$
{C<Velocity_KP>:<Velocity_KI>:<RC_Velocity>:0:0:0:0:0:0}$
```

`A` and `B` frames alternate on each call. The left/right values are absolute values, so direction signs are discarded. `C` is sent once after a parameter query and clears `PID_Send`.

### 5.6 State and Concurrency Rules

- DMA writes `gBTPacket[]`; the main loop reads it by polling the remaining transfer count.
- The UART interrupt may disable and reinitialize DMA when all 200 transfers complete.
- The main loop calls `bt_control()` and writes flags/float parameters.
- TIMG0 interrupt reads those values every 5 ms and updates control targets.
- The main loop calls blocking UART transmission through `APP_Show()` with no explicit rate limiter.
- No RTOS primitives, queues, locks, critical sections, memory barriers, or atomic snapshots are present.

---

## 6. Configuration Parameter Table

### 6.1 Hardware Configuration Parameters

| Parameter / Identifier | Default | Unit | Ownership | Operational Consequence |
|---|---:|---|---|---|
| `UART_1_INST` | UART1 | instance | SysConfig-generated | Bluetooth transport peripheral |
| `GPIO_UART_1_TX_PIN` | PB6 | pin | SysConfig-generated | MCU TX to module RX |
| `GPIO_UART_1_RX_PIN` | PB7 | pin | SysConfig-generated | Module TX to MCU RX |
| `UART_1_BAUD_RATE` | 9600 | bit/s | SysConfig-generated | Must match module data-mode baud |
| UART format | 8-N-1 | bits | SysConfig-generated | No parity and no flow control |
| UART clock | BUSCLK / 1 = 40 MHz | Hz | SysConfig-generated | Produces actual 9599.81 bit/s |
| UART interrupt priority | 1 | NVIC priority | SysConfig-generated | Lower urgency than source priority-0 interrupts |
| `DMA_CH0_CHAN_ID` | 0 | channel | SysConfig-generated | Exclusive resource requirement |
| DMA source/destination width | byte / byte | bytes | SysConfig-generated | One byte per UART RX trigger |
| SysTick reload | 16,777,216 | cycles | SysConfig-generated | 24-bit free-running time source |

### 6.2 Software Configuration Parameters

| Parameter | Default | Unit / Range | Ownership | Consequence |
|---|---:|---|---|---|
| `BT_PACKET_SIZE` | 200 | bytes; macro | `uart_callback.c` | DMA buffer capacity and transfer count |
| DMA early re-arm threshold | `BT_PACKET_SIZE / 2` = 100 | received bytes | `BTBufferHandler()` | Buffer is reset after processing 100 or more bytes |
| Intended idle gap | `SysTick_MS(1)` | 1 ms | `BTBufferHandler()` | Intended frame/burst boundary; implementation is defective |
| `Receive` capacity | 50 | bytes | `bt_control()` static local | Parameter-frame buffer; no bounds enforcement |
| `RC_Velocity` | 200 | mm/s | `empty.c` | Initial linear speed |
| Speed step | 100 | mm/s per `X`/`Y` | `bt_control()` | No minimum/maximum clamp |
| `Velocity_KP` | 400 | source controller units | `control.c` | Incremental PI proportional gain |
| `Velocity_KI` | 300 | source controller units | `control.c` | Incremental PI integral gain |
| Control period | 5 | ms | TIMG0 SysConfig | Remote command consumer and motor loop period |
| `Wheelspacing` | 0.1610 | m | `control.h` | Differential kinematics |

### 6.3 Performance Parameters

| Metric | Value / Status |
|---|---|
| Raw UART line rate | 9600 bit/s |
| Maximum theoretical 8-N-1 payload rate | Approximately 960 bytes/s (engineering calculation, not measured) |
| Receive buffer | 200 bytes, but source poller re-arms at 100 processed bytes |
| Command processing cadence | Main-loop dependent; no guaranteed upper bound |
| Car control consumption | Every 5 ms (200 Hz), if TIMG0 interrupt runs |
| Telemetry cadence | Unbounded main-loop alternation; not measured and not explicitly throttled |
| End-to-end latency / packet loss / reconnect time | No measurements available |

---

## 7. Integration Steps

### 7.1 Hardware and Configuration

1. Cross-connect target UART TX to module RXD and target UART RX to module TXD; connect grounds.
2. Verify the exact Bluetooth breakout's supply and logic-level requirements from hardware documentation.
3. Manually configure one UART for 9600, 8-N-1, TX+RX, no flow control.
4. Configure one RX DMA channel: UART RX trigger, fixed byte source, incrementing byte destination, normal single-transfer mode, 200 transfers.
5. Configure a UART/DMA-complete event and an available monotonic time base with at least 1 ms resolution.
6. On MSPM0 SysConfig targets, apply these settings in the GUI and regenerate in the target project only. Do not copy or edit this source project's `empty.syscfg` or generated `ti_msp_dl_config.*`.

### 7.2 Initialization Order

The following is a source-specific corrective integration example. The `BT_DAMConfig()` call is a **recommendation required to arm RX DMA**; it is missing from the observed `main()`.

```c
int main(void)
{
    SYSCFG_DL_init();

    BT_DAMConfig(); /* Required recommendation: arm UART1 RX DMA. */
    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);

    for (;;) {
        BTBufferHandler();
        /* Send telemetry from a deliberately rate-limited scheduler. */
    }
}
```

Before using this verbatim, fix or replace the idle-gap logic described in section 9 and add an RX/link failsafe.

### 7.3 Main-Loop and Periodic Calls

Core transport/protocol loop:

```c
for (;;) {
    BTBufferHandler();

    if (telemetry_period_elapsed()) {
        APP_Show();
    }
}
```

Complete source-car behavior also requires a 5 ms periodic call to `Get_RC()`, then the existing encoder/PI/PWM chain. A target that only needs Bluetooth command transport should instead publish a validated command structure to its own control layer.

### 7.4 Target-Neutral Port Boundary

A safer migration should separate protocol from TI hardware calls:

```c
typedef struct {
    int direction;       /* 0..8 */
    int turn_left;
    int turn_right;
    float speed_mm_s;
    float velocity_kp;
    float velocity_ki;
    bool parameter_reply_requested;
} BluetoothCommandState;

void BluetoothProtocol_Init(BluetoothCommandState *state);
void BluetoothProtocol_PushByte(BluetoothCommandState *state, uint8_t byte);
size_t BluetoothProtocol_FormatTelemetry(char *dst, size_t capacity);
```

The UART/DMA port should own buffer arming, producer/consumer indices, DMA wrap handling, and timestamps. The application should consume an atomic snapshot and enforce link timeout/safe stop.

### 7.5 Interrupt Integration

Preserve the target vector name required by the generated device configuration. For the current MSPM0 source, `UART_1_INST_IRQHandler` macro-expands to `UART1_IRQHandler`. On DMA completion, clear/acknowledge the event as required by the target HAL and re-arm the buffer. Do not enable the direct RX-byte path unless `gBTCounts` is bounded or replaced with a ring buffer.

---

## 8. Testing and Verification

### 8.1 Extraction-Time Evidence

- All manifest source/config/map files were readable on 2026-07-23.
- Source, generated configuration, and the existing 2025-07-29 link map were statically cross-checked.
- The existing `.out`, `.hex`, object files, and map show that the project was linked previously.
- No source-level unit tests, Bluetooth loopback tests, logic-analyzer captures, packet-loss measurements, or hardware validation records were found.
- No rebuild was run during extraction because the project build can invoke SysConfig and regenerate protected files.

### 8.2 Parser Unit Tests

Isolate the protocol parser from hardware and verify at least:

| Test Input | Expected State |
|---|---|
| `I`, `A` | direction mode, direction 1 |
| `I`, `H` | direction mode, direction 8 |
| `K`, `C` | steering mode, right-rotation flag set |
| `K`, `G` | steering mode, left-rotation flag set |
| `X` from default | speed becomes 300 mm/s |
| `Y` from default | speed becomes 100 mm/s |
| `{0#450}` | `Velocity_KP == 450` |
| `{1#320}` | `Velocity_KI == 320` |
| `{2#600}` | `RC_Velocity == 600` |
| `{0#P}` | parameter response requested |
| More than 50 bytes before `}` | Must be rejected without memory overwrite after migration |
| Invalid digit, missing `{`, missing `}` | Must be rejected after migration |

### 8.3 UART/DMA Hardware Tests

1. After startup, inspect DMA channel 0 and confirm source address, destination address, transfer count 200, and enabled state.
2. Send `A` at 9600 8-N-1 and confirm PB7 activity, DMA remaining count decrement, and `Flag_Direction == 1`.
3. Send 1, 49, 50, 99, 100, 199, and 200-byte bursts; verify no loss, duplication, out-of-bounds access, or stale bytes.
4. Test inter-byte gaps below and above 1 ms and confirm the chosen framing policy.
5. Simultaneously transmit telemetry and receive commands to exercise full duplex and main-loop blocking.
6. Use a logic analyzer to confirm PB6/PB7 baud and actual frame timing.

### 8.4 Integration and Safety Tests

- Verify all eight directions and both steering-mode rotations with wheels lifted first.
- Verify sign conventions and left/right motor mapping on the actual chassis.
- Disconnect Bluetooth while moving; the migrated target must enter safe stop within the specified timeout.
- Apply repeated `X`/`Y` commands and malformed parameter values; verify configured speed/gain bounds.
- Measure command-to-motor latency, telemetry rate, RX loss rate, reconnect time, and CPU load.
- Confirm `A/B/C` frames are accepted and displayed correctly by the exact APP version.

### 8.5 Acceptance Criteria

The feature should not be declared migration-ready until:

- RX DMA is armed at startup and survives wrap/re-arm tests.
- Parser bounds/format checks pass.
- A link-loss safe stop is implemented and measured.
- Shared command state is transferred safely between main and interrupt contexts.
- UART errors and sustained full-duplex traffic do not cause command loss.
- Hardware power/logic-level compatibility is documented for the exact module.

---

## 9. Notes and Known Issues

### 9.1 Critical / High-Severity Issues

1. **RX DMA is not armed in the observed startup path.**
   - **Evidence:** generated DMA init configures only channel mode; `main()` never calls `BT_DAMConfig()`; the only call is inside the DMA-complete ISR.
   - **Consequence:** DMA reception cannot be assumed operational after reset.
   - **Migration action:** explicitly arm DMA after peripheral initialization and before enabling normal operation.

2. **No communication timeout or motion failsafe.**
   - **Evidence:** the last direction flags remain until another byte changes them; module connection state is not read.
   - **Consequence:** a vehicle may retain its last motion target after radio/link loss.
   - **Migration action:** timestamp the last valid command and force stop after a measured, application-approved timeout.

3. **The intended 1 ms idle timestamp does not persist.**
   - **Evidence:** `uint32_t tick = 0;` is automatic inside `BTBufferHandler()` and is reinitialized on every call.
   - **Consequence:** the elapsed-time calculation does not measure from the last received byte as intended.
   - **Migration action:** use persistent state or a producer/consumer ring buffer; test wrap behavior.

4. **Parameter-frame buffer can overflow.**
   - **Evidence:** `Receive[i] = Usart_Receive; i++;` has no `i < 50` check.
   - **Consequence:** an unterminated or oversized frame can corrupt memory.
   - **Migration action:** enforce capacity and reset/reject malformed frames.

### 9.2 Medium-Severity Issues

1. Motion flags and float parameters are shared between main and the 5 ms ISR without `volatile`, critical sections, or an atomic snapshot.
2. `APP_Show()` is called on every main-loop pass and uses blocking UART transmission; there is no explicit telemetry rate limit.
3. Telemetry converts both wheel speeds to absolute values, so reverse direction is not represented.
4. `RC_Velocity` and parsed gains have no range checking; repeated `Y` can make speed negative.
5. Numeric parsing accepts only unsigned digits but does not validate them; other ASCII bytes participate in arithmetic.
6. `pow()` introduces a large double-precision library cost for decimal digit accumulation that can be replaced by `value = value * 10 + digit`.
7. The ISR's direct RX case has no 200-byte bounds check. It is dormant in the current configuration but dangerous if RX interrupts are enabled later.
8. Re-arming DMA at `recvsize >= 100` disables the channel and resets the destination; bytes arriving during that window may be lost. No measurement exists.
9. UART framing/overrun/noise errors are not inspected or cleared explicitly, and no error counters are kept.

### 9.3 Portability and Documentation Gaps

- `uart_callback.c` calls `pow()` without explicitly including `<math.h>`.
- Headers have circular inclusion (`board.h` includes `uart_callback.h`, which includes `board.h`). Include guards prevent recursion, but the coupling should be removed during migration.
- `BT_DAMConfig` is misspelled and returns no error status; preserve the spelling only when loading the source, not as a new API convention.
- The project README is still TI's generic empty-example README and does not document Bluetooth pins, module power, APP version, wiring, or test results.
- The exact module model/revision, VCC range, IO voltage tolerance, pairing PIN, master/slave mode, and AT configuration are unavailable in the source project.
- The APP-side protocol specification is absent; command meanings above are reconstructed from firmware and should be verified against the actual APP.
- The current project uses MSPM0 SDK `2.01.00.03` and SysConfig tool `1.20.0+3587`; target identifiers and APIs may differ in another SDK.

---

## 10. Appendix

### 10.1 Complete Embedded Source File

The small public header is reproduced completely. All other required files are intentionally loaded from the verified manifest paths in section 3.4 so their exact contents and notices are preserved.

**File: `Control/uart_callback.h`**

```c
#ifndef _UART_CALLBACK_H_
#define _UART_CALLBACK_H_
#include "board.h"


void BT_DAMConfig(void);

void BTBufferHandler(void);

extern int Flag_Left, Flag_Right, Flag_Direction, Turn_Flag;

#endif 
```

### 10.2 Representative Protocol Transcript

```text
APP -> MCU: I
APP -> MCU: A
Result: direction mode, forward target at current RC_Velocity

APP -> MCU: {2#600}
Result: RC_Velocity becomes 600 mm/s

APP -> MCU: {0#P}
MCU -> APP: {C400:300:600:0:0:0:0:0:0}$

MCU -> APP: {A125:127:0:0}$
MCU -> APP: {B125:127:0}$
```

The numeric transcript is illustrative of the exact source grammar; it is not a captured hardware session.

### 10.3 License / Redistribution Notes

- `empty.c` and generated TI files carry the TI BSD-style license text; retain required notices when redistributing source or binaries.
- WHEELTEC application/control files contain an “All rights reserved” banner but no explicit redistribution license in the inspected files. Confirm permission before redistributing those files outside the authorized project context.
- No embedded HC-05 firmware image or third-party binary blob is included in the project.

### 10.4 Handoff to `$migrate-feature`

- **Source platform:** MSPM0G3507, bare-metal TI DriverLib, SysConfig-generated peripheral setup, 80 MHz CPU / 40 MHz UART bus clock.
- **Target-neutral requirements:** one full-duplex 9600 8-N-1 UART, buffered RX (DMA or safe IRQ ring buffer), monotonic time source, validated byte parser, bounded command state, telemetry formatter, and link-loss safe stop.
- **Platform-specific dependencies:** TI UART/DMA/NVIC/SysTick APIs and all `UART_1_*`, `DMA_CH0_*`, and GPIO generated identifiers.
- **Asset status:** all source assets required to understand and reproduce the feature are readable and recorded with verified absolute paths.
- **Validation status:** source extraction is complete, but operational behavior is **not hardware-verified**. The initialization, timeout, bounds, and concurrency issues in section 9 must be resolved and tested during migration; do not blindly copy the current implementation.

---

**End of document**
