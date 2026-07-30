# Feature Extraction: 42MOTOR - STM32 to MSPM0G3507

- Extraction date: 2026-07-30
- Source project: STM32_CGMCU (Keil target `DHT11`; application identifies itself as 42 stepper motor + TB6600)
- Verified source root: `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码`
- Source MCU/framework: STM32F103C8 / STM32F103C8T6, STM32F10x Standard Peripheral Library, CMSIS, Keil MDK-ARM/ARMCC 5
- Target MCU: MSPM0G3507
- Target project path: Not identified
- MSPM0 SDK evidence root: `D:\ti\mspm0_sdk_2_08_00_03\source`
- Migration readiness: Not ready

## 1. Feature Overview and Source Identity

`42MOTOR` drives a TB6600-connected 42-size stepper motor through active-low enable (`ENA`), direction (`DIR`), and active-low pulse (`PUL`) GPIO outputs. It offers blocking fixed-step, accelerated-step, nominal timed-run, position, stop, and compatibility APIs. The demonstrated application initializes the driver and cycles through forward/reverse `moter_run()` calls and forward/reverse `Stepper_MoveStepsAccel()` calls on key presses.

The current `42motor.c` is newer than the linked `42motor.o` and the map/build log. Therefore, the source is the authoritative extraction input, while the existing successful link is historical evidence and is not proof that the current source compiles.

| Claim | Evidence file | Exact identifier/value | Classification |
|---|---|---|---|
| Feature implementation and public API | `HARDWARE\42MOTOR\42motor.c/.h`; absolute directory `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR` | `Stepper_Init`, `Stepper_MoveStepsAccel`, `moter_run`, and 16 other public functions | Verified fact |
| Application behavior | `USER\main.c`; absolute path `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\main.c` | Calls `Stepper_Init()`, `Stepper_Enable()`, `moter_run(800, 1200)`, `moter_run(-800, 1200)`, `Stepper_MoveStepsAccel(12000)`, and `Stepper_MoveStepsAccel(-12000)` | Verified fact |
| Source MCU | `USER\STM32_CGMCU.uvprojx`; absolute path `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\STM32_CGMCU.uvprojx` | `<Device>STM32F103C8</Device>`, Cortex-M3, IROM 64 KiB, IRAM 20 KiB | Verified fact |
| Exact package marking stated by application | `USER\main.c`; verified absolute path above | Comment value `STM32F103C8T6` | Verified fact |
| Framework and compiler | `USER\Objects\STM32_CGMCU_DHT11.dep` and `USER\Objects\STM32_CGMCU.build_log.htm`; absolute paths under `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Objects` | `USE_STDPERIPH_DRIVER`, `STM32F10X_MD`, Armcc V5.06 update 5 build 528, Keil.STM32F1xx_DFP.2.2.0 | Verified fact |
| Build system | `USER\STM32_CGMCU.uvprojx`; verified absolute path above | Keil uVision project; target name `DHT11`; output `STM32_CGMCU` | Verified fact |
| Identity conflict | `USER\main.c` and `USER\STM32_CGMCU.uvprojx`; verified absolute paths above | Motor application/project name versus stale target name `DHT11` | Verified fact |
| Clock metadata conflict | `USER\STM32_CGMCU.uvprojx`, `USER\system_stm32f10x.c`, and `USER\main.c`; absolute paths under verified source root | Project metadata `CLOCK(12000000)`; runtime `SYSCLK_FREQ_72MHz 72000000`; `delay_init(72)` | Verified fact |
| Stale build evidence | `HARDWARE\42MOTOR\42motor.c`, `USER\Objects\42motor.o`, `USER\Listings\STM32_CGMCU.map`, and build log; absolute paths under verified source root | Source timestamp 2026-02-13 10:25:46 is later than object 2026-02-12 14:13:25 and map/log 2026-02-13 10:22:38 | Verified fact |

## 2. Hardware Requirements and Peripheral Mapping

| Source resource | Source configuration | Required behavior | MSPM0G3507 candidate | Classification | Resource status |
|---|---|---|---|---|---|
| ENA output | `MOTOR_ENA_PORT GPIOA`, `MOTOR_ENA_PIN GPIO_Pin_0`; `42motor.h` | Push-pull digital output; low enables, high disables; initial high; 10 ms wait after enabling | One SysConfig-selected digital output; exact port/pin not identified | Unverified recommendation | Unresolved |
| DIR output | `MOTOR_DIR_PORT GPIOA`, `MOTOR_DIR_PIN GPIO_Pin_1`; `42motor.h` | Push-pull digital output; low means direction 0, high means nonzero direction; initial low | One SysConfig-selected digital output; exact port/pin not identified | Unverified recommendation | Unresolved |
| PUL output | `MOTOR_PUL_PORT GPIOA`, `MOTOR_PUL_PIN GPIO_Pin_2`; `42motor.h` | Push-pull digital output; idle high; active-low pulse is 10 us in `_send_pulse()`, while `moter_run()` holds low and high for `speed` us each | One SysConfig-selected digital output; a GPTimer output should be evaluated for deterministic pulses | Unverified recommendation | Unresolved |
| GPIO electrical mode | `GPIO_Mode_Out_PP`, `GPIO_Speed_50MHz`; `Stepper_Init()` | Three push-pull outputs with signal levels compatible with TB6600 inputs | MSPM0 digital-output drive strength and I/O voltage must be selected after electrical review | Unverified recommendation | Gap |
| External motor driver | Project/application identity contains `TB6600`; no schematic or datasheet found | TB6600-compatible ENA/DIR/PUL interface, common reference or optocoupler wiring, and suitable current limiting | Retain external driver only after confirming MSPM0 output voltage/current and polarity | Engineering inference | Gap |
| External motor | Application identifies a 42 stepper motor; motor model, phase current, step angle, and microstep switch settings are not identified | One pulse advances one driver-configured microstep; physical distance/angle per pulse is hardware-dependent | No MCU peripheral mapping; configuration must be documented by integrator | Engineering inference | Gap |
| GPIO clock | `RCC_APB2PeriphClockCmd(..., ENABLE)` with `RCC_APB2Periph_GPIOA` | GPIO peripheral powered/clocked before access | SysConfig-generated initialization; `DL_GPIO_enablePower()` exists but ownership should remain with project initialization | Unverified recommendation | Unresolved |
| System timing source | `SystemCoreClock = 72000000`, `delay_init(72)`, SysTick HCLK/8 | Busy-wait microsecond and millisecond timing; interrupts can extend wall time | Known MSPM0 system clock plus `DL_Common_delayCycles()` for behavioral prototype; GPTimer for precision | Unverified recommendation | Unresolved |
| SysTick | `delay_us()` and `delay_ms()` program `SysTick->LOAD`, `VAL`, and `CTRL` and poll COUNTFLAG | Exclusive, blocking use by the delay module during motor commands | Do not mechanically reuse Cortex-M3 SysTick register code; provide a target-owned delay/timer abstraction | Engineering inference | Conflict |
| Interrupts | No 42MOTOR ISR, callback, NVIC setup, or interrupt-driven pulse path found | Source feature runs entirely in main-thread polling context | None for a strict blocking port; timer interrupt optional only after redesign | Verified fact | Available |
| DMA | No DMA path found | None | None for strict port | Verified fact | Available |
| Feature RAM | Map records `42motor.o(.data)` as 12 bytes; `motor` is the only module state object | At least 12 bytes in source ABI; target layout must be checked | MSPM0 RAM is sufficient in principle; target allocation not measured | Engineering inference | Unresolved |
| Feature code | Map records `42motor.o` code as 652 bytes, including 58 bytes of inline data, for the historical object | Target flash consumption must be remeasured after redesign/port | MSPM0 flash allocation not measured | Engineering inference | Unresolved |

The source contains no verified TB6600 voltage, input-current, minimum pulse-width, direction setup/hold, enable setup, maximum pulse frequency, or motor current data. Those values must come from the exact driver/motor documentation and bench measurements.

## 3. Code, Build Inputs, and Required Assets

```text
代码/
+-- HARDWARE/42MOTOR/
|   +-- 42motor.h                  # Public API, STM32 pins, GPIO macros
|   +-- 42motor.c                  # State and blocking motion implementation
+-- SYSTEM/delay/
|   +-- delay.h                    # delay_init/delay_ms/delay_us API
|   +-- delay.c                    # SysTick busy-wait implementation
+-- USER/
|   +-- main.c                     # Demonstrated initialization and command flow
|   +-- system_stm32f10x.c         # 72 MHz clock configuration
|   +-- stm32f10x.h                # STM32F1 device/CMSIS definitions
|   +-- stm32f10x_conf.h           # Standard Peripheral Library configuration
|   +-- STM32_CGMCU.uvprojx        # Keil device, include, define, and file inputs
|   +-- Objects/
|   |   +-- STM32_CGMCU_DHT11.dep  # Exact compiler flags and dependencies
|   |   +-- STM32_CGMCU.build_log.htm # Historical build result
|   |   +-- 42motor.o              # Historical, stale object
|   +-- Listings/
|       +-- STM32_CGMCU.map        # Historical link/call/memory evidence
+-- CORE/
|   +-- startup_stm32f10x_md.s     # Medium-density startup identity
+-- STM32F10x_FWLib/
    +-- inc/stm32f10x_gpio.h
    +-- inc/stm32f10x_rcc.h
    +-- inc/misc.h
    +-- src/stm32f10x_gpio.c
    +-- src/stm32f10x_rcc.c
    +-- src/misc.c
```

| File role | Source-relative path | Verified absolute path | Exact identifiers or build evidence | Classification |
|---|---|---|---|---|
| Implementation | `HARDWARE\42MOTOR\42motor.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.c` | `motor`, `_send_pulse`, all public functions | Verified fact |
| Public header | `HARDWARE\42MOTOR\42motor.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.h` | Pin macros and 19 public declarations | Verified fact |
| Application integration | `USER\main.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\main.c` | Initialization and four key-selected motion calls | Verified fact |
| Timing dependency | `SYSTEM\delay\delay.c/.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\SYSTEM\delay\delay.c` and `.h` | `delay_init`, `delay_ms`, `delay_us`; SysTick HCLK/8 | Verified fact |
| Build input | `USER\STM32_CGMCU.uvprojx` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\STM32_CGMCU.uvprojx` | Includes `42motor.c`, `delay.c`, GPIO/RCC/misc SPL sources, and medium-density startup | Verified fact |
| Build dependency evidence | `USER\Objects\STM32_CGMCU_DHT11.dep` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Objects\STM32_CGMCU_DHT11.dep` | `--cpu Cortex-M3`, `-DSTM32F10X_MD`, `-DUSE_STDPERIPH_DRIVER`, include paths | Verified fact |
| Historical link evidence | `USER\Listings\STM32_CGMCU.map` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Listings\STM32_CGMCU.map` | Calls from `main.o` to `42motor.o`; 652-byte code and 12-byte data | Verified fact |
| STM32 platform dependencies | `STM32F10x_FWLib\inc/src` and `USER\stm32f10x.h` | Verified absolute paths listed in the manifest below | `GPIO_Init`, `GPIO_SetBits`, `GPIO_ResetBits`, `RCC_APB2PeriphClockCmd`, `SysTick_CLKSourceConfig` | Verified fact |

### Required Source-Asset Loading Manifest

| Required file | Relative path | Verified absolute path | Exact purpose | Size/identifier | Load/read status | Appendix disposition |
|---|---|---|---|---|---|---|
| Motor implementation | `HARDWARE\42MOTOR\42motor.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.c` | Complete motion/state implementation | 8412 bytes; SHA-256 `544F625A7A19076F24AD5ECB29DCA037DA9762BF7C5A39BC3E3271008E8B1B0A` | Loaded and readable | Referenced by verified absolute path |
| Motor public header | `HARDWARE\42MOTOR\42motor.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.h` | APIs, pins, GPIO operation macros | 2221 bytes; SHA-256 `6165BDFCEC836A79EDA7F3D0AF049BE295881DD5DD0EBF6EFD3DEC2B1BDEF1B0` | Loaded and readable | Referenced by verified absolute path |
| Application entry | `USER\main.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\main.c` | Initialization and demonstrated calls | 1151 bytes; SHA-256 `937CDFFDDF4E1EB7B588E4F2C923645620263A64459CCF931500B4CAAF409A47` | Loaded and readable | Referenced by verified absolute path |
| Delay implementation | `SYSTEM\delay\delay.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\SYSTEM\delay\delay.c` | Exact SysTick timing dependency | 2239 bytes; SHA-256 `EE3F8E33E907472C622F2034E22E7E50C112779A28FDAC06FB14A4741D33BBDC` | Loaded and readable | Referenced by verified absolute path |
| Delay header | `SYSTEM\delay\delay.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\SYSTEM\delay\delay.h` | Exact delay signatures | 814 bytes; SHA-256 `30B45AE727299F7AA3EB63C96B8E98614D20A9B4FB7BF64697AD4CE5D714C1C0` | Loaded and readable | Referenced by verified absolute path |
| Clock source | `USER\system_stm32f10x.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\system_stm32f10x.c` | `SYSCLK_FREQ_72MHz`, `SystemCoreClock`, `SetSysClockTo72` | 36579 bytes; SHA-256 `8B747113E9ADCB68507B1BE0022F02D9105241C56B0411D89293EC9571044616` | Loaded and readable | Referenced by verified absolute path |
| Device header | `USER\stm32f10x.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\stm32f10x.h` | STM32F1 device types/registers and standard integer aliases | 633941 bytes; SHA-256 `4EE722D262C1E7D7505D7DC7EEB8CCAAF67158B51EE4BC177397CD64E74E1B3A` | Loaded and readable | Referenced by verified absolute path |
| SPL configuration | `USER\stm32f10x_conf.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\stm32f10x_conf.h` | Standard Peripheral Library include configuration | 3236 bytes; SHA-256 `E83EA5CFCD98E1F1CE641B2E761187236C5288458FF7F66D459E0A8DA36470AE` | Loaded and readable | Referenced by verified absolute path |
| Keil project | `USER\STM32_CGMCU.uvprojx` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\STM32_CGMCU.uvprojx` | MCU, build inputs, defines, includes, memory | 17851 bytes; SHA-256 `8CEE1768FF1F7876341A1C0441A1EF7135AD71CC705522B881E299E2BE604019` | Loaded and readable | Referenced by verified absolute path |
| Dependency metadata | `USER\Objects\STM32_CGMCU_DHT11.dep` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Objects\STM32_CGMCU_DHT11.dep` | Exact ARMCC flags and include dependencies | 36144 bytes; SHA-256 `6E107F9427D4F4566A945C2E74DD191A83F254B2B8BBC319487BD7536EA34609` | Loaded and readable | Referenced by verified absolute path |
| Historical map | `USER\Listings\STM32_CGMCU.map` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Listings\STM32_CGMCU.map` | Link inclusion, call graph, and memory evidence | 67176 bytes; SHA-256 `9BCA72CF97ADF4395DA2BBCC6AAABB87ACEE3FC3DC780EBAEEA8BC50A4B89D18` | Loaded and readable | Referenced by verified absolute path |
| Historical build log | `USER\Objects\STM32_CGMCU.build_log.htm` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\Objects\STM32_CGMCU.build_log.htm` | Tool versions and historical 0-error link | 1984 bytes; SHA-256 `481C2A51F6F9B44F57680BE66CCE8CFFC52604B371BC5791A14EAB16A24AC85C` | Loaded and readable | Referenced by verified absolute path |
| Startup identity | `CORE\startup_stm32f10x_md.s` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\CORE\startup_stm32f10x_md.s` | Medium-density STM32F1 startup/vector evidence | 12564 bytes; SHA-256 `327285FD65415F1BCEC072581D2B9C45F1DEB3533F40FE60F2F8AA422813E9D9` | Loaded and readable | Referenced by verified absolute path |
| GPIO SPL header/source | `STM32F10x_FWLib\inc\stm32f10x_gpio.h`, `src\stm32f10x_gpio.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\STM32F10x_FWLib\inc\stm32f10x_gpio.h` and corresponding `src` path | GPIO types, pin values, initialization, atomic set/reset writes | 20175 and 23221 bytes; SHA-256 in section 10 | Loaded and readable | Referenced by verified absolute path |
| RCC SPL header/source | `STM32F10x_FWLib\inc\stm32f10x_rcc.h`, `src\stm32f10x_rcc.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\STM32F10x_FWLib\inc\stm32f10x_rcc.h` and corresponding `src` path | GPIOA clock enable API and bit value | 30452 and 51271 bytes; SHA-256 in section 10 | Loaded and readable | Referenced by verified absolute path |
| SysTick SPL header/source | `STM32F10x_FWLib\inc\misc.h`, `src\misc.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\STM32F10x_FWLib\inc\misc.h` and corresponding `src` path | `SysTick_CLKSourceConfig` dependency | 8982 and 7046 bytes; SHA-256 in section 10 | Loaded and readable | Referenced by verified absolute path |

No firmware blob, lookup table, non-code asset, unit test, schematic, TB6600 datasheet, or motor datasheet was found in the source tree.

## 4. Interfaces, State, and Execution Context

| Kind | Exact source identifier/signature | Inputs/outputs and status semantics | State/buffer ownership | Execution context and callers | Evidence | Classification |
|---|---|---|---|---|---|---|
| API | `void Stepper_Init(void)` | No return status; configures outputs and forces disable/DIR-low/PUL-high | Mutates `motor.enabled`; does not reset all other state | Main thread; called by `main()` and `Stepper_Pin_Init()` | `HARDWARE\42MOTOR\42motor.c/.h` at verified source root | Verified fact |
| API | `void Stepper_Enable(void)`; `void Stepper_Disable(void)` | Active-low enable; enable blocks 10 ms; no error result | Mutates `motor.enabled` | Main thread; direct and internal callers | Same as above | Verified fact |
| API | `void Stepper_SetDirection(uint8_t dir)`; `void Stepper_ToggleDirection(void)` | Zero selects DIR low/increment; any nonzero selects DIR high/decrement | Mutates `motor.direction` | Main thread; movement APIs call set-direction | Same as above | Verified fact |
| API | `void Stepper_SetSpeed(uint32_t speed_us)` | Clamps input to `[100, 5000]`; no status indicating clamp | Mutates `motor.speed` | Main thread | Same as above | Verified fact |
| API | `void Stepper_MoveSteps(int32_t steps)` | Zero is no-op; sign selects direction; blocking; stop checked after each pulse delay | Mutates all motion state and position | Main thread; called by `Stepper_MoveTo()` | Same as above | Verified fact |
| API | `void Stepper_MoveStepsAccel(int32_t steps)` | Blocking; quarters assigned to acceleration/deceleration; no status | Mutates all motion state and position | Main thread; called by `main()` | Same as above | Verified fact |
| API | `void Stepper_RunTime(uint32_t time_ms)` | Computes pulse count from `(time_ms * 1000) / (10 + motor.speed)`; zero is no-op | Mutates moving state and position | Main thread | Same as above | Verified fact |
| API | `void Stepper_RunTimeAccel(uint32_t time_ms)` | Nominal 1/4, 1/2, 1/4 time phases, but loop variable advances by 10 independent of actual delay | Mutates moving state and position | Main thread | Same as above | Verified fact |
| API | `void Stepper_SetPosition(int32_t position)`; `int32_t Stepper_GetPosition(void)` | Software position write/read; no hardware feedback or validity status | Mutates/reads `motor.position` | Main thread | Same as above | Verified fact |
| API | `void Stepper_MoveTo(int32_t position)` | Computes signed delta then invokes blocking fixed-speed move | Reads/mutates `motor.position` | Main thread | Same as above | Verified fact |
| API | `void Stepper_Stop(void)`; `uint8_t Stepper_IsMoving(void)` | Sets/gets byte flag; no completion reason or error | Mutates/reads non-`volatile` `motor.is_moving` | Only effective if another execution context can call it during a block; none is demonstrated | Same as above | Verified fact |
| Compatibility API | `void Stepper_Pin_Init(void)`; `void moter_on(void)`; `void moter_off(void)` | Thin wrappers; misspelling `moter` is public ABI | Shared motor state | Main thread | Same as above | Verified fact |
| Compatibility API | `void moter_run(int32_t speed, uint32_t num)` | Sign selects direction; magnitude clamps only minimum 100; emits `num` pulses with low and high each held `speed` us; no return | Updates position and enabled, but never sets `is_moving` | Main thread; called by `main()` | Same as above | Verified fact |
| Internal function | `static void _send_pulse(void)` | PUL low, `delay_us(10)`, PUL high, then software position update | Owns per-pulse position update | Called synchronously by `Stepper_*` movement APIs | `HARDWARE\42MOTOR\42motor.c` | Verified fact |
| Static global | `static struct { int32_t position; uint32_t speed; uint8_t direction; uint8_t is_moving; uint8_t enabled; } motor` | Defaults `{0, 1000, 0, 0, 0}`; no external visibility | Module-owned for program lifetime; 12 bytes in historical map | Main-thread access; not `volatile`, locked, or atomic | `HARDWARE\42MOTOR\42motor.c`; historical map | Verified fact |
| Application globals | `u8 KeyNum, flag = 0` | Key code and four-state demo selector | `main.c` global storage | Main loop | `USER\main.c` | Verified fact |
| ISR/callback/task | Not identified | No motor IRQ, DMA callback, RTOS task, timeout callback, or completion callback | Not identified | Main polling only | Source-wide `rg` and relevant file trace | Verified fact |

## 5. Behavior and Portability Classification

Initialization order in the source is `SystemInit()` -> `delay_init(72)` -> unrelated LED/key initialization -> `Stepper_Init()` -> `Stepper_Enable()` -> `delay_ms(1000)` -> polling loop. `Stepper_Init()` configures PA0/PA1/PA2 as 50 MHz push-pull outputs, disables the driver, sets direction low, and leaves PUL high.

All motion is synchronous and busy-waiting. There are no timeouts, driver fault inputs, limit switches, current/position feedback, queueing, or completion callbacks. Software position is an open-loop pulse count and can diverge from mechanical position on missed steps, reset, manual movement, driver disable, or integer overflow.

| Source unit | Exact source role and behavior | Dependencies and constraints | Portability classification | Reason and evidence |
|---|---|---|---|---|
| Pin/polarity macros | Bind ENA/DIR/PUL to PA0/PA1/PA2 and SPL set/reset calls | STM32 GPIO types and fixed board wiring | Port required | `42motor.h`; Verified fact |
| `Stepper_Init` | Clock and push-pull output configuration; safe initial levels | STM32 RCC/GPIO SPL | Port required | `42motor.c`; Verified fact |
| `motor` state and direction/position accessors | Stores open-loop position, speed, direction, movement, enable | C fixed-width integer layout; single-context assumption | Portable | Logic is MCU-neutral, but overflow/concurrency behavior needs correction; Engineering inference |
| `_send_pulse` | Active-low 10 us pulse then position update | GPIO latency and precise blocking delay | Port required | Hardware operations must be replaced; `42motor.c`; Verified fact |
| `Stepper_MoveSteps` | Blocking fixed-step loop with stop polling | Signed negation, busy wait, non-volatile stop flag | Redesign required | `INT32_MIN` negation is undefined and cancellation semantics are unsafe; source inspection; Engineering inference |
| `Stepper_MoveStepsAccel` | Linear delay interpolation across 1/4, 1/2, 1/4 step phases | Unsigned arithmetic, blocking delay, incomplete stop checks | Redesign required | `3000 - motor.speed` underflows when speed >3000; deceleration ignores `is_moving`; current source; Verified fact |
| `Stepper_RunTime` | Derives count from nominal pulse period and emits that many pulses | 32-bit `time_ms * 1000`, loop overhead, busy wait | Redesign required | Multiplication can wrap and requested duration excludes software overhead; current source; Engineering inference |
| `Stepper_RunTimeAccel` | Treats loop counter increments of 10 as milliseconds while delaying only pulse-period microseconds | No elapsed-time source | Redesign required | Requested `time_ms` is not enforced by wall-clock timing; current source; Verified fact |
| `moter_run` | Compatibility pulse loop with symmetric low/high delay | Different speed semantics; no movement flag/cancel path | Redesign required | Inconsistent API contract and `INT32_MIN` negation; current source; Verified fact |
| Enable/disable wrappers | Active-low output and 10 ms enable settling delay | Electrical polarity and delay | Port required | Hardware behavior must be preserved after datasheet verification; Verified fact |
| Main key sequence | Selects four blocking demo motions | Key and LED modules are application-only, not required by motor driver | Portable | Policy can move to application layer; Engineering inference |
| SysTick delay module | Reprograms and polls SysTick for every delay | STM32 CMSIS/SPL, 72 MHz assumption, global SysTick ownership | Redesign required | Conflicts with common target tick ownership and does not guarantee deterministic timing under interrupts; Engineering inference |

## 6. Configuration Parameters

| Exact identifier | Default/value | Units and range | Owner/source | Behavioral effect | Evidence | Classification |
|---|---|---|---|---|---|---|
| `MOTOR_ENA_PORT`, `MOTOR_ENA_PIN`, `MOTOR_ENA_CLK` | `GPIOA`, `GPIO_Pin_0`, `RCC_APB2Periph_GPIOA` | STM32 resource | `42motor.h` | Selects active-low enable output | Verified source path | Verified fact |
| `MOTOR_DIR_PORT`, `MOTOR_DIR_PIN`, `MOTOR_DIR_CLK` | `GPIOA`, `GPIO_Pin_1`, `RCC_APB2Periph_GPIOA` | STM32 resource | `42motor.h` | Selects direction output | Verified source path | Verified fact |
| `MOTOR_PUL_PORT`, `MOTOR_PUL_PIN`, `MOTOR_PUL_CLK` | `GPIOA`, `GPIO_Pin_2`, `RCC_APB2Periph_GPIOA` | STM32 resource | `42motor.h` | Selects pulse output | Verified source path | Verified fact |
| GPIO mode/speed | `GPIO_Mode_Out_PP`, `GPIO_Speed_50MHz` | STM32 output configuration | `Stepper_Init()` | Push-pull outputs at SPL 50 MHz setting | `42motor.c` | Verified fact |
| Initial ENA/DIR/PUL levels | High / low / high | Logic levels | `Stepper_Init()` | Disabled, direction 0, pulse inactive | `42motor.c` | Verified fact |
| `motor.position` | `0` | pulses; verified range not identified | `motor` | Open-loop signed pulse counter | `42motor.c` | Verified fact |
| `motor.speed` | `1000` | us delay; setter range 100..5000 | `motor`, `Stepper_SetSpeed()` | High interval after 10 us pulse in `Stepper_*`; target interval in acceleration formula | `42motor.c` | Verified fact |
| `motor.direction` | `0` | 0 versus nonzero | `motor` | Zero increments position/DIR low; nonzero decrements/DIR high | `42motor.c` | Verified fact |
| `motor.is_moving`, `motor.enabled` | `0`, `0` | Boolean byte convention | `motor` | Movement/cancel indication and enable cache | `42motor.c` | Verified fact |
| `_send_pulse` low width | `10` | us | `_send_pulse()` | Active-low pulse width before returning high | `42motor.c` | Verified fact |
| Enable stabilization | `10` | ms | `Stepper_Enable()` | Blocks after ENA goes low | `42motor.c` | Verified fact |
| Acceleration endpoint | `3000` | us delay | Accelerated APIs | Nominal starting/ending interval | `42motor.c` | Verified fact |
| Step phase split | `steps / 4`, `steps / 4`, remainder | pulses | `Stepper_MoveStepsAccel()` | 1/4 acceleration, remainder cruise, 1/4 deceleration | `42motor.c` | Verified fact |
| Time phase split | `time_ms / 4`, `time_ms / 2`, remainder | nominal ms | `Stepper_RunTimeAccel()` | Nominal 1/4 acceleration, 1/2 cruise, remainder deceleration | `42motor.c` | Verified fact |
| Timed-run period model | `pulse_time_us = 10 + motor.speed` | us | `Stepper_RunTime()` | Converts requested milliseconds to pulse count; excludes GPIO/software overhead | `42motor.c` | Verified fact |
| Timed-acceleration counter increment | `t += 10` | treated as ms by variable naming, but no real 10 ms wait | `Stepper_RunTimeAccel()` | Determines emitted pulse count rather than measuring elapsed time | `42motor.c` | Verified fact |
| `moter_run` speed floor | `100`; no maximum clamp | us per low half and high half | `moter_run()` | Pulse period is approximately `2 * speed` plus overhead | `42motor.c` | Verified fact |
| System core clock | `SYSCLK_FREQ_72MHz 72000000`; `delay_init(72)` | Hz / MHz argument | system and application | Calibrates source SysTick delay | `USER\system_stm32f10x.c`, `USER\main.c` | Verified fact |
| Demo startup delay | `1000` | ms | `main()` | Wait after explicit enable | `USER\main.c` | Verified fact |
| Demo commands | `800`, `1200`, `12000`, `-12000` | us half-period, pulses, signed pulses | `main()` | Forward/reverse constant and accelerated demonstrations | `USER\main.c` | Verified fact |
| TB6600 microstep/current switches | Not identified | Not identified | External hardware | Defines physical motion and motor current | No asset found | Engineering inference |

## 7. MSPM0G3507 Integration Blueprint

All paths and resource selections below are proposals because no MSPM0G3507 target project was supplied. Preserve the public API only if existing consumers require it; otherwise replace ambiguous `speed` arguments with an explicit pulse-period or steps-per-second contract and return status/error information.

### Suggested Target-Compatible Layering

| Suggested layer/path | Responsibility | Source units mapped here | Classification | Confidence |
|---|---|---|---|---|
| `BSP/Drivers/42Motor/` | Public motor API, state, validated parameters, position policy | Public declarations and portable state logic from `42motor.h/.c` | Unverified recommendation | Medium |
| `BSP/Port/MSPM0/bsp_port_42motor.h` | Named ENA/DIR/PUL operations and timing interface | `MOTOR_*` macros and delay calls | Unverified recommendation | High |
| `BSP/Port/MSPM0/bsp_port_42motor.c` | DriverLib GPIO calls and selected timer/delay implementation | `GPIO_SetBits`, `GPIO_ResetBits`, SysTick timing | Unverified recommendation | Medium |
| `BSP/Portable/StepperMotion/` | Nonblocking motion planner, acceleration, cancellation, overflow-safe position accounting | Blocking loops and acceleration formulas | Unverified recommendation | Medium |

### STM32-to-DriverLib Mapping

| Source operation | Required semantics | MSPM0 proposal | Exact SDK evidence path/identifier | Classification | Confidence |
|---|---|---|---|---|---|
| `RCC_APB2PeriphClockCmd(..., ENABLE)` | GPIO usable before access | Prefer target SysConfig initialization; direct power API exists if project architecture requires it | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: `DL_GPIO_enablePower(GPIO_Regs *gpio)` | Unverified recommendation | Medium |
| `GPIO_Init(... GPIO_Mode_Out_PP ...)` | Three digital outputs with controlled initial levels | Human configures three digital outputs in SysConfig; runtime may call `DL_GPIO_enableOutput` only under target ownership | `...\ti\driverlib\dl_gpio.h`: `DL_GPIO_enableOutput(GPIO_Regs *gpio, uint32_t pins)` | Unverified recommendation | Medium |
| `GPIO_SetBits(port, pin)` | Atomic high write without disturbing other pins | `DL_GPIO_setPins(port, pin)` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: exact identifier `DL_GPIO_setPins` writes `DOUTSET31_0` | Verified fact | High |
| `GPIO_ResetBits(port, pin)` | Atomic low write without disturbing other pins | `DL_GPIO_clearPins(port, pin)` | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`: exact identifier `DL_GPIO_clearPins` writes `DOUTCLR31_0` | Verified fact | High |
| `GPIO_Pin_0/1/2` bit masks | One-bit GPIO mask | Use target-generated pin macros; raw DriverLib masks exist but do not select package pins | `...\ti\driverlib\dl_gpio.h`: `DL_GPIO_PIN_0`, `DL_GPIO_PIN_1`, `DL_GPIO_PIN_2` | Verified fact | High |
| `GPIOA` register base | GPIO port object | A target-generated port macro may resolve to `GPIOA` or `GPIOB`; do not preserve PA0/PA1/PA2 mechanically | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\devices\msp\m0p\mspm0g350x.h`: exact objects `GPIOA`, `GPIOB` | Verified fact | High |
| `delay_us()` / `delay_ms()` busy waits | Minimum delays and pulse timing derived from known target clock | Prototype with overflow-checked cycle conversion and `DL_Common_delayCycles`; use GPTimer for precise pulse generation | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_common.h`: `DL_Common_delayCycles(uint32_t cycles)`; documentation says GPTimer is recommended for precision and typical variance is <=10 cycles | Verified fact | High |
| Direct `SysTick->LOAD/VAL/CTRL` | Blocking timing with exclusive SysTick ownership | Do not translate registers; route through target timing layer | No equivalent selected; target timer resource not identified | Unverified recommendation | High |
| Fixed-width state types | Preserve signed position/step semantics and unsigned delays/counts | Use `<stdint.h>` types and add checked magnitude/overflow handling | C standard types; no DriverLib API required | Engineering inference | High |

No target code snippet is included because pin macros, clock frequency, timer instance, and target architecture are unresolved.

### Target Resource and Conflict Check

| Target resource or requirement | Existing owner/configuration | Proposed use | Conflict/status | Evidence and required decision |
|---|---|---|---|---|
| Target project | Not identified | Supply build, architecture, and generated-name context | Not identified | User did not supply a target path |
| Three physical pins | Not identified | ENA, DIR, PUL outputs | Unresolved | Select package/board pins and verify routing |
| GPIO ports | Not identified | Atomic set/clear for three signals | Unresolved | Check target `.syscfg` and generated configuration read-only when supplied |
| System clock | Not identified | Delay conversion or timer source | Unresolved | Select and record exact target clock frequency |
| GPTimer instance/channel | Not identified | Recommended deterministic pulse generation | Unresolved | Decide blocking compatibility port versus nonblocking timer redesign |
| Interrupt vector/priority | Not identified | Only needed for nonblocking timer design | Unresolved | Allocate after target conflict review |
| DMA | Not identified | Not required by source; optional only for waveform redesign | Available | Confirm target does not require DMA approach |
| SysTick ownership | Not identified | Avoid taking ownership from RTOS/system tick | Unresolved | Inspect target runtime and scheduler |
| TB6600 interface voltage/current | Not identified | Drive ENA/DIR/PUL safely | Unresolved | Obtain exact TB6600 module schematic/datasheet and wiring topology |
| Motion command ownership | Not identified | Serialize commands and cancellation | Unresolved | Decide main-loop, ISR, or RTOS task ownership |
| Position persistence/limits | Not identified | Open-loop signed pulse count | Unresolved | Define homing, limit switches, overflow, reset, and disable semantics |

### Manual SysConfig Request

These are human-applied SysConfig instructions. Do not edit `.syscfg` files or SysConfig-generated files.

| Human SysConfig action | Required setting/behavior | Evidence basis | Unresolved choice or conflict |
|---|---|---|---|
| Add three digital outputs named for ENA, DIR, and PUL | ENA initial high, DIR initial low, PUL initial high; push-pull/digital output | Source `Stepper_Init()` and `MOTOR_*` macros | Exact ports, pins, package routes, drive strength, and I/O voltage |
| Configure GPIO power/initialization through normal project initialization | Outputs must be initialized before any motor call | Source RCC/GPIO initialization order | Existing target initialization owner not identified |
| Select system clock | Record exact frequency used by delay conversion | Source depends on `delay_init(72)` | Target clock plan not identified |
| If retaining a software-timed prototype, expose clock-derived delay support | Must not pass zero cycles to `DL_Common_delayCycles`; measure 10 us pulse and intervals | SDK `DL_Common_delayCycles` contract | Interrupt jitter and cycle-conversion overflow acceptance |
| If implementing the recommended nonblocking design, add one GPTimer output/interrupt resource | Generate active-low step pulses with verified minimum low width and programmable period | SDK delay documentation recommends GPTimer for precision | Timer instance, channel, pin route, IRQ, priority, and clock |
| Do not add DMA unless justified by target requirements | Source uses no DMA | Source trace | None identified |

### Initialization and Call Order

| Order | Exact call or integration action | Preconditions | Execution context | Failure/status handling | Classification |
|---|---|---|---|---|---|
| 1 | Run the target project's generated/system initialization | Human has applied SysConfig and selected pins/clocks | Main before scheduler or feature use | Target-specific status not identified | Unverified recommendation |
| 2 | Initialize the 42MOTOR driver equivalent of `Stepper_Init()` | GPIO outputs configured; safe external power sequencing known | Main | Force ENA high, DIR low, PUL high; report configuration failure in redesigned API | Unverified recommendation |
| 3 | Set explicit motion configuration | Valid period/rate, direction semantics, limits, and acceleration contract | Main/task owner | Reject invalid values rather than silently wrapping | Unverified recommendation |
| 4 | Enable driver equivalent of `Stepper_Enable()` | TB6600 enable polarity and 10 ms settling requirement confirmed | Main/task owner | Wait verified enable-settle time or return pending status | Unverified recommendation |
| 5 | Submit movement command | Driver initialized/enabled; no conflicting command active | Single owner or serialized task | Return busy/invalid/range/hardware status in redesigned API | Unverified recommendation |
| 6 | Process timer ISR/task completion if nonblocking design selected | Timer resource configured | ISR plus owner task/main | Stop output safely, publish completion reason, preserve position rules | Unverified recommendation |
| 7 | Disable on shutdown/fault | Pulse output inactive; external driver behavior known | Owner context | ENA high; define whether position remains valid | Unverified recommendation |

## 8. Testing and Verification

| Verification level | Scenario and expected behavior | Method and exact inputs | Evidence/result | Status |
|---|---|---|---|---|
| Source behavior | Initialization sets ENA high, DIR low, PUL high | Static trace of `Stepper_Init()` | Exact calls in `HARDWARE\42MOTOR\42motor.c`; no bench trace | Verified |
| Source behavior | `Stepper_SetSpeed(99)` stores 100 and `Stepper_SetSpeed(5001)` stores 5000 | Static branch inspection | Setter clamps at exact constants | Verified |
| Source behavior | `moter_run(800, 1200)` emits 1200 active-low pulses with nominal 800 us low and 800 us high | Static loop inspection | `USER\main.c` and `moter_run()` | Verified |
| Source behavior | Negative commands select direction 1 and decrement software position | Static trace with `-800` and `-12000` demo inputs | `main.c`, `moter_run`, `Stepper_MoveStepsAccel`, `_send_pulse` | Verified |
| Source behavior | `Stepper_MoveStepsAccel` with configured speed >3000 behaves correctly | Unsigned-arithmetic analysis | `3000 - motor.speed` can underflow; correct behavior not established | Gap |
| Source behavior | Stop during acceleration/cruise/deceleration halts without extra pulses | Concurrency/control-flow inspection | Deceleration loop lacks `motor.is_moving`; no concurrent caller demonstrated | Gap |
| Source behavior | `Stepper_RunTimeAccel(1000)` runs for approximately 1000 ms | Compare elapsed-time requirement with loop/delay implementation | Loop increments `t` by 10 without a 10 ms elapsed-time basis | Gap |
| Source behavior | `INT32_MIN` accepted safely by signed step/speed APIs | C integer-domain inspection | Negation is not safely representable | Gap |
| Source behavior | Missing/disconnected TB6600 is detected | Inspect inputs/status paths | No fault or feedback input exists | Gap |
| Host/unit | Position/direction, clamp boundaries, phase partition, checked magnitude, overflow, stop state machine | Build portable planner tests with inputs 0, +/-1, +/-3, +/-4, +/-12000, `INT32_MIN`, speed 99/100/3000/3001/5000/5001 | Not run | Not run |
| MSPM0 compile | Compile target layer against MSPM0 SDK 2.08.00.03 | Target project/compiler/configuration not supplied | Not run | Not run |
| Bench | Verify ENA polarity and settling | Logic analyzer on ENA; command enable/disable; acceptance values from exact TB6600 documentation | Not run; electrical specification missing | Not run |
| Bench | Verify fixed-speed pulse width, period, jitter, direction setup/hold | Logic analyzer/oscilloscope; test min/default/max configured rates under worst-case interrupt load | Not run; acceptance limits require TB6600 datasheet and target timing decision | Not run |
| Bench | Verify accelerated profile and cancellation | Capture pulse intervals for +/-12000 commands; cancel in every phase; require no pulses after specified stop bound | Not run | Not run |
| Hardware | End-to-end movement, direction, missed-step behavior, disable/re-enable, reset, absent driver, jam, and recovery | Exact MSPM0G3507 board, TB6600 variant, motor, supply, current/microstep switches, and load must be recorded | Not run | Not run |

The historical STM32 build log reports `0 Error(s), 2 Warning(s)` and program size `Code=2292 RO-data=268 RW-data=20 ZI-data=516`, but it only recompiles `main.c`; the current `42motor.c` postdates the linked object and is therefore not recorded as a current-source compile pass.

## 9. Known Issues, Risks, and Gaps

| Type | Issue, risk, or gap | Evidence | Impact | Required decision/action | Classification |
|---|---|---|---|---|---|
| Source defect | Acceleration arithmetic underflows for `motor.speed > 3000` because operands are unsigned | `Stepper_MoveStepsAccel()` and `Stepper_RunTimeAccel()` use `3000 - motor.speed` | Corrupt/non-monotonic delays | Redesign arithmetic with validated signed/wider intermediates and tests | Verified fact |
| Source defect | `Stepper_MoveStepsAccel()` cancellation is not honored consistently; deceleration loop omits `motor.is_moving` | Current source control flow | Additional pulses after stop request | Define cancellation bound and test each phase | Verified fact |
| Source defect | `moter_run()` never sets `motor.is_moving` and never polls it | Current `moter_run()` | Status is false while moving; stop API has no effect | Unify movement engine/state | Verified fact |
| Source defect | `Stepper_RunTimeAccel()` does not measure elapsed milliseconds; `t += 10` is unrelated to actual microsecond delay | Current source | Requested run time is inaccurate | Replace with elapsed-time or step-planner implementation | Verified fact |
| Source defect | Negating `INT32_MIN` in negative step/speed paths is undefined/not representable | `steps = -steps`, `speed = -speed` | Undefined behavior at boundary input | Use checked magnitude conversion and reject out-of-range input | Engineering inference |
| Source defect | `Stepper_MoveTo()` signed subtraction and position increment/decrement can overflow | Signed arithmetic in current source | Undefined behavior and invalid position | Add checked/saturating policy and range errors | Engineering inference |
| Source defect | `Stepper_Init()` forces DIR low but does not reset `motor.direction`, position, speed, or moving state on reinitialization | Current function body | GPIO direction and cached direction can disagree after reinit | Define reset/reinit semantics and synchronize all state | Verified fact |
| Source defect | `Stepper_Disable()` does not clear `is_moving`; blocking loops do not monitor `enabled` | Current source | Disable/state can become inconsistent under concurrent use | Serialize ownership and define fault/disable transition | Verified fact |
| Migration risk | All movement APIs block and monopolize execution for potentially seconds | Busy-wait loops; demo values | Starves main-loop work and complicates cancellation/watchdogs | Decide whether strict blocking compatibility is acceptable; timer/state-machine redesign recommended | Verified fact |
| Migration risk | Stop/state fields are not `volatile`, atomic, or protected | Static `motor` definition | ISR/task cancellation would have data-race/visibility issues | Keep single-owner model or add explicit synchronization | Verified fact |
| Migration risk | Two incompatible speed contracts exist | `_send_pulse` path versus `moter_run` | Port can change motor speed unintentionally | Specify units as pulse period, half-period, or steps/s and migrate callers deliberately | Verified fact |
| Migration risk | Cycle delay is not exact and interrupts add jitter | Live SDK `dl_common.h` documentation | Missed steps or out-of-spec TB6600 pulses at high rates | Prefer GPTimer; measure worst-case timing | Verified fact |
| Extraction gap | No MSPM0 target project | User input and workspace inspection | Pins, clock, timer, ownership, and conflicts cannot be resolved | Supply target root for read-only conflict analysis | Verified fact |
| Extraction gap | No TB6600 schematic/datasheet or exact module identification | Source asset search | Electrical safety and timing limits unknown | Supply exact module documentation/wiring | Verified fact |
| Extraction gap | No motor datasheet or microstep/current switch configuration | Source asset search | Steps-to-angle and torque/current behavior unknown | Record motor model, supply, phase current, and switch settings | Verified fact |
| Extraction gap | Current source lacks matching compile evidence | Source/object/map timestamps and incremental build log | Syntax/code-generation status of current file unverified | Rebuild source in an authorized workflow, then record exact result | Verified fact |
| Unmeasured claim | 10 us pulse width and all requested delays are assumed, not measured | Static code only | Actual waveform includes call/GPIO/interrupt timing | Measure on source and target hardware | Engineering inference |
| Unmeasured claim | Open-loop position equals mechanical position | No encoder/limit/fault input | Position can drift silently | Define homing/feedback/validity strategy | Engineering inference |

## 10. Appendix and Readiness Checklist

The complete feature source is referenced by verified absolute path in the source-asset manifest rather than duplicated. This preserves the exact files and their original encoding. Relevant SDK files are also referenced below; SDK files remain read-only.

| Appendix item | Exact identifier/scope | Source-relative path | Verified absolute path | Inclusion/reference status | Notes |
|---|---|---|---|---|---|
| Motor source | Entire current file; SHA-256 `544F625A7A19076F24AD5ECB29DCA037DA9762BF7C5A39BC3E3271008E8B1B0A` | `HARDWARE\42MOTOR\42motor.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.c` | Referenced | Verified fact; current source postdates object |
| Motor header | Entire current file; SHA-256 `6165BDFCEC836A79EDA7F3D0AF049BE295881DD5DD0EBF6EFD3DEC2B1BDEF1B0` | `HARDWARE\42MOTOR\42motor.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\HARDWARE\42MOTOR\42motor.h` | Referenced | Verified fact; historical warning reports missing final newline |
| Application integration | Entire `main()` and globals | `USER\main.c` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\USER\main.c` | Referenced | Verified fact |
| Timing dependency | Entire delay module | `SYSTEM\delay\delay.c/.h` | `D:\desktop\百度网盘\6.42步进电机+TB6600驱动器\6.42步进电机+TB6600驱动器\代码\SYSTEM\delay\delay.c` and `.h` | Referenced | Verified fact |
| Keil build evidence | Device, files, flags, map, tool versions, sizes | `USER\STM32_CGMCU.uvprojx`, `Objects\*.dep`, build log, `Listings\*.map` | Absolute paths listed in section 3 | Referenced | Verified fact; historical/stale relative to current `42motor.c` |
| STM32 GPIO SPL | `GPIO_Init`, `GPIO_SetBits`, `GPIO_ResetBits`; header SHA-256 `EF945FE7B2E4A8F3BF8FA22D44274085444DEC80424F91606A1467EA4E69626F`; source SHA-256 `8255650B583B2BAB2C320E0974309A6CCF26F661E7AD1B54282C0F0E2B9A1ACF` | `STM32F10x_FWLib\inc\stm32f10x_gpio.h`, `src\stm32f10x_gpio.c` | Under verified source root at matching relative paths | Referenced | Verified fact |
| STM32 RCC SPL | `RCC_APB2PeriphClockCmd`; header SHA-256 `894E140A70B0CDC94E4E96C5011DEF9DCA5A103752783C3BB7CAB538FC426F9E`; source SHA-256 `F23BBC9B83E44E69F5DC34F072867F0087A3EB0452034AB09C363088D2354CD9` | `STM32F10x_FWLib\inc\stm32f10x_rcc.h`, `src\stm32f10x_rcc.c` | Under verified source root at matching relative paths | Referenced | Verified fact |
| STM32 SysTick SPL | `SysTick_CLKSourceConfig`; header SHA-256 `40C918F726035DFA67A7BFADEFAC8E922196D7918F915A7F2DB1E652625C7E41`; source SHA-256 `152C632E56151B2564121C56FF359D0F041621F0DA6ED101D7FD376A139A5C75` | `STM32F10x_FWLib\inc\misc.h`, `src\misc.c` | Under verified source root at matching relative paths | Referenced | Verified fact |
| MSPM0 GPIO evidence | `DL_GPIO_enablePower`, `DL_GPIO_enableOutput`, `DL_GPIO_setPins`, `DL_GPIO_clearPins`, `DL_GPIO_PIN_0..31`; SHA-256 `2B98322B2DA990EEF208720C2C25DAB4B0078413CCF504D303B2FB041D289CF6` | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h` | Referenced | Verified fact; live SDK evidence |
| MSPM0 delay evidence | `DL_Common_delayCycles`; SHA-256 `2E37F861018270892B478467F9EA46C0E7FDBE9A80302A04AA13B0176828A55A` | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_common.h` | Referenced | Verified fact; live SDK evidence |
| MSPM0 device evidence | `GPIOA`, `GPIOB`, IOMUX GPIO functions; SHA-256 `89FA90897C71703292E49095A833D77ED52EC48AA3231FBF5B0D0A76882A0053` | Not applicable | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\devices\msp\m0p\mspm0g350x.h` | Referenced | Verified fact; does not allocate physical pins |
| TB6600/motor electrical documentation | Exact driver variant, schematic, motor data, switches | Not identified | Not identified | Missing | Extraction gap |
| MSPM0 target project | `.syscfg`, generated configuration, sources, build metadata | Not identified | Not identified | Missing | Extraction gap |

### Readiness Checklist

- [x] Source identity and conflicts are verified and recorded.
- [x] Every required source asset is loaded, readable, and present in the manifest.
- [x] Entry points, interfaces, callbacks, ISRs, tasks, state, and execution paths are traced.
- [ ] Hardware, electrical, clock, interrupt, DMA, memory, and timing requirements are captured.
- [x] Proposed DriverLib mappings have exact evidence from the live MSPM0 SDK root.
- [x] Target resources and choices are confirmed, or each unresolved item is explicitly recorded.
- [x] A human-applied Manual SysConfig Request is complete, and generated files remain untouched.
- [x] Source defects, migration risks, gaps, and unmeasured claims are separated and labeled.
- [x] Source, host/unit, MSPM0 compile, bench, and hardware tests are specified with honest status.
- [x] Every claim uses `Verified fact`, `Engineering inference`, or `Unverified recommendation` as appropriate.
- [x] Every target snippet is labeled `Uncompiled target snippet` unless actual compilation evidence is included.

Migration readiness remains `Not ready`. Critical blockers are the missing target project/resource allocation, missing TB6600 and motor electrical/timing evidence, unresolved motion/timing API semantics, confirmed source defects, and absence of a current-source MSPM0 compile or hardware validation.
