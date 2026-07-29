# Feature Extraction: High-Power MOSFET Driver Module - STM32 to MSPM0G3507

- Extraction date: 2026-07-23
- Source project: `PhotoSensor.uvprojx`, target `Liquid`, output `PHOTO` (MOSFET module test example)
- Verified source root: `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project`
- Source MCU/framework: STM32F103C8, STM32F10x Standard Peripheral Library V3.5.0, CMSIS Cortex-M3, Keil MDK-ARM/Arm Compiler 5
- Target MCU: MSPM0G3507
- Target project path: Not identified
- MSPM0 SDK evidence root: `D:\ti\mspm0_sdk_2_08_00_03\source`
- Migration readiness: Not ready

## 1. Feature Overview and Source Identity

The source is a blocking demonstration that initializes STM32 pin PC13 as a push-pull output, drives it high for a nominal 5 seconds, drives it low for a nominal 5 seconds, and repeats forever. The source comments interpret high as “closed/on” and low as “off.” The external module manual states that its `IO/PWM` input accepts 3 V, 3.3 V, or 5 V logic and PWM up to 100 kHz, but the source example implements only slow GPIO on/off control; it does not implement hardware PWM, duty-cycle control, current sensing, fault feedback, or closed-loop control.

The project naming (`PhotoSensor`, `Liquid`, and `PHOTO`) does not identify the MOSFET feature. Feature identity is established by the execution path in `src\main.c` and the module user manual. Existing build artifacts show a successful STM32 rebuild, but no build was run during this extraction.

| Claim | Evidence file | Exact identifier/value | Classification |
|---|---|---|---|
| The feature periodically controls one digital output. | `src\main.c`; absolute: `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\main.c` | `main()` calls `GPIO_Configuration()` once and then calls `IO_control()` forever. | Verified fact |
| The source control pin is PC13 and the source policy is active-high. | `src\main.c`; absolute: `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\main.c` | `GPIO_Pin_13`; `GPIO_SetBits(GPIOC, GPIO_Pin_13) /* 闭合 */`; `GPIO_ResetBits(GPIOC, GPIO_Pin_13) /* 关闭 */` | Verified fact |
| The source alternates nominal 5 s on and 5 s off intervals. | `src\main.c`; same verified absolute path | Two calls to `delay_ms(5000)` in `IO_control()` | Verified fact |
| The source MCU selection is STM32F103C8 with the Standard Peripheral Library. | `MDK-ARM\PhotoSensor.uvprojx`; absolute: `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\PhotoSensor.uvprojx` | `<Device>STM32F103C8</Device>`; `STM32F10X_MD,USE_STDPERIPH_DRIVER`; `Keil.STM32F1xx_DFP.2.4.1` | Verified fact |
| The selected source compiler is Arm Compiler 5. | `MDK-ARM\PhotoSensor.uvprojx`; `MDK-ARM\Obj\PHOTO.build_log.htm` | `V5.06 update 7 (build 960)`; rebuild output `0 Error(s), 0 Warning(s)` | Verified fact |
| The project has a device/startup mismatch. | `MDK-ARM\PhotoSensor.uvprojx`; external startup path listed in section 3 | MCU and define are `STM32F103C8` / `STM32F10X_MD`, but the included startup is `startup_stm32f10x_hd.s` for high-density devices. | Verified fact |
| The project metadata and firmware clock configuration conflict. | `MDK-ARM\PhotoSensor.uvprojx`; `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c` | Project CPU metadata says `CLOCK(12000000)`; firmware defines `SYSCLK_FREQ_72MHz 72000000`. | Verified fact |
| `SystemInit()` is executed twice during startup. | `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s`; `src\main.c` | `Reset_Handler` calls `SystemInit`; `main()` calls `SystemInit()` again. | Verified fact |
| The external module accepts logic/PWM control and switches an external load supply. | `..\..\..\1-使用手册\大功率MOS管驱动模块_用户手册.pdf`; absolute: `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | `IO/PWM`; signal input DC 3 V, 3.3 V, 5 V or DC 0–5 V; PWM 0–100 kHz; supply DC 5–24 V | Verified fact |
| The actual module on/off polarity has not been measured. | Source comments and module manual | Source expects high = on; the manual says high/low controls on/off but does not explicitly map each level to on or off. | Engineering inference |

## 2. Hardware Requirements and Peripheral Mapping

The MCU drives only the module's low-current control input. It must not source the external load current. Connect the MSPM0 ground to the module `GND` signal terminal, connect the external supply only to `DC+`/`DC-`, and connect the load only to `OUT+`/`OUT-`, following the board labels and polarity. The manual does not provide a schematic, input current, isolation rating, MOSFET part number, thermal derating, flyback rating, or reverse-polarity protection specification.

| Source resource | Source configuration | Required behavior | MSPM0G3507 candidate | Classification | Resource status |
|---|---|---|---|---|---|
| PC13 / GPIOC pin 13 | `GPIO_Pin_13`, `GPIO_Mode_Out_PP`, `GPIO_Speed_50MHz`; `src\main.c` | One non-inverted 3.3 V digital output; initial low; later high/low control | One target GPIO output selected in the target project; exact port, pin, PINCM index, and generated names are Not identified. | Unverified recommendation | Unresolved |
| GPIOC peripheral clock | `RCC_APB2Periph_GPIOC`; `src\main.c` | GPIO peripheral and IOMUX must be initialized before control | Human-applied SysConfig GPIO initialization; exact instance and generated initialization name are Not identified. | Unverified recommendation | Unresolved |
| PB6 / GPIOB pin 6 | Whole GPIOB reset by `GPIO_DeInit(GPIOB)`, then `GPIO_Pin_6` configured `GPIO_Mode_IN_FLOATING`; never read | No feature behavior depends on PB6; do not migrate this side effect without a new requirement. | None for source feature parity | Engineering inference | Available |
| Module `IO/PWM` and `GND` | Manual: DC 3 V/3.3 V/5 V input or DC 0–5 V high/low; PWM 0–100 kHz | Common signal reference and logic level accepted by the module; secure both signal wires | Target GPIO output plus MSPM0 ground; exact pin is Not identified. | Verified fact | Unresolved |
| Module `DC+` / `DC-` | Manual: supply DC 5–24 V | External load supply with correct polarity; never power the load from an MSPM0 GPIO | External supply sized for the load; exact supply and protection are Not identified. | Verified fact | Unresolved |
| Module `OUT+` / `OUT-` | Manual: one output, “4 A以内” | Connect a compatible DC load; validate current, voltage drop, transients, and temperature | External load and protection network; Not identified | Verified fact | Unresolved |
| Source system clock | Firmware intends 72 MHz; project metadata says 12 MHz | Software-loop delay calibration depends on actual CPU clock and compiler output | Use target clock configuration already owned by the target project; exact frequency is Not identified. | Engineering inference | Unresolved |
| Delay/timing | Four `delay_us(250)` calls per `delay_ms` count; each microsecond loop uses `i = 6` and `__nop()` | Preserve nominal 5 s high and 5 s low only if this demonstration timing is required; exact timing needs measurement | Prefer a non-blocking target time base; a cycle delay is available but is not exact. | Unverified recommendation | Unresolved |
| Interrupts | No feature ISR; `SysTick_Handler()` is empty | None for source parity | None required for blocking parity; a timer/tick may be selected for a redesigned non-blocking implementation. | Verified fact | Available |
| DMA | No DMA path or buffer | None | None | Verified fact | Available |
| Memory | Existing full image: Code 2852 B, RO-data 336 B, RW-data 40 B, ZI-data 1632 B; `main.o` 140 B code and `delay.o` 68 B code in map | Feature logic has no global buffer or dynamic allocation | Target footprint must be measured after integration. | Verified fact | Unresolved |
| External protection | Not specified in source or manual | A fuse/current limit, suitable wiring, thermal margin, and inductive transient suppression may be required by the actual load | Select from load voltage/current and measured transients | Unverified recommendation | Unresolved |

## 3. Code, Build Inputs, and Required Assets

```text
STM32\
+-- Project\
|   +-- src\
|   |   +-- main.c                    # GPIO initialization and periodic control
|   |   +-- delay.c                   # NOP-loop blocking delays
|   |   +-- delay.h                   # delay_us/delay_ms declarations
|   |   +-- stm32f10x_it.c            # fault/exception handlers; no feature ISR
|   +-- inc\
|   |   +-- stm32f10x_conf.h          # Standard Peripheral Library configuration
|   |   +-- stm32f10x_it.h            # exception declarations
|   +-- MDK-ARM\
|       +-- PhotoSensor.uvprojx        # Keil target, MCU, defines, sources
|       +-- Obj\PHOTO.build_log.htm   # existing rebuild evidence
|       +-- List\PHOTO.map            # link path, symbols, and footprint evidence
+-- Libraries\
|   +-- CMSIS\CM3\DeviceSupport\ST\STM32F10x\
|   |   +-- stm32f10x.h
|   |   +-- system_stm32f10x.c
|   |   +-- system_stm32f10x.h
|   |   +-- startup\arm\startup_stm32f10x_hd.s
|   +-- STM32F10x_StdPeriph_Driver\
|       +-- inc\stm32f10x_gpio.h
|       +-- inc\stm32f10x_rcc.h
|       +-- src\stm32f10x_gpio.c
|       +-- src\stm32f10x_rcc.c
+-- 驱动IO口PC13 .txt                  # zero-byte nominal connection note

大功率MOS管驱动模块资料_V1.0\
+-- 1-使用手册\大功率MOS管驱动模块_用户手册.pdf
```

| File role | Source-relative path | Verified absolute path | Exact identifiers or build evidence | Classification |
|---|---|---|---|---|
| Feature implementation | `src\main.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\main.c` | `GPIO_Configuration`, `IO_control`, `main`, PC13, two `delay_ms(5000)` calls | Verified fact |
| Blocking delay | `src\delay.c`; `src\delay.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.c`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.h` | `void delay_us(u16 us)`; `void delay_ms(u16 ms)` | Verified fact |
| Project/build metadata | `MDK-ARM\PhotoSensor.uvprojx` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\PhotoSensor.uvprojx` | target `Liquid`; device `STM32F103C8`; `STM32F10X_MD,USE_STDPERIPH_DRIVER`; all source file entries | Verified fact |
| Existing build evidence | `MDK-ARM\Obj\PHOTO.build_log.htm`; `MDK-ARM\List\PHOTO.map` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\Obj\PHOTO.build_log.htm`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\List\PHOTO.map` | Armcc 5.06u7; output `PHOTO`; existing rebuild `0 Error(s), 0 Warning(s)`; symbols `GPIO_Configuration`, `IO_control`, `delay_ms` | Verified fact |
| STM32 GPIO/RCC implementation | `..\Libraries\STM32F10x_StdPeriph_Driver\inc and src\stm32f10x_gpio.*`; `..\Libraries\STM32F10x_StdPeriph_Driver\inc and src\stm32f10x_rcc.*` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_gpio.h`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_rcc.h`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_rcc.c` | `GPIO_Init`, `GPIO_SetBits`, `GPIO_ResetBits`, `RCC_APB2PeriphClockCmd` | Verified fact |
| System/startup implementation | `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c`; `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | `SYSCLK_FREQ_72MHz`; startup call to `SystemInit`; high-density startup identity | Verified fact |
| Hardware manual | `..\..\..\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | 3 pages; terminals and electrical claims visually verified after rendering | Verified fact |
| Nominal wiring note | `..\驱动IO口PC13 .txt` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\驱动IO口PC13 .txt` | 0 bytes; provides no wiring evidence | Verified fact |

No `.syscfg`, `ti_msp_dl_config.h`, or `ti_msp_dl_config.c` exists in the STM32 source project. No source, SDK, generated, or configuration file was edited or regenerated during extraction.

### Required Source-Asset Loading Manifest

| Required file | Relative path | Verified absolute path | Exact purpose | Size/identifier | Load/read status | Appendix disposition |
|---|---|---|---|---|---|---|
| `main.c` | `src\main.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\main.c` | Complete feature execution path | 1855 B; SHA-256 `F5BDD35B26D73D58F4341D4AAA0C16FFEC75769AE525FBDA69F13A87E4E9155A` | Loaded and readable | Referenced by verified absolute path |
| `delay.c` | `src\delay.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.c` | Complete timing implementation | 1017 B; SHA-256 `63119062EFE9E6B39D04642A587E3C9E91BC6794C6D8D192CF98418DD0A932CC` | Loaded and readable | Referenced by verified absolute path |
| `delay.h` | `src\delay.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.h` | Exact delay declarations and `u16` dependency | 92 B; SHA-256 `901993314542BA1587D66130CD87107A015DABB1AFBFEEE611C26859C8E7283A` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_conf.h` | `inc\stm32f10x_conf.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\inc\stm32f10x_conf.h` | Standard Peripheral Library include configuration | 3259 B; V3.5.0; SHA-256 `D5F06AFEB57A339FD877EC6BD7F75BD8A940A38108CE69ED3CB591CAA4CD0620` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_it.c` / `.h` | `src\stm32f10x_it.c`; `inc\stm32f10x_it.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\stm32f10x_it.c`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\inc\stm32f10x_it.h` | Confirms no feature ISR and identifies fault behavior | 2418 B / 2086 B; SHA-256 `B5D317BF20AE111810C9D724131C4C9E945065BEE38F320E660570D358ED474D` / `D41E14C819D2DF2ADCA148E514A8D36290AFBF94AC8319AC9694DDE2A6E0F747` | Loaded and readable | Referenced by verified absolute path |
| `PhotoSensor.uvprojx` | `MDK-ARM\PhotoSensor.uvprojx` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\PhotoSensor.uvprojx` | MCU, compiler, defines, include paths, build inputs | 17804 B; SHA-256 `1893D6817BE2858DA7D5FEC0FFA887FC7883CDC43721F1F2C634D94494E5ACBF` | Loaded and readable | Referenced by verified absolute path |
| Existing build log | `MDK-ARM\Obj\PHOTO.build_log.htm` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\Obj\PHOTO.build_log.htm` | Historical/current-checkout source build evidence | 2507 B; 2026-07-23 14:01:02; SHA-256 `6FFD1F673B3E0A46CF68AFD242024A4BC5AE1830912E74A495334C31D9803E49` | Loaded and readable | Referenced by verified absolute path |
| Linker map | `MDK-ARM\List\PHOTO.map` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\List\PHOTO.map` | Function inclusion, call references, object and image footprint | 66351 B; SHA-256 `93337EF0AE57833180AE90A8ED43148754D05AEE9390469CDC60DE7815B90E6C` | Loaded and readable | Referenced by verified absolute path |
| STM32 device header | `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\stm32f10x.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\stm32f10x.h` | Device types, `u16`, HSE value, Standard Peripheral Library include switch | 633941 B; SHA-256 `4EE722D262C1E7D7505D7DC7EEB8CCAAF67158B51EE4BC177397CD64E74E1B3A` | Loaded and readable | Referenced by verified absolute path |
| STM32 system source | `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c` | Exact 72 MHz clock selection and `SystemInit` behavior | 36557 B; V3.5.0; SHA-256 `45F52950F5FC6509920FB26D1362E8457907C2D62FA455CBE3C6CE6DAA974A76` | Loaded and readable | Referenced by verified absolute path |
| STM32 startup | `..\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | Reset path, stack/heap, startup-density conflict | 15503 B; V3.5.0; SHA-256 `1AD6E0A965254D4CD1A6CC289011214C8D3F1468D77E9AD1F235D80792CDA2FC` | Loaded and readable | Referenced by verified absolute path |
| STM32 GPIO driver | `..\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_gpio.h`; `..\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_gpio.h`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c` | GPIO types, constants, and exact set/clear semantics | 20175 B / 23221 B; V3.5.0; SHA-256 `EF945FE7B2E4A8F3BF8FA22D44274085444DEC80424F91606A1467EA4E69626F` / `8255650B583B2BAB2C320E0974309A6CCF26F661E7AD1B54282C0F0E2B9A1ACF` | Loaded and readable | Referenced by verified absolute path |
| STM32 RCC driver | `..\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_rcc.h`; `..\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_rcc.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_rcc.h`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_rcc.c` | GPIO clock masks and clock-enable semantics | 30452 B / 51271 B; SHA-256 `894E140A70B0CDC94E4E96C5011DEF9DCA5A103752783C3BB7CAB538FC426F9E` / `F23BBC9B83E44E69F5DC34F072867F0087A3EB0452034AB09C363088D2354CD9` | Loaded and readable | Referenced by verified absolute path |
| Module user manual | `..\..\..\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | Terminals, supply, signal, PWM, current claims, and wiring diagram | 762438 B; 3 pages; SHA-256 `2C53DC58A40B142C8D33510FF5E09C2BB6101E9162EFA356764B92FC67C27A11` | Loaded and readable | Referenced by verified absolute path |
| Nominal PC13 note | `..\驱动IO口PC13 .txt` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\驱动IO口PC13 .txt` | Expected wiring note, but it contains no evidence | 0 B; SHA-256 `E3B0C44298FC1C149AFBF4C8996FB92427AE41E4649B934CA495991B7852B855` | Loaded and readable | Referenced by verified absolute path |

## 4. Interfaces, State, and Execution Context

| Kind | Exact source identifier/signature | Inputs/outputs and status semantics | State/buffer ownership | Execution context and callers | Evidence | Classification |
|---|---|---|---|---|---|---|
| API | `void GPIO_Configuration(void)` | No parameters, no return status; enables GPIOB/GPIOC clocks, resets GPIOB, configures PB6 and PC13, then clears PC13 | Local automatic `GPIO_InitTypeDef GPIO_InitStructure`; no persistent state | Called once by `main()` in thread context; non-blocking apart from peripheral calls | `src\main.c`; verified absolute path in section 3 | Verified fact |
| API | `void IO_control(void)` | No parameters or return status; PC13 high, nominal 5 s wait, PC13 low, nominal 5 s wait | GPIO output latch is the only persistent hardware state | Called repeatedly by `main()`; blocks thread context for nominal 10 s per call | `src\main.c` | Verified fact |
| Entry point | `int main(void)` | Does not return during normal execution; no failure/status channel | Owns top-level execution | Calls `SystemInit()`, `GPIO_Configuration()`, then infinite `while(1)` | `src\main.c`; startup and map evidence | Verified fact |
| API | `void delay_us(u16 us)` | Consumes a count; no status; `us == 0` underflows in the do/while loop | Local `u16 i`; no global state | Thread-context busy wait; called by `delay_ms()` | `src\delay.c`; `src\delay.h` | Verified fact |
| API | `void delay_ms(u16 ms)` | Repeats four 250-count microsecond waits; no status; `ms == 0` underflows | No persistent state | Thread-context busy wait; called by `IO_control()` | `src\delay.c`; `src\delay.h` | Verified fact |
| GPIO write | `void GPIO_SetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)` | Writes `GPIOx->BSRR = GPIO_Pin`; no status | Hardware output latch | Called from `IO_control()` | `..\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c` | Verified fact |
| GPIO write | `void GPIO_ResetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)` | Writes `GPIOx->BRR = GPIO_Pin`; no status | Hardware output latch | Called from initialization and `IO_control()` | Same GPIO driver path | Verified fact |
| ISR/task/callback | Not identified | No feature ISR, RTOS task, callback, DMA completion, queue, or buffer | Not identified | `SysTick_Handler()` is empty; feature runs only in `main()` | `src\stm32f10x_it.c`; full source search | Verified fact |
| Fault status | `HardFault_Handler`, `MemManage_Handler`, `BusFault_Handler`, `UsageFault_Handler` | Infinite loops; no output shutdown, report, timeout, or recovery | PC13 remains at its prior hardware state unless reset or external circuitry changes it | Exception context | `src\stm32f10x_it.c` | Verified fact |

## 5. Behavior and Portability Classification

| Source unit | Exact source role and behavior | Dependencies and constraints | Portability classification | Reason and evidence |
|---|---|---|---|---|
| `main()` control policy | Initializes once and repeats an on interval followed by an off interval | Requires an output API and a time base; exact blocking behavior is not intrinsically STM32-specific | Portable | Verified fact: sequence is explicit in `src\main.c`. |
| `GPIO_Configuration()` PC13 portion | Enables the GPIOC clock, configures PC13 push-pull at the source-library 50 MHz mode, then drives it low | STM32 RCC, GPIO register model, SPL types, and fixed PC13 binding | Port required | Verified fact: exact calls and constants are in `src\main.c` and STM32 SPL GPIO/RCC sources. |
| `GPIO_Configuration()` PB6 portion | Resets all of GPIOB and configures PB6 floating input, but no code reads PB6 | Unrelated side effect; whole-port reset can disturb other owners | Redesign required | Verified fact: PB6 has no caller/read path. Engineering inference: omit it from the migrated feature unless a separate requirement is discovered. |
| `IO_control()` GPIO writes | Sets PC13 before the first delay and clears it before the second delay | STM32 SPL APIs and assumed active-high module behavior | Port required | Verified fact: `GPIO_SetBits`/`GPIO_ResetBits` in `src\main.c`; polarity requires bench confirmation. |
| `delay_us()` / `delay_ms()` | Nested CPU busy loops based on `u16`, `__nop()`, and fixed loop counts | Actual CPU clock, compiler optimization, flash behavior, and call overhead; no calibration | Redesign required | Verified fact: implementation in `src\delay.c`. Engineering inference: it cannot guarantee exact 5 s timing or responsive concurrent work. |
| Startup clock path | Startup calls `SystemInit`; `main()` calls it again; the system source selects 72 MHz when HSE starts | STM32 CMSIS implementation and external oscillator assumptions | Port required | Verified fact: startup and system source paths in section 3. Target must use its own system initialization exactly once. |
| Fault handling | Fault handlers loop forever and do not command the load off | No safety state, watchdog policy, feedback, or fault output | Redesign required | Verified fact: `src\stm32f10x_it.c`. This is hazardous if a fault occurs while the output is high. |
| Module PWM capability | Manual permits PWM up to 100 kHz, but the source has no PWM peripheral, duty parameter, or waveform configuration | Requires new timer output, pin mux, frequency/duty policy, load suitability, and tests | Redesign required | Verified fact: capability is in the manual and implementation is absent from the source. |
| Error/recovery/shutdown | No module-present detection, overcurrent/temperature feedback, timeout, explicit shutdown API, or retry path | Hardware module exposes no feedback signal in the documented six-terminal interface | Redesign required | Verified fact: source/manual interface trace. |

Source data flow is direct: `main()` -> `IO_control()` -> PC13 output latch -> module `IO/PWM` input -> module switches the external DC path to the load. There is no data buffer, state machine object, interrupt, DMA, or feedback path. The only state transition is low -> high -> low, with blocking nominal delays between transitions.

## 6. Configuration Parameters

| Exact identifier | Default/value | Units and range | Owner/source | Behavioral effect | Evidence | Classification |
|---|---|---|---|---|---|---|
| `GPIO_Pin_13` | `((uint16_t)0x2000)` | GPIO bit mask | STM32 SPL GPIO header | Selects PC13, the module control output | `stm32f10x_gpio.h`; `src\main.c` | Verified fact |
| `GPIO_Mode_Out_PP` | `0x10` | STM32 GPIO mode encoding | STM32 SPL GPIO header | Push-pull digital output | `stm32f10x_gpio.h`; `src\main.c` | Verified fact |
| `GPIO_Speed_50MHz` | enum value `3` | STM32 output-mode encoding; not the application toggle rate | STM32 SPL GPIO header | Sets source pin output driver mode | `stm32f10x_gpio.h`; `src\main.c` | Verified fact |
| `GPIO_Pin_6` | `((uint16_t)0x0040)` | GPIO bit mask | STM32 SPL GPIO header | Selects unused PB6 side-effect configuration | `stm32f10x_gpio.h`; `src\main.c` | Verified fact |
| `GPIO_Mode_IN_FLOATING` | `0x04` | STM32 GPIO mode encoding | STM32 SPL GPIO header | Configures unused PB6 as floating input | `stm32f10x_gpio.h`; `src\main.c` | Verified fact |
| `RCC_APB2Periph_GPIOB` | `0x00000008` | APB2 enable mask | STM32 SPL RCC header | Enables GPIOB clock | `stm32f10x_rcc.h`; `src\main.c` | Verified fact |
| `RCC_APB2Periph_GPIOC` | `0x00000010` | APB2 enable mask | STM32 SPL RCC header | Enables GPIOC clock | `stm32f10x_rcc.h`; `src\main.c` | Verified fact |
| `5000` | Two calls per `IO_control()` | Nominal milliseconds; exact measured range Not identified | `src\main.c` | Nominal 5 s high and 5 s low | `src\main.c`; `src\delay.c` | Verified fact |
| `250` | Four calls per `delay_ms` iteration | Software-loop count labeled microseconds; measured value Not identified | `src\delay.c` | Constructs one nominal millisecond | `src\delay.c` | Verified fact |
| `i = 6` | `6` | NOP-loop iterations | `src\delay.c` | Inner delay calibration constant | `src\delay.c` | Verified fact |
| `SYSCLK_FREQ_72MHz` | `72000000` | Hz | STM32 CMSIS system source | Intended source HCLK after successful HSE/PLL setup | `system_stm32f10x.c` | Verified fact |
| Module supply | DC 5–24 V | 5–24 V according to manual; tolerance Not identified | Module manual | Supplies the load-side switching circuit and determines nominal output voltage | Manual page 3 | Verified fact |
| Module signal input | DC 3 V, 3.3 V, 5 V; or DC 0–5 V high/low | Input current/threshold tolerance Not identified | Module manual | Controls module switching | Manual page 3 | Verified fact |
| Module PWM frequency | `0–100KHz` | Hz; manual spelling preserved; duty limits Not identified | Module manual | Optional PWM control capability not used by source | Manual page 3 | Verified fact |
| Module output claim | `1 路 4A 以内` | A; duration/thermal conditions Not identified | Module manual | Vendor-stated single-channel current ceiling | Manual page 3 | Verified fact |

## 7. MSPM0G3507 Integration Blueprint

All target paths, resources, names, and architecture below are proposals because no MSPM0G3507 target project was supplied. Source parity requires only one GPIO output and a nominal 5 s on/off policy. PWM is a separate redesign, not part of source parity.

### Suggested Target-Compatible Layering

| Suggested layer/path | Responsibility | Source units mapped here | Classification | Confidence |
|---|---|---|---|---|
| `BSP/Drivers/MosfetDriver/` | Public load-switch API such as initialization, on, off, and optional status policy | Source intent from `GPIO_Configuration()` and PC13 writes | Unverified recommendation | Medium |
| `BSP/Port/MSPM0/bsp_port_mosfet_driver.h` / `.c` | Bind one target GPIO output and enforce low-before-output-enable ordering | STM32 RCC/GPIO calls | Unverified recommendation | Medium |
| `BSP/Portable/MosfetControl/` | Optional non-blocking 5 s demonstration state machine | `IO_control()` sequence | Unverified recommendation | Medium |
| Existing target time-base layer | Supply elapsed-time events without busy waiting | `delay_ms(5000)` intent | Unverified recommendation | Low |

### STM32-to-DriverLib Mapping

| Source operation | Required semantics | MSPM0 proposal | Exact SDK evidence path/identifier | Classification | Confidence |
|---|---|---|---|---|---|
| `RCC_APB2PeriphClockCmd` with both GPIOB and GPIOC masks enabled | Make GPIO/IOMUX usable before output access | Let the human-applied SysConfig GPIO setup and the target's normal generated initialization own peripheral power/mux sequencing. | SDK example: `D:\ti\mspm0_sdk_2_08_00_03\examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\gpio_toggle_output.c`, identifier `SYSCFG_DL_init`; generated name in the future target is Not identified. | Unverified recommendation | Medium |
| `GPIO_Init(GPIOC, &GPIO_InitStructure)` with `GPIO_Mode_Out_PP` | Configure one non-inverted digital output | `DL_GPIO_initDigitalOutput` or `DL_GPIO_initDigitalOutputFeatures`, normally emitted/owned by human-configured SysConfig | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: `DL_GPIO_initDigitalOutput`, `DL_GPIO_initDigitalOutputFeatures` | Unverified recommendation | High |
| Enable PC13 output after selecting a safe latch value | Prevent an unintended active pulse during initialization | Clear the selected target output latch, then call `DL_GPIO_enableOutput` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: `DL_GPIO_clearPins`, `DL_GPIO_enableOutput`; SDK example `D:\ti\mspm0_sdk_2_08_00_03\examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\ti_msp_dl_config.c` performs clear before enable | Unverified recommendation | High |
| `GPIO_SetBits(GPIOC, GPIO_Pin_13)` | Drive module control high | `DL_GPIO_setPins(targetPort, targetPinMask)` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: `DL_GPIO_setPins` | Unverified recommendation | High |
| `GPIO_ResetBits(GPIOC, GPIO_Pin_13)` | Drive module control low | `DL_GPIO_clearPins(targetPort, targetPinMask)` | Same header: `DL_GPIO_clearPins` | Unverified recommendation | High |
| `delay_ms(5000)` | Wait nominally 5 s between transitions | For direct blocking parity only, `DL_Common_delayCycles` exists, but its argument must be derived from the verified target CPU clock and it guarantees at least—not exactly—the requested cycles. Prefer a target time base or GPTimer redesign. | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_common.h`: `DL_Common_delayCycles`; exact timer API/resource Not identified | Unverified recommendation | Low |
| `GPIO_DeInit(GPIOB)` and PB6 floating input | No required MOSFET behavior | Do not map | Not identified; intentionally omitted because PB6 has no feature consumer | Engineering inference | High |
| Hardware PWM | Not present in source; module permits 0–100 kHz input | Treat as a separate feature requiring a timer output, chosen frequency/duty limits, polarity, load tests, and fault policy | Exact timer instance, output route, and API Not identified | Unverified recommendation | Low |

### Target Resource and Conflict Check

| Target resource or requirement | Existing owner/configuration | Proposed use | Conflict/status | Evidence and required decision |
|---|---|---|---|---|
| One MSPM0G3507 GPIO output | Not identified | Module `IO/PWM` on/off control | Unresolved | No target project supplied; choose a free 3.3 V GPIO and verify board routing and ownership. |
| GPIO port/pin/PINCM/generated macros | Not identified | Back `DL_GPIO_setPins` / `DL_GPIO_clearPins` | Unresolved | Must come from the selected target project and human-applied SysConfig. |
| Startup-safe output level | Not identified | Low/off before enabling output | Unresolved | Source expects low = off, but module polarity and power-up behavior require bench confirmation. |
| System clock | Not identified | Time-base calculation only | Unresolved | Do not copy STM32 72 MHz assumptions; use the target's verified clock. |
| Timer/tick | Not identified | Optional non-blocking 5 s scheduling | Unresolved | Choose only after inspecting target ownership; not required for simple direct on/off API. |
| PWM timer output | Not identified | Optional future 0–100 kHz control | Unresolved | Not source parity; requires a separate resource/conflict check and hardware requirement. |
| Interrupt and DMA | Not identified | None for source parity | Available | No source interrupt/DMA semantics to preserve. |
| Power/load path | Not identified | External DC 5–24 V load switching | Unresolved | Select supply, fuse/current limit, wiring, transient suppression, load, and thermal acceptance limits. |

### Manual SysConfig Request

These are human-applied SysConfig instructions. Do not edit `.syscfg` files or SysConfig-generated files.

| Human SysConfig action | Required setting/behavior | Evidence basis | Unresolved choice or conflict |
|---|---|---|---|
| Add one digital GPIO output for the MOSFET module control signal. | Non-inverted output suitable for 3.3 V logic; no interrupt; no DMA. | Source PC13 push-pull output; manual explicitly accepts 3.3 V input. | Exact target pin, port, PINCM index, and generated name must be selected in the target project. |
| Configure a safe initial state. | Output latch low before output enable; retain low until the application intentionally turns the module on. | Source calls `GPIO_ResetBits` during initialization and interprets low as off. | Confirm actual module polarity and MSPM0 reset/power-up waveform on the bench. |
| Keep drive configuration conservative. | Normal digital output unless measured signal integrity requires a supported alternative; do not infer that STM32 `GPIO_Speed_50MHz` means a 50 MHz application signal. | Source toggles only every nominal 5 s; module input accepts static logic. | Target board trace/load and output-drive setting are Not identified. |
| Do not allocate an interrupt or DMA for source parity. | Polling/direct writes only. | Full source trace identifies no ISR or DMA path. | None identified. |
| If accurate, non-blocking 5 s timing is required, allocate or reuse a time base. | Provide elapsed-time events with verified units and avoid blocking the application for 10 s. | Source timing intent and busy-loop limitation. | Existing target scheduler/tick/timer ownership is Not identified. |
| If PWM is later required, create a separate timer-output request. | Frequency must remain within the manual's 0–100 kHz statement; duty cycle, polarity, timer instance, and pin route must be defined and tested. | Module manual; source has no PWM implementation. | All PWM behavior and resources are unresolved. |

### Initialization and Call Order

| Order | Exact call or integration action | Preconditions | Execution context | Failure/status handling | Classification |
|---|---|---|---|---|---|
| 1 | Verify external supply polarity, load wiring, fuse/current limit, and module `GND` reference before applying load power. | Supply and load are within measured limits; wiring follows labels | Bench/setup | Do not energize on mismatch; source provides no diagnostic | Unverified recommendation |
| 2 | Run the target project's normal system and human-generated peripheral initialization exactly once. | Target clock/resource ownership resolved | Main startup | Follow target status policy; generated name is Not identified | Unverified recommendation |
| 3 | Ensure the MOSFET control latch is low before enabling its GPIO output. | Target GPIO selected; actual active level confirmed | Generated initialization or port-layer init | Leave output disabled/low on failure | Unverified recommendation |
| 4 | Expose explicit target operations that map to `DL_GPIO_setPins` for on and `DL_GPIO_clearPins` for off only after polarity confirmation. | GPIO initialized and module ground connected | Main/task context; ISR use is not required | Default to off for invalid requests | Unverified recommendation |
| 5 | For demonstration parity, alternate on for nominal 5 s and off for nominal 5 s. | Verified time base or explicitly accepted blocking behavior | Main/task context | On timeout/state error, command off | Unverified recommendation |
| 6 | On application shutdown, watchdog/fault recovery, or detected unsafe condition, command the GPIO low before disabling resources when execution permits. | Fault policy and callable context defined | Main/fault-safe context | Hardware-independent fail-safe may be required if firmware cannot execute | Unverified recommendation |

No target code snippet is included. Target implementation and compilation belong to a later migration workflow after a target project and pin/resource choices are supplied.

## 8. Testing and Verification

| Verification level | Scenario and expected behavior | Method and exact inputs | Evidence/result | Status |
|---|---|---|---|---|
| Source behavior | Initialization produces PC13 low, then the loop requests high/low alternation | Static trace of `main()`, `GPIO_Configuration()`, and `IO_control()` | Exact calls in `src\main.c`; no electrical measurement | Verified |
| Source behavior | Existing STM32 project builds | Existing Keil rebuild using Armcc V5.06 update 7 build 960 | `PHOTO.build_log.htm`: `0 Error(s), 0 Warning(s)`; Code 2852, RO-data 336, RW-data 40, ZI-data 1632; licensing compatibility warning appears before compile | Verified |
| Source behavior | Timing accuracy and zero-count boundary | Inspect `delay_us`/`delay_ms`; measure PC13 with a logic analyzer for at least five full cycles | Source shows busy loops and unsigned do/while underflow at zero; timing measurement Not run | Gap |
| Source behavior | Fault while output is high | Inspect exception handlers and PC13 shutdown paths | Fault handlers loop forever; no explicit low command | Verified |
| Host/unit | Portable two-state policy, if separated from hardware | Feed elapsed times 0, 4999, 5000, 9999, and 10000 ms; verify only intended transitions and rollover handling | No portable module or test harness currently exists | Not applicable |
| MSPM0 compile | GPIO port layer and optional non-blocking controller compile for the selected target | Use target compiler/project after human SysConfig changes; exact command/project Not identified | Not run | Not run |
| Bench | GPIO logic level, polarity, and timing | Oscilloscope/logic analyzer on MSPM0 control pin and module `IO/PWM`; verify low at reset/startup, 3.3 V high, no unintended pulse, 5 s intervals within an agreed tolerance | Not run | Not run |
| Bench | Module switching polarity and no-load output | Use a current-limited supply at the lowest intended voltage and a small resistive/LED test load; apply low then high manually | Confirm which level is off/on and record output voltage/current | Not run |
| Bench | Rated application load | Sweep intended supply/load; record steady and startup current, module voltage drop, MOSFET/PCB/terminal temperature, and supply behavior | Acceptance limits must be defined below the manual's unqualified “4 A以内” ceiling | Not run |
| Bench | Inductive load transient, if applicable | Oscilloscope at `OUT` and MOSFET terminals with suitable probe; switch worst-case load and verify clamp voltage/margin | Module schematic and device rating are Not identified | Not run |
| Bench | Optional PWM, if separately implemented | Test selected frequencies including the intended maximum up to 100 kHz and duty-cycle boundaries; monitor heating and waveform | Source parity does not include PWM | Not run |
| Hardware | End-to-end MSPM0 behavior and recovery | Power-cycle target/module in multiple orders; reset MCU while off/on; inject watchdog/fault recovery; disconnect/reconnect control ground only under a safe test plan | Expect deterministic safe-off startup/recovery with no destructive transient | Not run |

## 9. Known Issues, Risks, and Gaps

| Type | Issue, risk, or gap | Evidence | Impact | Required decision/action | Classification |
|---|---|---|---|---|---|
| Source defect | `delay_us(0)` and `delay_ms(0)` underflow because both use a do/while decrement on `u16`. | `src\delay.c` | Unexpected very long blocking delay if zero is ever passed | Redesign the target time API with explicit zero handling | Verified fact |
| Source defect | Fault handlers never command the output off. | `src\stm32f10x_it.c` | Load can remain energized after a firmware fault | Define fault-safe hardware and software policy; validate by fault injection | Verified fact |
| Source defect | `SystemInit()` is called by startup and again by `main()`. | Startup file and `src\main.c` | Redundant clock reconfiguration; potentially unsafe if peripherals were initialized between calls | Do not copy the second call into the MSPM0 application | Verified fact |
| Source defect | The project uses the high-density startup with an STM32F103C8/medium-density definition. | `PhotoSensor.uvprojx` and `startup_stm32f10x_hd.s` | Source identity inconsistency; vector/device assumptions are not cleanly reproducible | Correct only in a separately authorized STM32 maintenance task; do not port this mismatch | Verified fact |
| Source defect | `GPIO_DeInit(GPIOB)` resets an entire unrelated port and PB6 is then unused. | `src\main.c`; no PB6 consumer in source/map | Can disturb other GPIOB owners if code is reused | Omit PB6 behavior from the target feature unless a requirement is found | Verified fact |
| Migration risk | The source's blocking delay monopolizes execution for nominal 10 s per call. | `IO_control()` and `delay.c` | Prevents responsive communication, protection, or cooperative scheduling | Select direct API-only integration or a non-blocking state machine | Verified fact |
| Unmeasured claim | “5 s” delay accuracy is not established. | NOP loop, 72 MHz/12 MHz metadata conflict, no waveform log | Timing may vary with clock/compiler and cannot be treated as calibrated | Measure source waveform; use a verified target time base | Engineering inference |
| Migration risk | Module on/off polarity and startup behavior are not explicitly specified by the manual. | Source comments versus manual wording | Wrong polarity or startup glitch can energize the load | Bench-confirm level mapping and low-before-enable behavior with a small load | Engineering inference |
| Unmeasured claim | DC 5–24 V, PWM 0–100 kHz, and “4 A以内” are manual claims without tolerance, duty, thermal, or transient conditions. | Module manual only | Direct use at limits may overheat or fail | Derate and measure under actual supply/load/environment | Verified fact |
| Migration risk | Inductive transient protection is not specified. | No schematic/device rating in assets | Motor/solenoid switching can exceed MOSFET voltage or damage the board | Add/verify flyback or TVS protection from measured transients and load data | Unverified recommendation |
| Extraction gap | The nominal `驱动IO口PC13 .txt` wiring file is empty. | 0-byte file and empty-file SHA-256 | No independent STM32-to-module wiring record | Use manual terminals and bench continuity/wiring verification | Verified fact |
| Extraction gap | No MSPM0G3507 target project was supplied. | Target project path Not identified | Pin, generated macros, clocks, ownership, timer, memory, and conflicts cannot be confirmed | Supply the target root before migration | Verified fact |
| Migration risk | No feedback exists in the documented module interface. | Manual documents only power, control, and output terminals | Firmware cannot directly detect open load, overcurrent, overtemperature, or failed MOSFET | Decide whether external sensing/protection is required | Engineering inference |
| Extraction gap | Source application redistribution license is Not identified. | No root `LICENSE`; vendor files contain their own notices | Copying source verbatim into a handoff may have licensing implications | Confirm application and vendor license terms before redistribution | Verified fact |

## 10. Appendix and Readiness Checklist

Source code is referenced rather than reproduced verbatim because the source project has no identified application-level redistribution license. The manifest provides verified absolute paths, sizes, and hashes for all feature-critical assets. Vendor STM32 files retain their original ST/CMSIS notices and must not be treated as project-owned code.

| Appendix item | Exact identifier/scope | Source-relative path | Verified absolute path | Inclusion/reference status | Notes |
|---|---|---|---|---|---|
| Feature application | Entire `GPIO_Configuration`, `IO_control`, and `main` implementation | `src\main.c` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\main.c` | Referenced | Verified fact; hash in manifest |
| Delay implementation | Entire `delay_us` and `delay_ms` implementation and declarations | `src\delay.c`; `src\delay.h` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.c`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\src\delay.h` | Referenced | Verified fact; hashes in manifest |
| STM32 project metadata | Entire Keil project target and file list | `MDK-ARM\PhotoSensor.uvprojx` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\PhotoSensor.uvprojx` | Referenced | Verified fact; records identity conflicts |
| Source build evidence | Existing rebuild log and linker map | `MDK-ARM\Obj\PHOTO.build_log.htm`; `MDK-ARM\List\PHOTO.map` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\Obj\PHOTO.build_log.htm`; `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\2-测试例程\STM32\Project\MDK-ARM\List\PHOTO.map` | Referenced | Verified fact; build not rerun during extraction |
| Hardware manual | All three pages | `..\..\..\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | `D:\desktop\百度网盘\大功率MOS管驱动模块资料_V1.0\1-使用手册\大功率MOS管驱动模块_用户手册.pdf` | Referenced | Verified fact; rendered and visually inspected |
| MSPM0 device capability | MSPM0G350x device header | SDK-relative `ti\devices\msp\m0p\mspm0g350x.h` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\devices\msp\m0p\mspm0g350x.h` | Referenced | Verified fact; 64242 B, SHA-256 `89FA90897C71703292E49095A833D77ED52EC48AA3231FBF5B0D0A76882A0053` |
| MSPM0 GPIO evidence | `DL_GPIO_initDigitalOutput`, `DL_GPIO_initDigitalOutputFeatures`, `DL_GPIO_setPins`, `DL_GPIO_clearPins`, `DL_GPIO_enableOutput` | SDK-relative `ti\driverlib\dl_gpio.h` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h` | Referenced | Verified fact; SDK 2.08.00.03 live header |
| MSPM0 delay evidence | `DL_Common_delayCycles` declaration and implementation | SDK-relative `ti\driverlib\dl_common.h`; `ti\driverlib\dl_common.c` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_common.h`; `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_common.c` | Referenced | Verified fact; API is cycle-floor delay, not exact wall time |
| MSPM0 example evidence | GPIO initialization order and output control calls | SDK example `examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\gpio_toggle_output.c`; `examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\ti_msp_dl_config.c` | `D:\ti\mspm0_sdk_2_08_00_03\examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\gpio_toggle_output.c`; `D:\ti\mspm0_sdk_2_08_00_03\examples\nortos\LP_MSPM0G3507\driverlib\gpio_toggle_output\ti_msp_dl_config.c` | Referenced | Verified fact; SDK example generated files were read-only and untouched |

### Readiness Checklist

- [x] Source identity and conflicts are verified and recorded.
- [x] Every required source asset is loaded, readable, and present in the manifest.
- [x] Entry points, interfaces, callbacks, ISRs, tasks, state, and execution paths are traced.
- [x] Hardware, electrical, clock, interrupt, DMA, memory, and timing requirements are captured.
- [x] Proposed DriverLib mappings have exact evidence from the live MSPM0 SDK root.
- [x] Target resources and choices are confirmed, or each unresolved item is explicitly recorded.
- [x] A human-applied Manual SysConfig Request is complete, and generated files remain untouched.
- [x] Source defects, migration risks, gaps, and unmeasured claims are separated and labeled.
- [x] Source, host/unit, MSPM0 compile, bench, and hardware tests are specified with honest status.
- [x] Every claim uses `Verified fact`, `Engineering inference`, or `Unverified recommendation` as appropriate.
- [x] Every target snippet is labeled `Uncompiled target snippet` unless actual compilation evidence is included. No target snippet is included.

Migration readiness remains **Not ready** because no target project or target resource selections were supplied, actual on/off polarity and startup behavior are unmeasured, and the load-side electrical/protection requirements are unresolved. Live SDK evidence is sufficient for the named GPIO APIs, but it does not prove a conflict-free target pin, generated identifier, timing design, successful target compilation, or safe hardware behavior.
