# Feature Extraction: NRF24L01 - STM32 to MSPM0G3507

- Extraction date: 2026-07-23
- Source project: NRF24L01 V1.0 two-module bidirectional communication example (`Target 1`)
- Verified source root: `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信`
- Source MCU/framework: STM32F103C8, STM32F10x Standard Peripheral Library V3.5.0, Keil ARMCC 5.06 update 5 build 528
- Target MCU: MSPM0G3507
- Target project path: Not identified
- MSPM0 SDK evidence root: `D:\ti\mspm0_sdk_2_08_00_03\source`
- Migration readiness: Not ready

## 1. Feature Overview and Source Identity

The feature drives an external NRF24L01 radio module from five GPIO signals. It implements a GPIO-bit-banged, full-duplex, SPI-mode-0 byte exchange; NRF register and payload commands; power-down, standby, RX, and TX mode changes; fixed-width four-byte transmit and receive buffers; polling-based send/receive completion; and reinitialization after selected errors. `main()` initializes the radio, sends when a key event is detected, and polls for received packets on every main-loop iteration.

The source does not use an STM32 SPI peripheral, NRF IRQ input, DMA, RTOS task, or feature ISR. Static inspection verifies source intent and inclusion in the Keil project, but no source build log, radio measurement, or hardware test result is present.

| Claim | Evidence file | Exact identifier/value | Classification |
|---|---|---|---|
| Source MCU selection | `Project.uvprojx` (`D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Project.uvprojx`) | `<Device>STM32F103C8</Device>` | Verified fact |
| Source device density/startup selection | `Project.uvprojx`; `Start/startup_stm32f10x_md.s` | `startup_stm32f10x_md.s`; reset handler calls `SystemInit` then `__main` | Verified fact |
| Framework | `User/stm32f10x_conf.h`; `Project.uvprojx`; `Hardware/NRF24L01.c` | Standard Peripheral Library V3.5.0; `USE_STDPERIPH_DRIVER`; `RCC_APB2PeriphClockCmd`, `GPIO_Init`, `GPIO_WriteBit` | Verified fact |
| Compiler/toolchain | `Project.uvprojx` | `ARM-ADS`; `V5.06 update 5 (build 528)::ARMCC`; `uAC6=0` | Verified fact |
| Build include roots | `Project.uvprojx` | `.\Start;.\Library;.\User;.\System;.\Hardware` | Verified fact |
| Core clock configured by startup code | `Start/system_stm32f10x.c`; `Start/stm32f10x.h` | `SYSCLK_FREQ_72MHz 72000000`; default `HSE_VALUE 8000000`; HSE x9 PLL | Verified fact |
| Project metadata clock differs from runtime startup configuration | `Project.uvprojx`; `Start/system_stm32f10x.c` | Project CPU metadata says `CLOCK(12000000)` while startup selects 72 MHz | Verified fact |
| NRF driver identity | `Hardware/NRF24L01.c` | `NRF24L01无线通信模块驱动程序`, version `V1.0`, created/released `2025.6.9` | Verified fact |
| Feature entry points | `User/main.c`; `Hardware/NRF24L01.h` | `NRF24L01_Init()`, `NRF24L01_Send()`, `NRF24L01_Receive()` | Verified fact |
| Bus implementation | `Hardware/NRF24L01.c` | `NRF24L01_SPI_SwapByte()` toggles GPIO SCK and MOSI and samples MISO; mode 0; MSB first | Verified fact |
| Build inclusion | `Project.uvprojx` | Explicit entries for `NRF24L01.c/.h`, `NRF24L01_Define.h`, `main.c`, `stm32f10x_gpio.c`, and `stm32f10x_rcc.c` | Verified fact |
| Source compilation or hardware operation | Not identified | No `Objects`, build log, test log, or measurement was found | Engineering inference |

## 2. Hardware Requirements and Peripheral Mapping

| Source resource | Source configuration | Required behavior | MSPM0G3507 candidate | Classification | Resource status |
|---|---|---|---|---|---|
| External radio module | Named `NRF24L01` in `Hardware/NRF24L01.c/.h`; exact module schematic/revision not present | Provide CE, active-low CSN, SCK, MOSI, MISO, power, and ground; electrical limits must match the selected module | External NRF24L01 module; exact board/revision Not identified | Verified fact | Gap |
| CE | STM32 PA0; push-pull output; initialized low | Digital output; low exits TX/RX, high enters the mode selected by CONFIG | Any target GPIO confirmed free by the target project | Unverified recommendation | Unresolved |
| CSN | STM32 PA1; push-pull output; initialized high | Digital output; high idle; low for an entire command plus data transaction | Any target GPIO confirmed free; software-controlled CS is preferred for source-equivalent transaction boundaries | Unverified recommendation | Unresolved |
| SCK | STM32 PA2; push-pull output; initialized low | SPI mode 0 clock: idle low, sample MISO after rising edge, return low after each bit | GPIO for a source-equivalent software bus, or an SPI clock pin for a hardware-SPI redesign | Unverified recommendation | Unresolved |
| MOSI | STM32 PA3; push-pull output; initialized low | Output MSB first before each rising edge | GPIO or selected SPI controller output | Unverified recommendation | Unresolved |
| MISO | STM32 PA4; pull-up input | Sample one bit after SCK rises; high when source pin reads high | GPIO input with pull-up for software bus, or selected SPI controller input | Unverified recommendation | Unresolved |
| NRF IRQ | Explicitly unused; status is polled | No interrupt requirement in the source behavior | Leave unconnected/unused for the first parity port, or add later only with a redesigned state machine | Engineering inference | Available |
| STM32 GPIOA clock | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE)` | GPIO port available before pin configuration and access | Human-applied SysConfig initialization; no target port/instance selected | Unverified recommendation | Unresolved |
| STM32 GPIO output configuration | PA0-PA3, `GPIO_Mode_Out_PP`, `GPIO_Speed_50MHz` | Four push-pull digital outputs; the `50MHz` setting is an STM32 output-mode limit, not measured SPI frequency | MSPM0 GPIO digital outputs, normal drive unless bench evidence requires otherwise | Engineering inference | Unresolved |
| STM32 GPIO input configuration | PA4, `GPIO_Mode_IPU` | Digital input with internal pull-up | MSPM0 digital input with pull-up | Unverified recommendation | Unresolved |
| SPI protocol | Software SPI, Motorola mode 0, MSB first, 8 bits | Preserve CPOL=0, CPHA=0, MSB-first 8-bit full-duplex transfers and CSN transaction boundaries | Software GPIO implementation or hardware SPI controller using `DL_SPI_FRAME_FORMAT_MOTO4_POL0_PHA0`, `DL_SPI_DATA_SIZE_8`, `DL_SPI_BIT_ORDER_MSB_FIRST` | Unverified recommendation | Unresolved |
| SPI rate | Determined implicitly by 72 MHz CPU, library-call overhead, and instruction timing; not measured | Remain within the radio/module SPI timing limits and meet CSN/SCK timing | Configure only after module documentation and logic-analyzer measurement; exact rate Not identified | Engineering inference | Gap |
| System clock | Runtime startup selects 72 MHz; software SPI has no explicit divider | Target timing must not assume the STM32 loop rate | Target clock selection Not identified; use time-based deadlines rather than loop counts | Unverified recommendation | Unresolved |
| Interrupts | No feature ISR and no NRF IRQ use | Entire source driver runs synchronously in main context | None required for source-equivalent baseline | Verified fact | Available |
| DMA | No DMA path | None required for source-equivalent baseline | None | Verified fact | Available |
| Timers | No feature timer; send timeout is a poll count | A real monotonic time source is recommended for bounded target waits | Existing target base tick/timer Not identified | Unverified recommendation | Unresolved |
| Static RAM | Four global arrays: 5 + 4 + 5 + 4 bytes | At least 18 bytes of mutable static storage, excluding alignment, stack, and application counters | MSPM0 RAM; exact linker/resource usage not measured | Verified fact | Unresolved |
| Flash/code | Not measured | Hold protocol constants and driver logic | MSPM0 flash usage Not identified | Engineering inference | Gap |
| Electrical supply and logic levels | Not identified in source | Must match the exact radio module and MSPM0G3507 I/O limits | Not identified until module schematic/datasheet and board are selected | Unverified recommendation | Gap |
| Power integrity/decoupling | Not identified in source | Must support TX current transients without radio reset or SPI corruption | Confirm module supply rail and local decoupling on the target board | Unverified recommendation | Gap |

## 3. Code, Build Inputs, and Required Assets

```text
01-NRF24L01两个模块互相通信/
+-- Project.uvprojx                         # Keil target, device, compiler, includes, build inputs
+-- Hardware/
|   +-- NRF24L01.c                         # Complete driver and configuration
|   +-- NRF24L01.h                         # Extern buffers and public API
|   +-- NRF24L01_Define.h                  # NRF commands and register addresses
+-- User/
|   +-- main.c                             # Init, send trigger, and receive polling
|   +-- stm32f10x_it.c                     # Empty/template ISR evidence; no NRF ISR
|   +-- stm32f10x_conf.h                   # SPL configuration/header aggregation
+-- Start/
|   +-- startup_stm32f10x_md.s             # Selected startup input
|   +-- system_stm32f10x.c/.h              # Runtime clock configuration
|   +-- stm32f10x.h                        # Device/CMSIS definitions and SPL include chain
+-- Library/
|   +-- stm32f10x_gpio.c/.h                # GPIO APIs used by the driver
|   +-- stm32f10x_rcc.c/.h                 # GPIO clock API used by the driver
+-- System/
    +-- Delay.c/.h                         # Demo UI delays; not called by the NRF driver
```

| File role | Source-relative path | Verified absolute path | Exact identifiers or build evidence | Classification |
|---|---|---|---|---|
| Driver implementation | `Hardware/NRF24L01.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.c` | All NRF GPIO, software-SPI, command, mode, initialization, send, receive, and recovery functions | Verified fact |
| Driver interface | `Hardware/NRF24L01.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.h` | Four extern arrays and public command/feature APIs | Verified fact |
| Protocol constants | `Hardware/NRF24L01_Define.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01_Define.h` | NRF command opcodes and register addresses | Verified fact |
| Application integration | `User/main.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\main.c` | Calls `NRF24L01_Init`, key-triggered `NRF24L01_Send`, continuous `NRF24L01_Receive` | Verified fact |
| Interrupt-path evidence | `User/stm32f10x_it.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\stm32f10x_it.c` | Only template Cortex exception handlers and a commented `PPP_IRQHandler`; no NRF/GPIO/SPI handler | Verified fact |
| Keil build metadata | `Project.uvprojx` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Project.uvprojx` | Explicit feature and library file entries; STM32F103C8; ARMCC 5 | Verified fact |
| Device and framework configuration | `Start/stm32f10x.h`; `User/stm32f10x_conf.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\stm32f10x.h`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\stm32f10x_conf.h` | `USE_STDPERIPH_DRIVER` include chain; SPL V3.5.0 | Verified fact |
| Clock/startup input | `Start/startup_stm32f10x_md.s`; `Start/system_stm32f10x.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\startup_stm32f10x_md.s`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\system_stm32f10x.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\system_stm32f10x.h` | Reset-to-`SystemInit` path and 72 MHz clock definition | Verified fact |
| STM32 port dependencies | `Library/stm32f10x_gpio.c/.h`; `Library/stm32f10x_rcc.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_gpio.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_rcc.c` | `GPIO_Init`, `GPIO_WriteBit`, `GPIO_ReadInputDataBit`, `RCC_APB2PeriphClockCmd` | Verified fact |
| Demo-only delay dependency | `System/Delay.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\System\Delay.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\System\Delay.h` | `Delay_ms(100)` is used only for OLED TX/RX indication, not radio timing | Verified fact |
| External radio specification/module schematic | Not identified | Not identified | No readable product specification, module pinout, or board schematic in the source tree | Engineering inference |

### Required Source-Asset Loading Manifest

All listed source files were readable at extraction time. SHA-256 identifiers are included to make the handoff reproducible. The absent external module documentation remains an extraction gap.

| Required file | Relative path | Verified absolute path | Exact purpose | Size/identifier | Load/read status | Appendix disposition |
|---|---|---|---|---|---|---|
| Driver implementation | `Hardware/NRF24L01.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.c` | Complete feature implementation | 25230 bytes; SHA-256 `9125A89FC43C346E92893BA4B10C9F25A4015C12F82F5EA591C07317FFCA68ED` | Loaded and readable | Referenced by verified absolute path |
| Driver API | `Hardware/NRF24L01.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.h` | Public functions and buffers | 1311 bytes; SHA-256 `33FE70D70DF71083122201CC499C73DC980DE296E802BDE35DF24BB15E2E74A9` | Loaded and readable | Referenced by verified absolute path |
| NRF constants | `Hardware/NRF24L01_Define.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01_Define.h` | Command and register constants | 3515 bytes; SHA-256 `376679F71A90DA81B148B9F45D720A63664DC0235933F992F02121044401EDA9` | Loaded and readable | Referenced by verified absolute path |
| Application caller | `User/main.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\main.c` | Initialization and main-loop call path | 3866 bytes; SHA-256 `43B242FA51947D1C36EC6598EBAA0E231D02B4D185F4296B7068CC389F137D50` | Loaded and readable | Referenced by verified absolute path |
| Interrupt-path evidence | `User/stm32f10x_it.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\stm32f10x_it.c` | Confirms no feature ISR is implemented | 4405 bytes; SHA-256 `317179050A5070DBD5357385CC7EEA92D309D92797E9B3E84F864776EA8DD51E` | Loaded and readable | Referenced by verified absolute path |
| Build metadata | `Project.uvprojx` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Project.uvprojx` | Device/compiler/include/build-input evidence | 26883 bytes; SHA-256 `441A6CBA6FCC191A1D726D5F65D620EB96454CAB3B7E1F0C63A5E5AD0F9372D6` | Loaded and readable | Referenced by verified absolute path |
| Selected startup | `Start/startup_stm32f10x_md.s` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\startup_stm32f10x_md.s` | Reset and device-density evidence | 12765 bytes; SHA-256 `8BFF69ADFF662663C0FCBEE4CFBEB3ED9FF2B7501527F24815789F2736420D23` | Loaded and readable | Referenced by verified absolute path |
| System clock implementation | `Start/system_stm32f10x.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\system_stm32f10x.c` | Runtime clock and timing context | 36557 bytes; SHA-256 `45F52950F5FC6509920FB26D1362E8457907C2D62FA455CBE3C6CE6DAA974A76` | Loaded and readable | Referenced by verified absolute path |
| System clock API | `Start/system_stm32f10x.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\system_stm32f10x.h` | `SystemCoreClock` and `SystemInit` declarations | 2085 bytes; SHA-256 `919DC1F5C6BBBA74CB712E8EC7CF73F1988EAFA9438C706526FB401A2AB4672D` | Loaded and readable | Referenced by verified absolute path |
| Device header | `Start/stm32f10x.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Start\stm32f10x.h` | STM32 types, registers, and SPL include chain | 633941 bytes; SHA-256 `4EE722D262C1E7D7505D7DC7EEB8CCAAF67158B51EE4BC177397CD64E74E1B3A` | Loaded and readable | Referenced by verified absolute path |
| SPL configuration | `User/stm32f10x_conf.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\stm32f10x_conf.h` | GPIO/RCC header inclusion and SPL version | 3259 bytes; SHA-256 `D5F06AFEB57A339FD877EC6BD7F75BD8A940A38108CE69ED3CB591CAA4CD0620` | Loaded and readable | Referenced by verified absolute path |
| GPIO implementation/header | `Library/stm32f10x_gpio.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_gpio.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_gpio.h` | STM32 GPIO semantics used by port code | 23221/20175 bytes; SHA-256 `8255650B583B2BAB2C320E0974309A6CCF26F661E7AD1B54282C0F0E2B9A1ACF` / `EF945FE7B2E4A8F3BF8FA22D44274085444DEC80424F91606A1467EA4E69626F` | Loaded and readable | Referenced by verified absolute path |
| RCC implementation/header | `Library/stm32f10x_rcc.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_rcc.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Library\stm32f10x_rcc.h` | STM32 GPIO clock semantics | 51271/30452 bytes; SHA-256 `F23BBC9B83E44E69F5DC34F072867F0087A3EB0452034AB09C363088D2354CD9` / `894E140A70B0CDC94E4E96C5011DEF9DCA5A103752783C3BB7CAB538FC426F9E` | Loaded and readable | Referenced by verified absolute path |
| Demo delay implementation/header | `System/Delay.c/.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\System\Delay.c`; `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\System\Delay.h` | Distinguish UI delay from radio behavior | 838/135 bytes; SHA-256 `03AFAF6279EF043EFB2DBE9468A0405FD187B0C32C3F100D3E9E6ECE0BD1D64D` / `F0BF8CBD91C797EF0E64860AE1D05DC310481FD97E72FC487401B131AF1346AD` | Loaded and readable | Referenced by verified absolute path |
| Radio product specification and selected module schematic/pinout | Not identified | Not identified | Electrical limits, supply/decoupling, SPI maximum/minimum timing, CE timing, power-up timing, and radio-state requirements | Not identified | Missing | Not included |

## 4. Interfaces, State, and Execution Context

All feature functions have external linkage in `NRF24L01.c`; only the command/mode/high-level functions below are declared in `NRF24L01.h`. The GPIO and byte-swap helpers are implementation details despite their external linkage. No feature state is `volatile` because the source has no ISR or concurrent task access.

| Kind | Exact source identifier/signature | Inputs/outputs and status semantics | State/buffer ownership | Execution context and callers | Evidence | Classification |
|---|---|---|---|---|---|---|
| Global address | `uint8_t NRF24L01_TxAddress[5]` | Default `{0x11,0x22,0x33,0x44,0x55}`; caller may modify before send | Driver-owned global, application-writable | Main context; read by `NRF24L01_Send` | `Hardware/NRF24L01.c/.h` at verified source root | Verified fact |
| Global TX buffer | `uint8_t NRF24L01_TxPacket[NRF24L01_TX_PACKET_WIDTH]` | Four payload bytes; caller writes directly | Driver-owned global, application-writable | Main context; read by `NRF24L01_Send` | `Hardware/NRF24L01.c/.h` | Verified fact |
| Global address | `uint8_t NRF24L01_RxAddress[5]` | Default `{0x11,0x22,0x33,0x44,0x55}`; apply runtime edits with `NRF24L01_UpdateRxAddress` | Driver-owned global, application-writable | Main context | `Hardware/NRF24L01.c/.h` | Verified fact |
| Global RX buffer | `uint8_t NRF24L01_RxPacket[NRF24L01_RX_PACKET_WIDTH]` | Four received payload bytes; valid for use when receive returns 1 | Driver writes, application reads | Main context | `Hardware/NRF24L01.c/.h` | Verified fact |
| GPIO write helpers | `void NRF24L01_W_CE(uint8_t BitValue)`; `void NRF24L01_W_CSN(uint8_t BitValue)`; `void NRF24L01_W_SCK(uint8_t BitValue)`; `void NRF24L01_W_MOSI(uint8_t BitValue)` | `0` drives low, `1` drives high; other values are not validated before cast to `BitAction` | Physical pins | Synchronous caller context; called by driver functions | `Hardware/NRF24L01.c` | Verified fact |
| GPIO read helper | `uint8_t NRF24L01_R_MISO(void)` | Returns STM32 pin read as 0 or 1 | Physical MISO pin | Called inside each bit exchange | `Hardware/NRF24L01.c` | Verified fact |
| Port initializer | `void NRF24L01_GPIO_Init(void)` | Configures PA0-PA3 outputs and PA4 pull-up input; sets CE=0, CSN=1, SCK=0, MOSI=0 | GPIOA configuration | Called by `NRF24L01_Init`; synchronous | `Hardware/NRF24L01.c` | Verified fact |
| Byte exchange | `uint8_t NRF24L01_SPI_SwapByte(uint8_t Byte)` | Exchanges exactly 8 bits, MSB first, mode 0; returns received byte | Local byte and GPIO bus | Blocking main context; no timeout/locking | `Hardware/NRF24L01.c` | Verified fact |
| Register API | `uint8_t NRF24L01_ReadReg(uint8_t RegAddress)` | Reads one register byte | Caller receives byte | Synchronous; CSN low for command+data | `Hardware/NRF24L01.c/.h` | Verified fact |
| Register API | `void NRF24L01_ReadRegs(uint8_t RegAddress, uint8_t *DataArray, uint8_t Count)` | Reads `Count` bytes into caller buffer; comment says 0-5; no validation | Caller buffer | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Register API | `void NRF24L01_WriteReg(uint8_t RegAddress, uint8_t Data)` | Writes one register byte; no status returned | Radio register | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Register API | `void NRF24L01_WriteRegs(uint8_t RegAddress, uint8_t *DataArray, uint8_t Count)` | Writes `Count` bytes; no bounds/null validation | Caller buffer read only by behavior, but pointer is not `const` | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Payload API | `void NRF24L01_ReadRxPayload(uint8_t *DataArray, uint8_t Count)` | Reads `Count` bytes, source comment range 0-32 | Caller buffer | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Payload API | `void NRF24L01_WriteTxPayload(uint8_t *DataArray, uint8_t Count)` | Writes `Count` bytes; function comment incorrectly says 0-5 | Caller buffer read only by behavior | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| FIFO/status API | `void NRF24L01_FlushTx(void)`; `void NRF24L01_FlushRx(void)`; `uint8_t NRF24L01_ReadStatus(void)` | Send FLUSH commands; NOP returns STATUS | Radio FIFO/status | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Mode API | `void NRF24L01_PowerDown(void)`; `void NRF24L01_StandbyI(void)`; `void NRF24L01_Rx(void)`; `void NRF24L01_Tx(void)` | CE and CONFIG read-modify-write; return early if CONFIG reads `0xFF`; no error result | Radio CONFIG and CE | Synchronous, blocking | `Hardware/NRF24L01.c/.h` | Verified fact |
| Initialization | `void NRF24L01_Init(void)` | Initializes pins/registers/FIFOs/status and enters RX; no success/failure result or readback verification | Entire driver/radio state | Called once by `main`, and again on send/receive errors | `Hardware/NRF24L01.c/.h`; `User/main.c` | Verified fact |
| Send API | `uint8_t NRF24L01_Send(void)` | `1` success; `2` maximum retries; `3` invalid simultaneous MAX_RT+TX_DS; `4` poll-count timeout | Uses global address/TX buffer; temporarily replaces RX pipe-0 address | Main context; blocking until status or 10000 polls | `Hardware/NRF24L01.c/.h` | Verified fact |
| Receive API | `uint8_t NRF24L01_Receive(void)` | `0` no packet; `1` packet copied; `2` invalid status; `3` still powered down | Updates global RX buffer only on return 1 | Polled from each main-loop iteration | `Hardware/NRF24L01.c/.h`; `User/main.c` | Verified fact |
| Address update API | `void NRF24L01_UpdateRxAddress(void)` | Writes current five-byte global RX address to pipe 0; no status | Global RX address and radio RX_ADDR_P0 | Synchronous caller context | `Hardware/NRF24L01.c/.h` | Verified fact |
| ISR/task/DMA | Not identified | No NRF IRQ handler, task, callback, DMA path, or volatile feature flag | Not applicable | Single foreground loop | `Hardware/NRF24L01.c`; `User/stm32f10x_it.c`; `User/main.c` | Verified fact |

## 5. Behavior and Portability Classification

| Source unit | Exact source role and behavior | Dependencies and constraints | Portability classification | Reason and evidence |
|---|---|---|---|---|
| Command/register constants | Encodes NRF opcodes and register addresses | Assumes the selected radio implements this command/register map | Portable | `Hardware/NRF24L01_Define.h`; Verified fact |
| Four address/payload arrays | Holds five-byte TX/RX addresses and four-byte packets | Mutable globals; no length metadata exposed; not thread-safe | Portable | Data representation is MCU-independent; `Hardware/NRF24L01.c`; Verified fact |
| GPIO helpers and `NRF24L01_GPIO_Init` | Own CE/CSN/SCK/MOSI/MISO pins and default levels | STM32 GPIOA, SPL RCC/GPIO APIs, fixed PA0-PA4 | Port required | Replace with target port functions and human-selected resources; Verified fact |
| `NRF24L01_SPI_SwapByte` | Mode-0, MSB-first software SPI | GPIO access timing depends on CPU/compiler/library calls; no explicit delay, timeout, or critical section | Port required | Semantics are portable, implementation is STM32-bound; Verified fact |
| Register/payload/FIFO commands | Hold CSN low, transmit opcode, exchange data, then release CSN | Depend only on byte exchange and CSN helpers | Portable | Retain behind a port transfer interface after pointer/count validation is designed; Engineering inference |
| Power/mode functions | Read-modify-write CONFIG and drive CE | Treat CONFIG `0xFF` as error but cannot report it | Portable | Protocol behavior is portable; error API should be redesigned; Engineering inference |
| `NRF24L01_Init` | Writes fixed configuration, addresses, FIFO flushes, clears status, enters RX | No register readback, identity probe, or state-transition delay; rewrites GPIO configuration every recovery | Redesign required | Literal translation would preserve silent failures and target resource side effects; source lines 514-545; Engineering inference |
| `NRF24L01_Send` status machine | Loads address/payload, enters TX, polls STATUS, maps flags, clears/flushes, restores RX address/mode | `Timeout=10000` is CPU-speed-dependent; function blocks; reinitializes on 2/3/4 | Redesign required | Replace poll count with an elapsed-time deadline while preserving public status meanings or explicitly versioning the API; Verified fact plus Unverified recommendation |
| `NRF24L01_Receive` polling | Reads STATUS and CONFIG on every call; reads one four-byte payload; clears RX_DR and flushes entire RX FIFO | Can discard queued packets by flushing after one read; SPI errors are inferred from register values | Redesign required | Decide whether exact FIFO-discard behavior is required or all queued payloads should be drained; Verified fact plus Unverified recommendation |
| `main()` integration | Key-triggered TX and continuous RX polling; OLED counters/indicators | Key, OLED, and `Delay_ms(100)` are demo application concerns | Portable | Preserve call ordering, not demo UI dependencies; Verified fact |
| Concurrency model | Entire driver runs in main context with no locking | A future ISR/RTOS port would race on globals, CSN, and shared SPI | Redesign required | Target must keep single-owner calls or add bus/buffer synchronization; Engineering inference |
| Error recovery | Calls `NRF24L01_Init()` after send timeout/MAX_RT/invalid status or receive invalid/power-down status | Reinitialization erases FIFO/state and repeats GPIO configuration; no recovery result | Redesign required | Define bounded recovery, diagnostics, retry budget, and fault escalation; Verified fact plus Unverified recommendation |
| Shutdown | `NRF24L01_PowerDown()` clears PWR_UP; no application shutdown path calls it | No target low-power integration | Portable | Protocol operation is portable, system integration is unresolved; Verified fact |

Source control flow:

1. `main()` calls OLED, key, then `NRF24L01_Init()`.
2. Initialization establishes GPIO default levels, writes fixed NRF configuration, flushes both FIFOs, clears STATUS bits with `0x70`, and calls `NRF24L01_Rx()`.
3. On a key event, the application increments four payload bytes and calls `NRF24L01_Send()`.
4. Send writes TX_ADDR and temporarily writes RX_ADDR_P0 to the TX address for automatic acknowledgment, writes four payload bytes, enters TX, and polls STATUS.
5. Send returns 1/2/3/4, clears TX flags, flushes TX FIFO, restores the configured RX address, and enters RX.
6. Every foreground-loop iteration calls `NRF24L01_Receive()`. A set RX_DR flag causes one four-byte read, RX_DR clear, and complete RX FIFO flush.

## 6. Configuration Parameters

| Exact identifier | Default/value | Units and range | Owner/source | Behavioral effect | Evidence | Classification |
|---|---|---|---|---|---|---|
| `NRF24L01_TxAddress` | `{0x11,0x22,0x33,0x44,0x55}` | 5 bytes | `Hardware/NRF24L01.c` | TX destination and pipe-0 ACK address during send | Verified source path | Verified fact |
| `NRF24L01_RxAddress` | `{0x11,0x22,0x33,0x44,0x55}` | 5 bytes | `Hardware/NRF24L01.c` | RX pipe-0 address outside send | Verified source path | Verified fact |
| `NRF24L01_TX_PACKET_WIDTH` | `4` | bytes; source comment range 1-32 | `Hardware/NRF24L01.c` | Fixed transmitted payload length | Verified source path | Verified fact |
| `NRF24L01_RX_PACKET_WIDTH` | `4` | bytes; source comment range 1-32 | `Hardware/NRF24L01.c` | Fixed pipe-0 receive width and read length | Verified source path | Verified fact |
| `NRF24L01_CONFIG` initialization | `0x08` | 8-bit register | `NRF24L01_Init` | IRQ masks clear, CRC enabled with one-byte CRC, PWR_UP=0, PRIM_RX=0 per source comment | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_EN_AA` initialization | `0x3F` | 8-bit register | `NRF24L01_Init` | Enables auto acknowledgment on pipes 0-5 | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_EN_RXADDR` initialization | `0x01` | 8-bit register | `NRF24L01_Init` | Enables receive pipe 0 only | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_SETUP_AW` initialization | `0x03` | 8-bit register | `NRF24L01_Init` | Selects five-byte addresses | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_SETUP_RETR` initialization | `0x03` | 8-bit register | `NRF24L01_Init` | Source comment: 250 us retry interval, 3 retries | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_RF_CH` initialization | `0x02` | channel register | `NRF24L01_Init` | Source comment: 2402 MHz radio channel | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_RF_SETUP` initialization | `0x0E` | 8-bit register | `NRF24L01_Init` | Source comment: 2 Mbps air data rate, 0 dBm transmit power | `Hardware/NRF24L01.c` | Verified fact |
| `NRF24L01_RX_PW_P0` | `NRF24L01_RX_PACKET_WIDTH` = `4` | bytes | `NRF24L01_Init` | Static pipe-0 payload width | `Hardware/NRF24L01.c` | Verified fact |
| STATUS initialization clear | `0x70` | bit mask | `NRF24L01_Init` | Clears MAX_RT, TX_DS, and RX_DR by writing ones | `Hardware/NRF24L01.c` | Verified fact |
| Send completion masks | `0x30`, `0x10`, `0x20` | bit masks | `NRF24L01_Send` | Invalid simultaneous flags, MAX_RT, and TX_DS respectively | `Hardware/NRF24L01.c` | Verified fact |
| Receive-ready mask | `0x40` | bit mask | `NRF24L01_Receive` | RX_DR indicates a received payload | `Hardware/NRF24L01.c` | Verified fact |
| Power-up mask | `0x02` | CONFIG bit mask | Mode and receive functions | PWR_UP test/set/clear | `Hardware/NRF24L01.c` | Verified fact |
| Primary-RX mask | `0x01` | CONFIG bit mask | RX/TX functions | Selects RX when set and TX when clear | `Hardware/NRF24L01.c` | Verified fact |
| `Timeout` | `10000` | status-register poll iterations; elapsed time Not identified | Local in `NRF24L01_Send` | Returns send status 4 and reinitializes when decremented to zero | `Hardware/NRF24L01.c` | Verified fact |
| SPI mode | mode 0 | CPOL=0, CPHA=0 | `NRF24L01_SPI_SwapByte` and GPIO defaults | SCK idle low; MISO sampled after rising edge | `Hardware/NRF24L01.c` | Verified fact |
| SPI bit order/word length | MSB first, 8 bits | 8 cycles per byte | `NRF24L01_SPI_SwapByte` | Full-duplex byte exchange | `Hardware/NRF24L01.c` | Verified fact |
| Used command opcodes | `R_REGISTER=0x00`, `W_REGISTER=0x20`, `R_RX_PAYLOAD=0x61`, `W_TX_PAYLOAD=0xA0`, `FLUSH_TX=0xE1`, `FLUSH_RX=0xE2`, `NOP=0xFF` | 8-bit opcodes | `Hardware/NRF24L01_Define.h` | Implements register, payload, FIFO, and status operations | Verified source path | Verified fact |
| Used register addresses | `CONFIG=0x00`, `EN_AA=0x01`, `EN_RXADDR=0x02`, `SETUP_AW=0x03`, `SETUP_RETR=0x04`, `RF_CH=0x05`, `RF_SETUP=0x06`, `STATUS=0x07`, `RX_ADDR_P0=0x0A`, `TX_ADDR=0x10`, `RX_PW_P0=0x11` | 5-bit register addresses | `Hardware/NRF24L01_Define.h` | Registers accessed by this implementation | Verified source path | Verified fact |
| Remaining defined commands/registers | Exact values retained in `Hardware/NRF24L01_Define.h` | Not used by current execution path | Source header | Available for future features but not part of observed runtime behavior | Verified source path | Verified fact |
| Demo TX data | `00 01 02 03`, incremented before each key-triggered send | 4 bytes, wraps as `uint8_t` | `User/main.c` | Observable example payload | Verified source path | Verified fact |
| Demo indication delay | `Delay_ms(100)` | milliseconds according to source API | `User/main.c`, `System/Delay.c` | OLED indicator only; does not control NRF timing | Verified source path | Verified fact |

## 7. MSPM0G3507 Integration Blueprint

All target choices below are proposals because no MSPM0G3507 target project was supplied. The live SDK proves API availability, not that a pin, peripheral instance, clock, or generated identifier is available in the eventual project.

### Suggested Target-Compatible Layering

| Suggested layer/path | Responsibility | Source units mapped here | Classification | Confidence |
|---|---|---|---|---|
| `BSP/Drivers/NRF24L01/nrf24l01.h/.c` | Radio commands, configuration, mode transitions, send/receive state, explicit status codes | `NRF24L01_ReadReg` through `NRF24L01_UpdateRxAddress`, NRF constants | Unverified recommendation | High |
| `BSP/Port/MSPM0/bsp_port_nrf24l01.h/.c` | CE/CSN GPIO, byte transfer, optional delay/deadline hook, bus ownership | GPIO helpers, `NRF24L01_GPIO_Init`, `NRF24L01_SPI_SwapByte` | Unverified recommendation | High |
| `BSP/Portable/NRF24L01Service/` | Optional application policy, explicit buffers/addresses, retries, diagnostics, queue handling | Global buffers and `main.c` policy | Unverified recommendation | Medium |
| Existing target system tick/time service | Monotonic deadline for send/SPI waits | Replaces `Timeout=10000` loop-count semantics | Unverified recommendation | Medium |

Recommended initial migration sequence: first reproduce behavior using GPIO software SPI and the same register configuration; measure the bus and radio state transitions; then evaluate hardware SPI as a separate change. This separates protocol-port correctness from peripheral-configuration risk.

### STM32-to-DriverLib Mapping

| Source operation | Required semantics | MSPM0 proposal | Exact SDK evidence path/identifier | Classification | Confidence |
|---|---|---|---|---|---|
| `RCC_APB2PeriphClockCmd(...GPIOA..., ENABLE)` | GPIO hardware initialized before access | Let human-applied SysConfig generate target initialization; direct low-level ownership depends on target architecture | `ti/driverlib/dl_gpio.h`; GPIO configuration APIs exist, but target-generated init identifier is Not identified | Unverified recommendation | Medium |
| `GPIO_Init(...GPIO_Mode_Out_PP...)` | Digital push-pull outputs for CE/CSN/SCK/MOSI | Configure digital outputs and enable their output drivers | `ti/driverlib/dl_gpio.h`: `DL_GPIO_initDigitalOutputFeatures`, `DL_GPIO_enableOutput` | Unverified recommendation | High |
| `GPIO_Init(...GPIO_Mode_IPU...)` | Digital MISO input with pull-up | Configure digital input with pull-up | `ti/driverlib/dl_gpio.h`: `DL_GPIO_initDigitalInputFeatures` | Unverified recommendation | High |
| `GPIO_WriteBit(..., Bit_SET)` | Atomically drive one selected pin high | `DL_GPIO_setPins(port, pinMask)` | `ti/driverlib/dl_gpio.h`: `DL_GPIO_setPins` | Unverified recommendation | High |
| `GPIO_WriteBit(..., Bit_RESET)` | Atomically drive one selected pin low | `DL_GPIO_clearPins(port, pinMask)` | `ti/driverlib/dl_gpio.h`: `DL_GPIO_clearPins` | Unverified recommendation | High |
| `GPIO_ReadInputDataBit` | Return selected input level | Test `DL_GPIO_readPins(port, pinMask) != 0U` | `ti/driverlib/dl_gpio.h`: `DL_GPIO_readPins` | Unverified recommendation | High |
| `NRF24L01_SPI_SwapByte` software bus | 8-bit mode-0 MSB-first full-duplex exchange | Keep software bit-bang using the verified GPIO APIs for first-port parity | `ti/driverlib/dl_gpio.h`: `DL_GPIO_setPins`, `DL_GPIO_clearPins`, `DL_GPIO_readPins` | Unverified recommendation | High |
| Optional hardware-SPI replacement | Controller, Motorola 4-wire mode 0, no parity, 8-bit, MSB first | Configure a free SPI instance and wrap full-duplex byte transfer with bounded FIFO/busy waits | `ti/driverlib/dl_spi.h`: `DL_SPI_init`, `DL_SPI_setClockConfig`, `DL_SPI_enable`, `DL_SPI_MODE_CONTROLLER`, `DL_SPI_FRAME_FORMAT_MOTO4_POL0_PHA0`, `DL_SPI_PARITY_NONE`, `DL_SPI_DATA_SIZE_8`, `DL_SPI_BIT_ORDER_MSB_FIRST` | Unverified recommendation | Medium |
| Optional bounded hardware-SPI exchange | Do not hang forever if FIFO/peripheral state is wrong | Poll nonblocking checks and `DL_SPI_isBusy` against a real time deadline | `ti/driverlib/dl_spi.h`: `DL_SPI_transmitDataCheck8`, `DL_SPI_receiveDataCheck8`, `DL_SPI_isBusy` | Unverified recommendation | Medium |
| Avoid literal blocking target mapping | Source byte exchange terminates deterministically because it toggles GPIO directly; target hardware can fault | Do not use indefinite waits without a system-level deadline | `ti/driverlib/dl_spi.h`: docs for `DL_SPI_transmitDataBlocking8` and `DL_SPI_receiveDataBlocking8` explicitly say they wait indefinitely; `ti/driverlib/dl_spi.c` implements unbounded loops | Unverified recommendation | High |
| Target capability | MSPM0G3507 family exposes GPIOA/GPIOB and SPI0/SPI1 register bases | Treat them only as device capability, not allocation | `ti/devices/msp/m0p/mspm0g350x.h`: `GPIOA_BASE`, `GPIOB_BASE`, `SPI0_BASE`, `SPI1_BASE` | Verified fact | High |

### Target Resource and Conflict Check

| Target resource or requirement | Existing owner/configuration | Proposed use | Conflict/status | Evidence and required decision |
|---|---|---|---|---|
| Five free GPIO-capable pins | Not identified | CE, CSN, SCK, MOSI, MISO for software-SPI baseline | Unresolved | Supply target project and board/package pinout; confirm no ownership conflicts |
| Optional SPI instance | Not identified | SCK/MOSI/MISO hardware transfer | Unresolved | SDK device header proves SPI0/SPI1 capability only; choose after target inspection |
| CE GPIO | Not identified | Software-controlled radio mode pin | Unresolved | Must remain independently controllable even with hardware SPI |
| CSN GPIO/chip select | Not identified | Preserve whole-command transaction boundaries | Unresolved | Decide software GPIO CSN versus selected SPI chip-select route |
| Monotonic timebase | Not identified | Send and hardware-SPI deadlines | Unresolved | Reuse existing target base tick if present; do not allocate blindly |
| NRF IRQ | Not identified | None for parity baseline | Available | Source explicitly polls; future IRQ design is separate |
| DMA | Not identified | None for parity baseline | Available | Source uses no DMA; four-byte payload does not require it |
| Clock tree/SPI clock | Not identified | GPIO execution timing or SPI serial clock | Unresolved | Confirm target MCLK/BUSCLK and radio timing limit before selection |
| RAM | Not identified | Minimum 18 bytes static feature data plus stack/context | Unresolved | Confirm map after target link |
| Power rail and decoupling | Not identified | Supply external radio module | Unresolved | Requires target schematic and module documentation |

### Manual SysConfig Request

These are human-applied requests only. Do not edit `.syscfg`, `ti_msp_dl_config.h`, `ti_msp_dl_config.c`, or run a generator as part of extraction.

| Human SysConfig action | Required setting/behavior | Evidence basis | Unresolved choice or conflict |
|---|---|---|---|
| Select target device/board | MSPM0G3507 exact package/board | User target MCU requirement | Board/package and target project Not identified |
| Add CE GPIO output | Digital output, default low | Source PA0/CE behavior | Pin, port, generated name, drive strength unresolved |
| Add CSN GPIO output | Digital output, default high | Source PA1/CSN behavior | Pin, port, generated name unresolved |
| Software-SPI baseline: add SCK GPIO output | Digital output, default low | Source mode-0 software clock | Pin/port/generated name and measured rate unresolved |
| Software-SPI baseline: add MOSI GPIO output | Digital output, default low | Source software MOSI | Pin/port/generated name unresolved |
| Software-SPI baseline: add MISO GPIO input | Digital input with pull-up | Source `GPIO_Mode_IPU` | Pin/port/generated name and whether external pull-up is required unresolved |
| Hardware-SPI alternative only | Controller; Motorola 4-wire; polarity 0, phase 0; 8-bit; MSB first; no parity | Source `NRF24L01_SPI_SwapByte`; verified SDK enums | SPI instance, clock source/divider, SCK/MOSI/MISO routes, CS handling unresolved |
| Do not enable NRF IRQ for parity baseline | Polling behavior | Source explicitly says IRQ is not used | Future interrupt architecture is a separate design decision |
| Do not allocate DMA for parity baseline | CPU-polled short transfers | No source DMA path | None identified |
| Preserve generated-file ownership | Human reviews generated init and exports stable port macros/interfaces | Skill read-only boundary | Target naming conventions Not identified |

### Initialization and Call Order

| Order | Exact call or integration action | Preconditions | Execution context | Failure/status handling | Classification |
|---|---|---|---|---|---|
| 1 | Human applies and reviews SysConfig choices | Target project, package, pins, clock, and ownership selected | Configuration time | Resolve all resource conflicts before code migration | Unverified recommendation |
| 2 | Call target-generated system initialization (exact identifier Not identified) | Generated files created by human workflow | Startup/main | Follow target project error policy | Unverified recommendation |
| 3 | Initialize NRF port and set CE=0, CSN=1, SCK=0, MOSI=0 | GPIO/peripheral clocks ready | Main/startup | Return explicit port status on configuration failure | Unverified recommendation |
| 4 | Initialize radio protocol using source-equivalent register values | Port transfer available; module powered | Main/startup | Read back critical registers and return explicit init result | Unverified recommendation |
| 5 | Enter RX mode only after required module timing is satisfied | Timing requirements confirmed from module documentation | Main | Timeout and fault diagnostic if state cannot be confirmed | Unverified recommendation |
| 6 | Send with explicit address/buffer/length or compatibility globals | Initialized, serialized bus owner | Main/task | Preserve source 1/2/3/4 meaning only if compatibility API is retained; otherwise use typed status mapping | Unverified recommendation |
| 7 | Poll receive in main loop for parity baseline | RX state active | Main | Return 0/1/2/3 compatibility statuses; accept payload only on success | Unverified recommendation |
| 8 | On fault, perform bounded recovery and report outcome | Recovery budget and diagnostics defined | Main/task | Avoid unbounded reset loops; escalate persistent hardware absence | Unverified recommendation |

No target code snippet is included because target resource names and project architecture are not identified. Target compilation was not performed.

## 8. Testing and Verification

| Verification level | Scenario and expected behavior | Method and exact inputs | Evidence/result | Status |
|---|---|---|---|---|
| Source behavior | Initialization writes exact register sequence and ends in RX | Static trace of `NRF24L01_Init()` with values `08,3F,01,03,03,02,0E`, width 4, address `11 22 33 44 55`, FIFO flushes, STATUS `70` | Source paths and identifiers recorded above; no execution log | Verified |
| Source behavior | Key-triggered TX increments `00 01 02 03` to `01 02 03 04` before first send | Static trace of `User/main.c` | Source inspection only | Verified |
| Source behavior | Send status mapping and recovery | Inject conceptual STATUS values: `0x20` => 1; `0x10` => 2+reinit; `0x30` => 3+reinit; no completion for 10000 polls => 4+reinit | Source branch trace; no runtime injection | Verified |
| Source behavior | Receive mapping | CONFIG PWR_UP clear => 3+reinit; STATUS `0x30` => 2+reinit; RX_DR `0x40` => 1 and four-byte read; otherwise 0 | Source branch trace | Verified |
| Host/unit | Verify command byte sequences, CSN boundaries, buffer widths, address switching, status mapping, and recovery calls with a mock port | Build portable driver on host; feed deterministic SPI-return scripts for normal, absent-bus (`0xFF`), MAX_RT, timeout, and queued-RX cases | Not run | Not run |
| Host/unit | Boundary pointer/count validation | Test null buffer; 0, 1, 4, 5, 32, and 33 byte counts against redesigned APIs | Not run; source lacks validation | Not run |
| MSPM0 compile | GPIO software-SPI baseline | Compile within the supplied target project using its compiler/project settings and human-generated configuration | No target project supplied | Not run |
| MSPM0 compile | Optional hardware-SPI port | Compile port wrapper using verified SDK identifiers and selected generated symbols | No target project supplied | Not run |
| Bench | Verify SPI mode, rate, and transaction boundaries | Logic analyzer on CSN/SCK/MOSI/MISO; send the `R_REGISTER` opcode combined with `CONFIG`, then NOP read and payload write/read; confirm SCK idle low and sample behavior | No measurement | Not run |
| Bench | Verify CE and radio state timing | Oscilloscope/logic analyzer on CE/CSN/SCK; compare measured delays with selected module documentation | Module documentation and measurement absent | Not run |
| Bench | Power integrity | Measure radio supply at module pins during repeated 0 dBm TX; define acceptable droop from module specification | No schematic/specification/measurement | Not run |
| Hardware | Two-node bidirectional normal case | Two identically configured nodes; send known four-byte sequences both ways; require correct payload and status 1 | No hardware test evidence | Not run |
| Hardware | Address/channel/rate mismatch | Change one node at a time; expect bounded MAX_RT/timeout and diagnostic without permanent hang | No hardware test evidence | Not run |
| Hardware | Receiver absent/powered off | Repeated send with bounded deadline; verify recovery budget and error reporting | No hardware test evidence | Not run |
| Hardware | Bus open/short or module absent | Force MISO high/low and disconnect module; expect bounded init/send failure, no infinite wait | No hardware test evidence | Not run |
| Hardware | RX burst/FIFO policy | Deliver more than one payload before polling; verify selected policy (source-compatible discard versus drain-all redesign) | Policy unresolved | Gap |
| Hardware | Concurrency | If target uses ISR/tasks/shared SPI, stress concurrent clients and verify serialized CSN/bus ownership | Target execution model absent | Gap |

## 9. Known Issues, Risks, and Gaps

| Type | Issue, risk, or gap | Evidence | Impact | Required decision/action | Classification |
|---|---|---|---|---|---|
| Source defect | `NRF24L01_WriteTxPayload` documentation says `Count` range 0-5 although payload command definitions/source comments support up to 32 | `Hardware/NRF24L01.c` function comment versus `NRF24L01_Define.h` | Misleads callers and migration API bounds | Define and enforce the actual supported payload-length contract | Verified fact |
| Source defect | GPIO-init prose says CSN, CE, MISO, SCK are outputs, but code actually makes CE, CSN, SCK, MOSI outputs and MISO input | `Hardware/NRF24L01.c` comment versus assignments | Documentation can cause incorrect wiring/porting | Follow executable code and correct target documentation | Verified fact |
| Source defect | `NRF24L01.h` uses `uint8_t` without including a type-defining header, and `NRF24L01.c` does not include `NRF24L01.h` | Exact include lists in `Hardware/NRF24L01.h`, `Hardware/NRF24L01_Define.h`, and `Hardware/NRF24L01.c` | Header compilation depends on include order; implementation declarations are not checked against the public header in that translation unit | Make the target header self-contained and include it from its implementation | Verified fact |
| Source defect | Buffer pointer APIs accept mutable pointers for write-only input and perform no null/count validation | Exact signatures and loops in `Hardware/NRF24L01.c` | Memory overrun/null dereference if misused | Use `const uint8_t *` for write sources and validate 1-32 or exact configured width | Engineering inference |
| Migration risk | `Timeout=10000` is a poll count, not a time | `NRF24L01_Send`; no timer read | Different compiler/clock/bus makes timeout duration unpredictable | Replace with monotonic elapsed-time deadline and record exact milliseconds | Verified fact |
| Migration risk | Source software-SPI rate and edge timing are unmeasured | GPIO calls with no divider/delay | Hardware SPI may be configured too fast; bit-bang target rate may differ | Capture source waveforms and verify against module documentation | Engineering inference |
| Migration risk | Mode functions contain no explicit power-up/CE settling delay | `NRF24L01_StandbyI`, `NRF24L01_Rx`, `NRF24L01_Tx` | Target may violate radio state timing even if source happened to work | Obtain exact module timing requirements and implement explicit waits | Engineering inference |
| Migration risk | Receive reads one payload then flushes the entire RX FIFO | `NRF24L01_Receive` | Queued packets can be discarded | Decide whether to preserve parity or drain all valid packets | Verified fact |
| Migration risk | Recovery calls full `NRF24L01_Init`, which also reconfigures GPIO and clears FIFOs | Send/receive error branches | Data loss, repeated faults, and interference with shared resource ownership | Split port initialization from radio reset; add bounded recovery and telemetry | Verified fact |
| Migration risk | Hardware SPI DriverLib blocking APIs wait indefinitely | Live `dl_spi.h` documentation and `dl_spi.c` loops | A literal wrapper can hang the application | Use nonblocking check APIs plus elapsed-time deadline | Verified fact |
| Migration risk | Public mutable global buffers/addresses are not thread-safe | `NRF24L01.h`; no locks/volatile | Races in RTOS/ISR/shared callers | Keep one owner or redesign APIs around caller buffers/context | Engineering inference |
| Extraction gap | No target project | User supplied no target path | Cannot confirm pins, SPI instance, generated symbols, clocks, memory, or conflicts | Supply MSPM0G3507 target root for read-only inspection | Verified fact |
| Extraction gap | No exact radio module datasheet, schematic, or pinout | No such asset found in source tree | Electrical, power, and timing requirements remain unresolved | Provide exact module documentation and target board schematic | Verified fact |
| Extraction gap | No build/test artifacts | No object/build log/test log found | Static inspection is not proof of source compilation or hardware operation | Rebuild source separately if needed and retain log; compile target only in migration workflow | Engineering inference |
| Unmeasured claim | 2 Mbps air rate, 0 dBm power, 2402 MHz channel are configuration interpretations, not RF measurements | Source register values/comments only | Actual module behavior may differ due to clone/revision/hardware | Verify register readback and RF behavior on selected hardware | Verified fact |
| Unmeasured claim | Supply voltage, current, range, reliability, and packet-loss performance | Not identified | Cannot approve target hardware or acceptance limits | Define from exact module documentation and bench measurements | Unverified recommendation |

## 10. Appendix and Readiness Checklist

The complete relevant source is referenced by verified absolute paths rather than reproduced. This preserves the original encoding/comments and avoids duplicating vendor and author material. No binary firmware blob, radio calibration asset, generated configuration, ISR payload, or DMA descriptor is used by this feature.

| Appendix item | Exact identifier/scope | Source-relative path | Verified absolute path | Inclusion/reference status | Notes |
|---|---|---|---|---|---|
| Driver implementation | Lines/functions from `NRF24L01_W_CE` through `NRF24L01_UpdateRxAddress` | `Hardware/NRF24L01.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.c` | Referenced | Verified fact; complete implementation |
| Driver interface | Four extern arrays and public declarations | `Hardware/NRF24L01.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01.h` | Referenced | Verified fact |
| Command/register map | All macros in file | `Hardware/NRF24L01_Define.h` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Hardware\NRF24L01_Define.h` | Referenced | Verified fact; includes unused advanced commands |
| Application example | `main()` initialization, send trigger, receive polling | `User/main.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\main.c` | Referenced | Verified fact |
| Interrupt-path evidence | Template exception handlers; no active peripheral ISR | `User/stm32f10x_it.c` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\User\stm32f10x_it.c` | Referenced | Verified fact |
| Build identity | `Target 1` device/toolchain/include/file groups | `Project.uvprojx` | `D:\desktop\百度网盘\NRF24L01无线通信模块\01-程序源码\NRF24L01-V1.0\01-NRF24L01两个模块互相通信\Project.uvprojx` | Referenced | Verified fact |
| STM32 port dependencies | GPIO/RCC APIs and system clock/startup evidence | `Library/*`, `Start/*`, `User/stm32f10x_conf.h` | See manifest verified absolute paths | Referenced | Verified fact; not target-portable |
| MSPM0 GPIO evidence | GPIO setup/read/set/clear/output APIs | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h` | Referenced | Verified fact; SDK read-only |
| MSPM0 SPI evidence | SPI config/enums/FIFO/busy/nonblocking/blocking APIs | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_spi.h`; `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_spi.c` | Referenced | Verified fact; SDK read-only |
| MSPM0 device capability | GPIOA/GPIOB/SPI0/SPI1 base definitions | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\devices\msp\m0p\mspm0g350x.h` | Referenced | Verified fact; allocation remains unresolved |
| Radio specification/module schematic | Electrical and timing evidence | Not identified | Not identified | Missing | Extraction gap |

### Readiness Checklist

- [x] Source identity and conflicts are verified and recorded.
- [ ] Every required source asset is loaded, readable, and present in the manifest. The exact radio product specification/module schematic is missing.
- [x] Entry points, interfaces, callbacks, ISRs, tasks, state, and execution paths are traced.
- [ ] Hardware, electrical, clock, interrupt, DMA, memory, and timing requirements are captured. Electrical and radio timing limits remain unresolved.
- [x] Proposed DriverLib mappings have exact evidence from the live MSPM0 SDK root.
- [ ] Target resources and choices are confirmed, or each unresolved item is explicitly recorded. They are recorded but cannot be confirmed without a target project.
- [x] A human-applied Manual SysConfig Request is complete, and generated files remain untouched.
- [x] Source defects, migration risks, gaps, and unmeasured claims are separated and labeled.
- [x] Source, host/unit, MSPM0 compile, bench, and hardware tests are specified with honest status.
- [x] Every claim uses `Verified fact`, `Engineering inference`, or `Unverified recommendation` as appropriate.
- [x] Every target snippet is labeled `Uncompiled target snippet` unless actual compilation evidence is included. No target snippet is included.

Migration readiness remains **Not ready** because no MSPM0G3507 target project was supplied, target resources and generated identifiers cannot be confirmed, the exact radio module electrical/timing documentation is absent, and target compilation/bench/hardware validation have not been performed.
