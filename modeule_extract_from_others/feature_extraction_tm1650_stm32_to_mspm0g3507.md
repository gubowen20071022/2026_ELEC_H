# Feature Extraction: TM1650 Digital-Tube Display - STM32 to MSPM0G3507

- Extraction date: 2026-07-23
- Source project: STM32F103C8T6 TM1650 debug example
- Verified source root: `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码`
- Source MCU/framework: STM32F103C8 / STM32F10x Standard Peripheral Library (SPL), with a conflicting high-density startup file
- Target MCU: MSPM0G3507
- Target project path: `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack`
- MSPM0 SDK evidence root: `D:\ti\mspm0_sdk_2_08_00_03\source`
- Migration readiness: Not ready

## 1. Feature Overview and Source Identity

The feature drives a four-position TM1650 digital-tube module through a GPIO-bit-banged, I2C-like two-wire bus. The active example initializes that bus and USART1, then continuously programs display control and writes the digits `1`, `0`, `4` with the eighth segment set, and `3`. The extraction covers the reusable TM1650 display driver and its bus behavior. The proposed target scope is driver-only: it must not automatically add display behavior to `RaceController` or another application module.

| Claim | Evidence file | Exact identifier/value | Classification |
|---|---|---|---|
| Active feature entry and visible behavior | `user\main.c`; `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\main.c` | `IIC_Init()`, `USART_Config()`, then an infinite loop calling `TM1650_SetDisplay(3, 8, 1)` and four `TM1650_SetNumber` calls | Verified fact |
| Feature implementation and public interface | `user\tm1650.c`, `user\tm1650.h`; verified absolute paths under the source root | `IIC_*`, `TM1650_Write`, `TM1650_SetDisplay`, `TM1650_SetNumber` | Verified fact |
| The bus is software-generated with GPIO rather than the STM32 I2C peripheral | `user\tm1650.c`; verified absolute path under the source root | `IIC_Start`, `IIC_Stop`, `IIC_SendByte`, `IIC_WaitAck`, `SDA_OUT_MODE`, `SDA_IN_MODE` directly operate GPIO | Verified fact |
| Source device selected by the Keil project | `project\template.uvprojx`; `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\template.uvprojx` | `<Device>STM32F103C8</Device>`; defines `STM32F10X_MD ,USE_STDPERIPH_DRIVER` | Verified fact |
| Source framework and compiler | `project\template.uvprojx`; verified absolute path under the source root | SPL include/source paths; `ARMCC` V5.06 update 6 build 750 | Verified fact |
| Source identity conflict | `project\template.uvprojx`; verified absolute path under the source root | Medium-density device/define (`STM32F103C8`, `STM32F10X_MD`) but build input `startup_stm32f10x_hd.s` | Verified fact |
| Existing source build evidence | `project\Objects\template.build_log.htm`; verified absolute path under the source root | `Program Size: Code=3932 RO-data=336 RW-data=44 ZI-data=1028`; `0 Error(s), 14 Warning(s)` | Verified fact |
| Existing link evidence for the TM1650 feature | `project\Listings\template.map`; verified absolute path under the source root | `main.o` references `IIC_Init`, `TM1650_SetDisplay`, and `TM1650_SetNumber`; `tm1650.o` is linked | Verified fact |
| Current extraction did not freshly rebuild the STM32 project | No compiler invocation or new build artifact was produced during extraction | Existing log is historical only | Verified fact |
| Driver-only target scope | Prior confirmed user direction associated with the supplied target project | Reusable driver API; no automatic `RaceController` integration | Verified fact |

## 2. Hardware Requirements and Peripheral Mapping

The module document is a one-page external PDF at `D:\desktop\ti_msp3507_motor\数码管模块\数码管模块资料\数码管模块资料.pdf`. It identifies VCC, GND, SCL, and SDA; permits 3.3 V or 5 V operation; and gives 7-bit base addresses `0x24` for the control register and `0x34` for display digits. The source driver passes left-shifted write-address bytes on the wire (`0x48`, `0x68`, `0x6A`, `0x6C`, `0x6E`).

| Source resource | Source configuration | Required behavior | MSPM0G3507 candidate | Classification | Resource status |
|---|---|---|---|---|---|
| SCL pin | `IIC_SCL_PORT=GPIOB`, `IIC_SCL_PIN=GPIO_Pin_6`, `IIC_SCL_CLK=RCC_APB2Periph_GPIOB` in `user\tm1650.h` | Generate clock edges; idle high; do not drive high against another device | PB2 as a dedicated GPIO SCL candidate, subject to board and SysConfig confirmation | Unverified recommendation | Unresolved |
| SDA pin | `IIC_SDA_PORT=GPIOB`, `IIC_SDA_PIN=GPIO_Pin_7`, `IIC_SDA_CLK=RCC_APB2Periph_GPIOB` in `user\tm1650.h` | Bidirectional data/ACK; idle high; drive low and release high | PB3 as a dedicated GPIO SDA candidate, subject to board and SysConfig confirmation | Unverified recommendation | Unresolved |
| Source PB6/PB7 pair | Both pins are initialized as `GPIO_Mode_Out_PP`; SDA temporarily changes to `GPIO_Mode_IPU` | Preserve logical SCL/SDA behavior, not the unsafe push-pull electrical implementation | Do not reuse target PB6/PB7 | Engineering inference | Conflict |
| Target PB6/PB7 | `empty.syscfg` assigns UART1 RX to PB7 and TX to PB6; generated `GPIO_UART_1_RX_PIN=DL_GPIO_PIN_7`, `GPIO_UART_1_TX_PIN=DL_GPIO_PIN_6` | Motor UART ownership must remain unchanged | None | Verified fact | Conflict |
| Target PA0/PA1 software bus | Generated `I2C_SDA_PIN=DL_GPIO_PIN_0`, `I2C_SCL_PIN=DL_GPIO_PIN_1`; `bsp_port_config.h` assigns this bus to MPU6050 and YbImu | Existing sensor-bus timing and ownership must remain unchanged | Separate TM1650 bus is preferred | Verified fact | Conflict |
| Target PA15/PA16 hardware I2C | Generated I2C1 SCL is PA15 and SDA is PA16 at 400000 Hz; target config owns it as OLED I2C | Existing OLED bus ownership must remain unchanged unless a separately reviewed shared-bus design is approved | Separate TM1650 bus is preferred | Verified fact | Conflict |
| TM1650 supply | External PDF says working voltage is 3.3 V or 5 V | Logic levels must remain compatible with MSPM0G3507; common ground required | Power the module and pull-ups from 3.3 V | Unverified recommendation | Unresolved |
| Bus pull-ups | Source changes SDA to internal pull-up input; external module schematic and fitted pull-up values are not identified | SCL/SDA must rise to 3.3 V within the selected bit period without exceeding pin limits | External pull-ups to 3.3 V; values selected after capacitance/rise-time measurement | Unverified recommendation | Gap |
| Source GPIO drive | `GPIO_Speed_50MHz`, `GPIO_Mode_Out_PP` for both pins | Target must implement open-drain semantics by driving low and releasing high | Input-enabled GPIO with output latch low; `DL_GPIO_enableOutput` to pull low and `DL_GPIO_disableOutput` to release | Unverified recommendation | Unresolved |
| Source core clock | `SYSCLK_FREQ_72MHz` in `system_stm32f10x.c` | Only contextual: source bit timing contains no explicit delay and is therefore CPU/compiler/GPIO-call dependent | Use the target `bsp_port_delay_us()` abstraction with a measured half-period | Unverified recommendation | Unresolved |
| Interrupts | No TM1650 ISR is called or referenced; operations run synchronously from `main` | Blocking foreground transaction is sufficient if scheduled outside timing-critical control paths | No interrupt requested | Engineering inference | Available |
| DMA | No TM1650 DMA path exists | No DMA required for a GPIO-bit-banged bus | No DMA requested | Engineering inference | Available |
| Timer | No timer is used by the source TM1650 feature | A bounded microsecond delay source is required after redesign | Reuse target `bsp_port_delay_us()` after timing verification; do not allocate a new timer initially | Unverified recommendation | Unresolved |
| Static feature data | Two 10-byte `u8` segment tables; map lists `s_7number` and `s_8number` | Preserve 20 bytes of segment data, preferably as read-only target data | `static const uint8_t` tables | Unverified recommendation | Available |
| Optional source debug UART | `TM1650_SetNumber` calls `printf`; USART1 is configured at 115200 baud on PA9/PA10 | Debug output must not be part of the reusable display driver | Remove unconditional `printf`; optional application-side logging only | Unverified recommendation | Available |

## 3. Code, Build Inputs, and Required Assets

```text
调试代码/
+-- user/
|   +-- main.c                    # Active initialization and infinite refresh loop
|   +-- tm1650.h                  # Pins, GPIO macros, and public signatures
|   +-- tm1650.c                  # Software bus, segment tables, TM1650 operations
|   +-- usart.h                   # USART_Config and stdio retarget declarations
|   +-- usart.c                   # USART1 setup and fputc used by driver printf
|   +-- stm32f10x_conf.h          # SPL configuration header
+-- project/
|   +-- template.uvprojx          # Device, compiler, defines, include paths, build inputs
|   +-- Objects/
|   |   +-- template.build_log.htm # Existing historical build result
|   +-- Listings/
|       +-- template.map          # Link/call/resource evidence
+-- Libraries/
    +-- CMSIS/CM3/DeviceSupport/ST/STM32F10x/
    |   +-- stm32f10x.h
    |   +-- system_stm32f10x.c
    |   +-- startup/arm/startup_stm32f10x_hd.s
    +-- STM32F10x_StdPeriph_Driver/
        +-- inc/stm32f10x_gpio.h
        +-- inc/stm32f10x_rcc.h
        +-- src/stm32f10x_gpio.c
        +-- src/stm32f10x_rcc.c
```

| File role | Source-relative path | Verified absolute path | Exact identifiers or build evidence | Classification |
|---|---|---|---|---|
| Feature header | `user\tm1650.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.h` | `IIC_SCL_*`, `IIC_SDA_*`, all public signatures | Verified fact |
| Feature implementation | `user\tm1650.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.c` | Bus functions, segment tables, display APIs | Verified fact |
| Application integration | `user\main.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\main.c` | `main`, active call order and refresh loop | Verified fact |
| Debug dependency | `user\usart.h`, `user\usart.c` | Verified absolute paths under the source root | `USART_Config`, `fputc`, USART1 at 115200 baud | Verified fact |
| SPL configuration | `user\stm32f10x_conf.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\stm32f10x_conf.h` | SPL header selection used with `USE_STDPERIPH_DRIVER` | Verified fact |
| Keil build input | `project\template.uvprojx` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\template.uvprojx` | Device, compiler, defines, includes, startup and source entries | Verified fact |
| Existing build evidence | `project\Objects\template.build_log.htm` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\Objects\template.build_log.htm` | ARMCC 5.06 update 6; 0 errors, 14 warnings | Verified fact |
| Link evidence | `project\Listings\template.map` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\Listings\template.map` | `tm1650.o` symbols, calls, and static data | Verified fact |
| CMSIS device/clock/startup | `Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\...` | Verified absolute paths listed in the manifest below | STM32 types, 72 MHz setup, and conflicting HD startup input | Verified fact |
| SPL GPIO/RCC implementation | `Libraries\STM32F10x_StdPeriph_Driver\inc\` and `Libraries\STM32F10x_StdPeriph_Driver\src\` GPIO/RCC files | Verified absolute paths listed in the manifest below | Exact GPIO and clock functions referenced by `tm1650.o` | Verified fact |
| Hardware reference | External to source root | `D:\desktop\ti_msp3507_motor\数码管模块\数码管模块资料\数码管模块资料.pdf` | One-page TM1650 module connection/address document | Verified fact |

### Required Source-Asset Loading Manifest

Every listed asset was loaded and was readable at extraction time. SHA-256 values identify the exact checkout content.

| Required file | Relative path | Verified absolute path | Exact purpose | Size/identifier | Load/read status | Appendix disposition |
|---|---|---|---|---|---|---|
| `tm1650.h` | `user\tm1650.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.h` | Pin macros and public interface | 1468 bytes; SHA-256 `5f1ffc35fa258e79314b88b0b2ab93294b4d80503bb51f03f5776a421889171e` | Loaded and readable | Referenced by verified absolute path |
| `tm1650.c` | `user\tm1650.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.c` | Complete software-bus and TM1650 implementation | 7867 bytes; SHA-256 `1b2bbd9d9e48a68528e9424a9d9461165937a6f551ceac6c22f4442632d25877` | Loaded and readable | Referenced by verified absolute path |
| `main.c` | `user\main.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\main.c` | Active integration and call order | 432 bytes; SHA-256 `1e0c30fe9baabfddf91e0e3b0e8b1844b4d4cf5af093c7a6b4ddb437385552ab` | Loaded and readable | Referenced by verified absolute path |
| `usart.h` | `user\usart.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\usart.h` | Debug dependency declarations | 398 bytes; SHA-256 `eb1a21b3b3fab70d808d70c8b2ee70d516667976f5734884f014f3d7afd172db` | Loaded and readable | Referenced by verified absolute path |
| `usart.c` | `user\usart.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\usart.c` | USART1 initialization and blocking `fputc` | 2610 bytes; SHA-256 `36d95d2d5e0977c3256bfe2baf9706a6d1ed0356819071e019a8f840697b5155` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_conf.h` | `user\stm32f10x_conf.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\stm32f10x_conf.h` | SPL configuration dependency | 3259 bytes; SHA-256 `d5f06afeb57a339fd877ec6bd7f75bd8a940a38108ce69ed3cb591caa4cd0620` | Loaded and readable | Referenced by verified absolute path |
| `template.uvprojx` | `project\template.uvprojx` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\template.uvprojx` | Exact source identity and build inputs | 21085 bytes; SHA-256 `db6632e7d118909e5730d5faa945d510b57220bad94143013d90a3348767f5ac` | Loaded and readable | Referenced by verified absolute path |
| `template.build_log.htm` | `project\Objects\template.build_log.htm` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\Objects\template.build_log.htm` | Historical compiler result | 4157 bytes; SHA-256 `e84539906afdb0bf57f7c4b16d02a898c5f846f28b0a083c904d42818068865d` | Loaded and readable | Referenced by verified absolute path |
| `template.map` | `project\Listings\template.map` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\Listings\template.map` | Link, call, dead-strip, and data evidence | 119132 bytes; SHA-256 `4a355f101880a434e34ebfd2ad6df90c103ddeb54c6ee619d3c27bf31b150c68` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x.h` | `Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\stm32f10x.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\stm32f10x.h` | Device types and constants consumed by feature headers | 633941 bytes; SHA-256 `4ee722d262c1e7d7505d7dc7eeb8ccaaf67158b51ee4bc177397cd64e74e1b3a` | Loaded and readable | Referenced by verified absolute path |
| `system_stm32f10x.c` | `Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\system_stm32f10x.c` | Source clock context | 36557 bytes; SHA-256 `45f52950f5fc6509920fb26d1362e8457907c2d62fa455cbe3c6ce6daa974a76` | Loaded and readable | Referenced by verified absolute path |
| `startup_stm32f10x_hd.s` | `Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\CMSIS\CM3\DeviceSupport\ST\STM32F10x\startup\arm\startup_stm32f10x_hd.s` | Conflicting startup build input | 15503 bytes; SHA-256 `1ad6e0a965254d4cd1a6cc289011214c8d3f1468d77e9ad1f235d80792cda2fc` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_gpio.h` | `Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_gpio.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_gpio.h` | GPIO modes and exact SPL declarations | 20175 bytes; SHA-256 `ef945fe7b2e4a8f3bf8fa22d44274085444dec80424f91606a1467ea4e69626f` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_gpio.c` | `Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_gpio.c` | GPIO implementation referenced by `tm1650.o` | 23221 bytes; SHA-256 `8255650b583b2bab2c320e0974309a6ccf26f661e7ad1b54282c0f0e2b9a1acf` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_rcc.h` | `Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_rcc.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\STM32F10x_StdPeriph_Driver\inc\stm32f10x_rcc.h` | RCC declaration used by initialization | 30452 bytes; SHA-256 `894e140a70b0cdc94e4e96c5011def9dca5a103752783c3bb7cab538fc426f9e` | Loaded and readable | Referenced by verified absolute path |
| `stm32f10x_rcc.c` | `Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_rcc.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\Libraries\STM32F10x_StdPeriph_Driver\src\stm32f10x_rcc.c` | RCC implementation referenced by `tm1650.o` | 51271 bytes; SHA-256 `f23bbc9b83e44e69f5dc34f072867f0087a3eb0452034ab09c363088d2354cd9` | Loaded and readable | Referenced by verified absolute path |
| TM1650 module PDF | Not identified (external to source root) | `D:\desktop\ti_msp3507_motor\数码管模块\数码管模块资料\数码管模块资料.pdf` | Electrical pins, supported supply, and address bases | 92960 bytes; 1 page; SHA-256 `942d3849f95a8d3fe5a2dbdb31b4ee01edacca002129cac17797f832bb34483b` | Loaded and readable | Referenced by verified absolute path |

## 4. Interfaces, State, and Execution Context

| Kind | Exact source identifier/signature | Inputs/outputs and status semantics | State/buffer ownership | Execution context and callers | Evidence | Classification |
|---|---|---|---|---|---|---|
| API | `void IIC_Init(void);` | No return status; enables GPIOB, configures pins, emits STOP | GPIO bus state; no stored context | Foreground; called by `main` and `IIC_CheckDevice`; blocking | `user\tm1650.h`, `user\tm1650.c`, `user\main.c`; verified absolute paths under source root | Verified fact |
| API | `void IIC_Start(void);` | Emits START; no status | GPIO bus state | Foreground; called by `TM1650_Write` and `IIC_CheckDevice`; blocking | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `void IIC_Stop(void);` | Emits STOP; no status | GPIO bus state | Foreground; called by initialization, write, and probe; blocking | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `void IIC_SendByte(uint8_t ucByte);` | Sends eight bits MSB first; no ACK/status | Mutates only parameter and bus state | Foreground; blocking | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `uint8_t IIC_ReadByte(void);` | Returns one byte and always sends a master ACK afterward | Local `value`; bus state | Foreground; no active caller in the linked example; dead-stripped with unused paths | `user\tm1650.h`, `user\tm1650.c`, `project\Listings\template.map` | Verified fact |
| API | `uint8_t IIC_WaitAck(void);` | Returns `0` for ACK and `1` for no response after one sample | Local `result`; bus state | Foreground; called after the address byte by write/probe; blocking but no wait loop | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `void IIC_Ack(void);` | Drives a master ACK; no return status | GPIO bus state | Foreground; used after reads and incorrectly after a write data byte | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `void IIC_NAck(void);` | Drives a master NACK; no return status | GPIO bus state | Foreground; no active linked caller; dead-stripped | `user\tm1650.h`, `user\tm1650.c`, `project\Listings\template.map` | Verified fact |
| API | `uint8_t IIC_CheckDevice(uint8_t address);` | Input is already shifted address plus R/W bit; returns `0` ACK, `1` no response | Reinitializes bus; no persistent state | Foreground; no active linked caller; dead-stripped | `user\tm1650.h`, `user\tm1650.c`, `project\Listings\template.map` | Verified fact |
| API | `void TM1650_Write(u8 addr, u8 data);` | Writes an address byte and one data byte; ignores address ACK result and returns no status | Bus state only | Foreground; called by both display APIs; blocking | `user\tm1650.h`, `user\tm1650.c` | Verified fact |
| API | `void TM1650_SetDisplay(u8 brightness, u8 mode, u8 state);` | Controls brightness, 7/8-segment mode, and on/off; no validation/status | No persistent state | Foreground; called continuously from `main`; blocking through write | `user\tm1650.h`, `user\tm1650.c`, `user\main.c` | Verified fact |
| API | `void TM1650_SetNumber(u8 index, u8 mode, u8 num);` | Selects position and segment table; prints and writes; no validation/status | Reads static tables | Foreground; called continuously from `main`; blocking through `printf` and write | `user\tm1650.h`, `user\tm1650.c`, `user\main.c`, `user\usart.c` | Verified fact |
| Local helper | `static void SDA_OUT_MODE(void);`, `static void SDA_IN_MODE(void);` | Switch SDA between 50 MHz push-pull output and pull-up input | GPIO pin configuration | Foreground inside bus operations | `user\tm1650.c` | Verified fact |
| Static data | `static u8 s_7number[10]`, `static u8 s_8number[10]` | Decimal digit-to-segment lookup; mutable because not `const` | Private static lifetime; 20 bytes total | Read by `TM1650_SetNumber` | `user\tm1650.c`, `project\Listings\template.map` | Verified fact |
| Application entry | `int main()` | Never returns; no status propagation | Owns initialization and infinite refresh policy | Bare-metal foreground | `user\main.c` | Verified fact |
| ISR | Not identified for TM1650 | No feature-specific interrupt/status semantics | Not identified | Feature executes outside ISR; USART1 has an unrelated RX ISR | `user\main.c`, `user\tm1650.c`, `user\usart.c`, link map | Verified fact |

The source has no locking. A target transaction must therefore either be owned by one execution context or protected against concurrent calls. This is an engineering requirement, not verified source behavior.

## 5. Behavior and Portability Classification

The exact source write transaction is `START -> address byte -> sample slave ACK once -> data byte -> master-generated ACK -> STOP`. The correct write-side behavior should instead sample the slave ACK after both the address and data bytes. The target implementation must also add explicit edge delays, bounded failure handling, and open-drain semantics.

| Source unit | Exact source role and behavior | Dependencies and constraints | Portability classification | Reason and evidence |
|---|---|---|---|---|
| `s_7number`, `s_8number` | Map digits 0-9 to 7-segment or 8-segment bytes | Assumes segment bit mapping of the module; `u8` type comes from STM32 header | Portable | Exact tables in `user\tm1650.c`; Verified fact |
| `TM1650_SetDisplay` | Writes `0x48`; for state on, emits `brightness*16+5` in mode 7 or `brightness*16+1` in mode 8; off emits `0x00` | Wire-format address and unchecked 8-bit parameters | Portable | Control arithmetic is target-independent, but validation must be added; Verified fact and Engineering inference |
| `TM1650_SetNumber` address selection | Maps index 1-4 to `0x68`, `0x6A`, `0x6C`, `0x6E` | Wire-format address bytes; invalid index leaves zero | Portable | Exact mapping in `user\tm1650.c`; invalid-input handling requires redesign; Verified fact |
| `IIC_Start`, `IIC_Stop`, `IIC_SendByte`, `IIC_WaitAck` | Bit-bang bus transitions by SPL GPIO calls | STM32 GPIO APIs, push-pull behavior, compiler-dependent timing, no clock-stretch handling | Redesign required | Mechanical API replacement would preserve electrical/timing defects; source paths and exact functions are Verified fact |
| `SDA_OUT_MODE`, `SDA_IN_MODE` | Reconfigure SDA for output or ACK/read input | STM32 `GPIO_Init`; output is push-pull and input uses internal pull-up | Redesign required | Target should drive low/release high without repeated pinmux reinitialization; Engineering inference |
| `TM1650_Write` | Emits a two-byte transaction | Address ACK ignored; data ACK is not sampled; no error return/retry/recovery | Redesign required | Exact sequence in `user\tm1650.c`; Verified fact |
| `IIC_CheckDevice` | Reinitializes bus and probes one shifted address | Destructive reinitialization; single ACK sample; no timeout | Port required | Probe concept is portable, GPIO binding is not; Verified fact |
| `IIC_ReadByte`, `IIC_Ack`, `IIC_NAck` | Generic read-side primitives, unused by active display flow | Software bus and ACK sequencing | Port required | Not required by the observed write-only TM1650 path; map dead-strips read/NACK/probe; Verified fact |
| `printf` inside `TM1650_SetNumber` | Prints selected address and data for every digit write | USART1 initialization and blocking TX polling | Redesign required | Driver-level unconditional logging changes timing and floods UART in the infinite loop; Verified fact and Engineering inference |
| `main` refresh loop | Rewrites identical display state and four digits without delay | Bare-metal foreground; never yields | Redesign required | Target driver-only scope excludes application integration; repeated writes are not required to retain static display contents; Engineering inference |
| No timeout/recovery/concurrency policy | Failure cannot be reported or recovered | Bus faults or concurrent callers can corrupt a transaction | Redesign required | No such path or state exists in feature sources; Verified fact |

## 6. Configuration Parameters

| Exact identifier | Default/value | Units and range | Owner/source | Behavioral effect | Evidence | Classification |
|---|---|---|---|---|---|---|
| `IIC_SCL_CLK` | `RCC_APB2Periph_GPIOB` | STM32 RCC bit | `user\tm1650.h` | Enables source SCL port clock | `user\tm1650.h`; verified absolute path | Verified fact |
| `IIC_SCL_PORT` / `IIC_SCL_PIN` | `GPIOB` / `GPIO_Pin_6` | PB6 | `user\tm1650.h` | Source SCL line | `user\tm1650.h` | Verified fact |
| `IIC_SDA_CLK` | `RCC_APB2Periph_GPIOB` | STM32 RCC bit | `user\tm1650.h` | Enables source SDA port clock | `user\tm1650.h` | Verified fact |
| `IIC_SDA_PORT` / `IIC_SDA_PIN` | `GPIOB` / `GPIO_Pin_7` | PB7 | `user\tm1650.h` | Source SDA line | `user\tm1650.h` | Verified fact |
| `GPIO_Speed_50MHz` | 50 MHz output speed selection | STM32 GPIO configuration enum | `IIC_Init`, `SDA_OUT_MODE` | Configures source output driver speed, not bus bitrate | `user\tm1650.c`, SPL GPIO header | Verified fact |
| `GPIO_Mode_Out_PP` | Push-pull output | STM32 GPIO mode | `IIC_Init`, `SDA_OUT_MODE` | Drives both high and low | `user\tm1650.c`, SPL GPIO header | Verified fact |
| `GPIO_Mode_IPU` | Input with internal pull-up | STM32 GPIO mode | `SDA_IN_MODE` | Releases/samples SDA during ACK/read | `user\tm1650.c`, SPL GPIO header | Verified fact |
| Control write address | `0x48` | 8-bit on-wire write address; equivalent 7-bit `0x24` | `TM1650_SetDisplay` | Selects display control register | `user\tm1650.c`; external module PDF | Verified fact |
| Digit write addresses | `0x68`, `0x6A`, `0x6C`, `0x6E` | 8-bit on-wire write addresses; 7-bit `0x34`-`0x37` | `TM1650_SetNumber` | Selects positions 1-4 | `user\tm1650.c`; external module PDF gives base `0x34` | Verified fact |
| `brightness` | Example value `3`; source comment says levels 1-8 | Unitless; validation absent | `TM1650_SetDisplay` / `main` | Occupies upper control bits via multiplication by 16 | `user\tm1650.c`, `user\main.c` | Verified fact |
| `mode` | `7` or `8`; example display control uses `8` | Segment-mode selector; other values not handled | Display APIs | Chooses control encoding and segment table | `user\tm1650.c`, `user\main.c` | Verified fact |
| `state` | `0` off; nonzero on; example `1` | Boolean-like `u8` | `TM1650_SetDisplay` | Writes `0x00` when false, otherwise mode-specific control | `user\tm1650.c` | Verified fact |
| `index` | `1`-`4` | Display position; no validation | `TM1650_SetNumber` | Maps to four digit addresses | `user\tm1650.c` | Verified fact |
| `num` | Intended `0`-`9` | Table index; no validation | `TM1650_SetNumber` | Selects segment byte | Arrays have 10 elements in `user\tm1650.c` | Verified fact |
| `s_7number` | `{0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F}` | 10 bytes for digits 0-9 | `user\tm1650.c` | 7-segment encodings | `user\tm1650.c` | Verified fact |
| `s_8number` | `{0xBF,0x86,0xDB,0xCF,0xE6,0xED,0xFD,0x87,0xFF,0xEF}` | 10 bytes for digits 0-9 | `user\tm1650.c` | Same digit encodings with bit 7 set | `user\tm1650.c` | Verified fact |
| ACK result convention | `0` ACK, `1` no response | `uint8_t` | `IIC_WaitAck`, `IIC_CheckDevice` | Reports one sampled ACK only | `user\tm1650.c` | Verified fact |
| Bus edge delay | Not identified | Time; no source default or verified range | Software bus | Bus speed depends on execution timing | No delay call exists in `user\tm1650.c` | Verified fact |
| Timeout | Not identified | Time | Software bus | No bounded wait/recovery policy | No timeout identifier exists in feature source | Verified fact |
| Retry count | Not identified | Count | Software bus | A failed ACK is not retried | No retry identifier exists in feature source | Verified fact |
| Proposed `BSP_TM1650_I2C_HALF_PERIOD_US` | Not identified | Microseconds; must be selected from timing measurement | Target port configuration | Controls redesigned software-bus rate | Target choice has not been implemented or measured | Unverified recommendation |

## 7. MSPM0G3507 Integration Blueprint

All paths and resource choices below remain proposals. The target implementation should expose only the reusable driver and its port layer; it should not add display calls to `RaceController`.

### Suggested Target-Compatible Layering

| Suggested layer/path | Responsibility | Source units mapped here | Classification | Confidence |
|---|---|---|---|---|
| `BSP/Drivers/TM1650/tm1650.h` and `BSP/Drivers/TM1650/tm1650.c` | Public display API, address/control encoding, argument validation, checked status model, segment tables | `TM1650_Write`, `TM1650_SetDisplay`, `TM1650_SetNumber`, `s_7number`, `s_8number` | Unverified recommendation | High |
| `BSP/Port/MSPM0/bsp_port_tm1650.h` and `BSP/Port/MSPM0/bsp_port_tm1650.c` | Open-drain line control, byte transaction, ACK sampling, delays, timeout, and bus recovery | `IIC_Init`, `IIC_Start`, `IIC_Stop`, `IIC_SendByte`, `IIC_WaitAck`, direction helpers | Unverified recommendation | High |
| `BSP/Port/MSPM0/bsp_port_config.h` | Centralized generated-symbol aliases, selected pins, half-period, retry/timeout policy | Source pin and timing macros | Unverified recommendation | High |
| No `BSP/Portable/RaceController` change | Keep feature driver-only until a separate application integration request exists | Source `main` refresh policy is intentionally not mapped | Verified fact | High |

### STM32-to-DriverLib Mapping

The exact SDK evidence file for all DriverLib identifiers below is `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h`. The declarations were read in the live SDK. API existence does not confirm PB2/PB3 pin routing or generated names.

| Source operation | Required semantics | MSPM0 proposal | Exact SDK evidence path/identifier | Classification | Confidence |
|---|---|---|---|---|---|
| `GPIO_Init(... GPIO_Mode_Out_PP)` | Initialize a GPIO-capable pin, but replace push-pull-high behavior | Human configures pins; port initializes input capability and controls output enable for open-drain behavior | `ti\driverlib\dl_gpio.h`: `DL_GPIO_initDigitalInput(uint32_t pincmIndex)` | Unverified recommendation | High |
| `IIC_SCL_0()` / `IIC_SDA_0()` | Actively pull line low | Clear output latch, then enable output | `ti\driverlib\dl_gpio.h`: `DL_GPIO_clearPins(GPIO_Regs*, uint32_t)`, `DL_GPIO_enableOutput(GPIO_Regs*, uint32_t)` | Unverified recommendation | High |
| `IIC_SCL_1()` / `IIC_SDA_1()` | Release line so pull-up makes it high; never actively drive high | Disable output on the selected line | `ti\driverlib\dl_gpio.h`: `DL_GPIO_disableOutput(GPIO_Regs*, uint32_t)` | Unverified recommendation | High |
| `IIC_SDA_READ()` | Sample current SDA logic level | Read selected GPIO input bit | `ti\driverlib\dl_gpio.h`: `DL_GPIO_readPins(GPIO_Regs*, uint32_t)` | Unverified recommendation | High |
| Source pin bit constants | Address a specific GPIO bit | Candidate masks for GPIO bit 2 and bit 3, only after port/pin confirmation | `ti\driverlib\dl_gpio.h`: `DL_GPIO_PIN_2`, `DL_GPIO_PIN_3` | Unverified recommendation | Medium |
| `RCC_APB2PeriphClockCmd` | Ensure GPIO/power and pinmux initialization precede bus use | Rely on human-applied SysConfig plus existing `SYSCFG_DL_init()`; no direct RCC translation | Target `empty.syscfg` and generated `Debug\syscfg\ti_msp_dl_config.c`; exact new generated identifiers do not yet exist | Unverified recommendation | Medium |
| Implicit instruction/GPIO timing | Provide deterministic setup/high/low times | Call target `bsp_port_delay_us(uint32_t us)` between transitions after choosing and measuring a half-period | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\BSP\Port\MSPM0\bsp_port_delay.h`: `bsp_port_delay_us` | Unverified recommendation | Medium |
| Address/data ACK handling | Sample slave ACK after each transmitted byte | Release SDA, raise SCL after delay, read SDA, then lower SCL; return bounded status | GPIO identifiers above; timeout/status API remains a target design decision | Unverified recommendation | High |
| Bus recovery absent in source | Recover a stuck-low SDA without indefinite blocking | If SDA is low at initialization/failure, issue up to nine released-high SCL pulses, then STOP; report failure if still low | GPIO identifiers above; recovery count is a protocol proposal, not source behavior | Unverified recommendation | Medium |

### Target Resource and Conflict Check

| Target resource or requirement | Existing owner/configuration | Proposed use | Conflict/status | Evidence and required decision |
|---|---|---|---|---|
| PB6/PB7 | `UART_1` / UART1 motor link; RX PB7, TX PB6; DMA_CH0 for TX | None | Conflict | `empty.syscfg` lines assigning PB7/PB6 and generated `Debug\syscfg\ti_msp_dl_config.h`; retain current UART ownership |
| PA0/PA1 | MPU6050 and YbImu shared software-I2C port | None | Conflict | `empty.syscfg`, generated config, `BSP\Port\MSPM0\bsp_port_config.h`; do not add TM1650 traffic |
| PA15/PA16 and I2C1 | OLED hardware-I2C at 400000 Hz | None by default | Conflict | Generated `GPIO_I2C_1_SCL_PIN=DL_GPIO_PIN_15`, `GPIO_I2C_1_SDA_PIN=DL_GPIO_PIN_16`; shared-bus alternative requires separate review |
| PB2 | No exact PB2 assignment or generated TM1650 symbol was found in the checked target configuration | Candidate TM1650 SCL | Unresolved | Confirm board header routing and electrical availability, then apply SysConfig manually; absence from current configuration is not hardware proof |
| PB3 | No exact PB3 assignment or generated TM1650 symbol was found in the checked target configuration | Candidate TM1650 SDA | Unresolved | Confirm board header routing and electrical availability, then apply SysConfig manually; absence from current configuration is not hardware proof |
| GPIO port/pin generated names | No TM1650 instance exists | New `TM1650_GPIO` group and generated SCL/SDA symbols | Unresolved | Human must choose names and regenerate in CCS/SysConfig; extraction must not do so |
| Timing source | Existing `bsp_port_delay_us` based on SysTick and a hard-coded 32 MHz conversion | Software-bus edge delay | Unresolved | Reuse only after confirming current clock/SysTick behavior and measuring SCL high/low periods |
| Interrupt/DMA | Existing target resources are used by other modules | None | Available | TM1650 foreground driver requests neither IRQ nor DMA |
| Bus ownership/concurrency | No TM1650 owner exists; target has time-critical control code | Serialize complete display transactions outside ISR/control-critical paths | Unresolved | Decide caller and critical-section policy before integration; driver-only work must not select an application owner |
| 3.3 V pull-ups and common ground | Not described by target source configuration | Required external wiring | Unresolved | Inspect module PCB or measure pull-ups; connect module VCC/pull-ups to 3.3 V and share ground |

### Manual SysConfig Request

These actions are for a human operator. Do not edit `empty.syscfg` or generated `ti_msp_dl_config.*` manually.

| Human SysConfig action | Required setting/behavior | Evidence basis | Unresolved choice or conflict |
|---|---|---|---|
| Add a GPIO group tentatively named `TM1650_GPIO` | Two independent digital GPIO pins, input path enabled, initial output disabled/high-impedance, no interrupt | Target open-drain-by-output-enable design and verified DriverLib APIs | Instance/group names must be confirmed before target code is written |
| Assign SCL | Candidate PB2; GPIO function; no interrupt; no internal pull-up relied upon | PB6/PB7, PA0/PA1, and PA15/PA16 have verified owners | PB2 physical routing and availability require board confirmation |
| Assign SDA | Candidate PB3; GPIO function; input readable; no interrupt; no internal pull-up relied upon | ACK sampling and open-drain behavior require bidirectional access | PB3 physical routing and availability require board confirmation |
| Preserve existing resources | Keep UART1 PB6/PB7, software-I2C PA0/PA1, I2C1 PA15/PA16, servo PB8/PB9, and buzzer PB24 unchanged | Current `empty.syscfg` and generated configuration | Any SysConfig conflict must be resolved by the human before generation |
| Generate target configuration in the IDE | Regenerate only after the human has made and reviewed the changes; record exact generated port, pin, and IOMUX macros | New target port code needs generated identifiers | Not performed during extraction; resulting names are not identified |
| Do not add IRQ, DMA, timer, or hardware-I2C instance for the initial software-bus design | Foreground GPIO bus using existing delay abstraction | Source uses no IRQ/DMA/timer and target already has a delay port | Hardware-I2C alternative remains outside this extraction scope |

### Initialization and Call Order

| Order | Exact call or integration action | Preconditions | Execution context | Failure/status handling | Classification |
|---|---|---|---|---|---|
| 1 | Human confirms PB2/PB3 wiring, 3.3 V power, common ground, and external pull-ups | Board/module inspection and electrical decision complete | Hardware setup | Stop if either line exceeds MSPM0 limits or is already owned | Unverified recommendation |
| 2 | Human applies the Manual SysConfig Request and regenerates configuration | Exact pins and group names confirmed | IDE/configuration time | Resolve all SysConfig conflicts before proceeding | Unverified recommendation |
| 3 | Existing target startup calls `SYSCFG_DL_init()` | Generated configuration matches reviewed choices | Main before driver use | Existing target startup policy applies | Verified fact |
| 4 | Initialize the proposed TM1650 port and compatibility `IIC_Init()` layer | Both lines released high; delay service available | Main/foreground | Detect stuck-low line; attempt bounded recovery; return or record explicit failure | Unverified recommendation |
| 5 | Optionally probe control address `0x24` through a checked API | Port initialized; 7-bit versus wire-byte convention fixed in the new API | Main/foreground | Distinguish address NACK, data NACK, bus stuck, and invalid argument | Unverified recommendation |
| 6 | Call target equivalents of `TM1650_SetDisplay` and `TM1650_SetNumber` only from the owning application | Initialization succeeded; arguments validated | Foreground, not ISR | Propagate checked transaction status; no driver `printf` | Unverified recommendation |
| 7 | Leave `RaceController` and periodic application behavior unchanged | Driver-only scope | Not applicable | Application integration requires a separate request | Verified fact |

No target code snippet is included. No target compilation has been performed.

## 8. Testing and Verification

| Verification level | Scenario and expected behavior | Method and exact inputs | Evidence/result | Status |
|---|---|---|---|---|
| Source behavior | Feature is included and called by `main` | Inspect `template.uvprojx`, `main.c`, and map references to `tm1650.o` | Exact paths and symbols recorded in sections 1 and 3 | Verified |
| Source behavior | Existing source project compilation | Inspect existing ARMCC build log | `0 Error(s), 14 Warning(s)`; historical artifact, not a fresh build | Verified |
| Source behavior | ACK and data-write sequence | Trace `TM1650_Write(0x48, data)` | Address ACK result discarded; master `IIC_Ack()` follows data instead of slave ACK sampling | Verified |
| Source behavior | Invalid index/digit and absent-device behavior | Static trace with index outside 1-4, `num>9`, or device disconnected | No runtime test; source shows zero address, out-of-bounds table access, and ignored NACK | Unverified |
| Host/unit | Encode digits 0-9 in both modes and map positions 1-4 | Compile portable target driver tests with `gcc -std=c11 -Wall -Wextra -Werror`; assert exact table/address bytes | Not run; target driver does not exist | Not run |
| Host/unit | Boundary validation | Inputs: brightness 0, 1, 8, 9; mode 6, 7, 8, 9; state 0/1; index 0-5; num 0-10 | Not run; expected status contract is unresolved | Not run |
| Host/unit | Transaction fault injection and recovery | Mock line port; inject address NACK, data NACK, SDA stuck low, and recovery after 1-9 clocks | Not run; port/test doubles do not exist | Not run |
| Host/unit | Concurrency policy | Interleave two caller attempts and verify complete transaction serialization or explicit busy result | Not run; ownership policy unresolved | Not run |
| MSPM0 compile | Driver and port compile against live target checkout | TI ARM Clang using target project and `@Debug/syscfg/device.opt` after human generation | Not run; no target source or generated symbols were created | Not run |
| Bench | Electrical idle and open-drain behavior | Power module at 3.3 V; oscilloscope SCL/SDA; acceptance: released high near 3.3 V, no actively driven high contention, rise time suitable for selected period | Not run | Not run |
| Bench | Protocol frame and timing | Logic analyzer: set display `(3,8,1)`, then digits 1/0/4/3; expect writes to 7-bit `0x24`, `0x34`-`0x37`, ACK after each byte, measured stable high/low periods | Not run | Not run |
| Hardware | Normal display output | MSPM0G3507 board plus TM1650 module; verify four positions and decimal/eighth-segment behavior | Not run | Not run |
| Hardware | Absent device and hot fault | Disconnect module or hold SDA low; expect bounded failure, no lockup, and successful recovery after fault removal | Not run | Not run |
| Hardware | Control-loop coexistence | Exercise display writes while motor, sensor, OLED, UART, servo, and buzzer modules run; acceptance: no missed deadlines or resource corruption | Not run | Not run |
| Hardware | Long-run stability | Repeated updates for at least 30 minutes while logging error counts at application level | Not run; duration is a proposed acceptance test | Not run |

## 9. Known Issues, Risks, and Gaps

| Type | Issue, risk, or gap | Evidence | Impact | Required decision/action | Classification |
|---|---|---|---|---|---|
| Source defect | Source SCL/SDA outputs use `GPIO_Mode_Out_PP` | `IIC_Init` and `SDA_OUT_MODE` in `user\tm1650.c` | Can electrically contend with a slave or another device pulling low | Redesign as drive-low/release-high open-drain semantics | Verified fact |
| Source defect | Address ACK is sampled but its result is ignored | `TM1650_Write` calls `IIC_WaitAck()` without using return value | Missing device is reported as apparent success | Add checked status propagation | Verified fact |
| Source defect | Data-byte ACK is not sampled; master generates `IIC_Ack()` | Exact `TM1650_Write` sequence | Cannot detect data rejection and violates normal write ACK direction | Replace with slave ACK sample | Verified fact |
| Source defect | No explicit bus delay | No delay call in `IIC_Start`, `IIC_Stop`, `IIC_SendByte`, or ACK paths | Bitrate/setup/hold time changes with clock, compiler, optimization, and GPIO implementation | Add measured target half-period and timing tests | Verified fact |
| Source defect | No timeout, retry, or stuck-bus recovery | No corresponding identifier/path in feature source | Faults cannot be classified or recovered robustly | Define bounded status and recovery policy | Verified fact |
| Source defect | Invalid `index` leaves `indexAddr=0` and still writes | `TM1650_SetNumber` | Unintended address-zero bus traffic | Validate 1-4 and return invalid-argument status | Verified fact |
| Source defect | Invalid `num` indexes outside 10-byte arrays | `s_7number[num]`, `s_8number[num]` | Undefined behavior and incorrect memory read | Validate 0-9 before lookup | Verified fact |
| Source defect | Invalid `mode` can suppress a control write or leave `numValue=0` and still write | Both display APIs | Silent unexpected behavior | Define and enforce mode enum/range | Verified fact |
| Source defect | Brightness arithmetic is unchecked | `brightness*16` assigned through an `u8` write parameter | Out-of-range values can wrap or set unintended control bits | Confirm TM1650 brightness encoding and validate accepted values | Verified fact |
| Source defect | `IIC_ReadByte` always sends ACK | `IIC_ReadByte` | Cannot correctly terminate a final read with NACK through that API | Omit unused read path or redesign with caller-selected ACK/NACK | Verified fact |
| Source defect | Driver prints on every digit update | `printf` in `TM1650_SetNumber`; blocking `fputc` in `user\usart.c` | UART flood, latency, and timing perturbation | Remove unconditional logging from driver | Verified fact |
| Source defect | `main` continuously rewrites unchanged display data with no delay | `while(1)` in `user\main.c` | Wastes CPU/bus bandwidth and continuously emits debug traffic | Update on change or at an application-selected bounded rate | Verified fact |
| Migration risk | Source device metadata conflicts with startup file | `STM32F103C8` and `STM32F10X_MD` versus `startup_stm32f10x_hd.s` in project | Weakens confidence in source build identity and unrelated ISR vector layout | Record conflict; do not copy startup/device configuration to target | Verified fact |
| Migration risk | PB6/PB7 are unavailable in the target | Target SysConfig and generated header assign them to UART1 | Direct pin-for-pin port would break motor UART | Select different verified pins | Verified fact |
| Migration risk | PB2/PB3 have not been confirmed | No exact current target configuration entries; prior proposal only | Port macros and wiring cannot yet be finalized | Human confirms board routing and applies SysConfig | Unverified recommendation |
| Migration risk | External pull-up presence/value is unknown | Module PDF does not provide fitted resistor values; target source cannot prove hardware | Rise time, current, and high level are unverified | Inspect PCB or measure resistance/rise time at 3.3 V | Engineering inference |
| Migration risk | Existing target microsecond delay assumes 32 MHz | `bsp_port_delay.c` multiplies by `32000000/1000000` | Clock drift/config changes alter bus timing | Confirm clock and measure waveform before acceptance | Verified fact |
| Migration risk | Error API contract is unresolved | Source public write/display APIs return `void` | Preserving signatures alone cannot report NACK/recovery failure | Choose checked API plus optional legacy wrappers before implementation | Engineering inference |
| Migration risk | Concurrent callers are not serialized | Source has no locking; target has multiple modules/control paths | Interleaved edges corrupt transactions or extend critical latency | Assign one foreground owner or add a bounded lock/critical section | Engineering inference |
| Extraction gap | Target generated TM1650 identifiers do not exist | No TM1650 instance in `empty.syscfg` or generated config | Target code cannot be compiled accurately yet | Human applies SysConfig, then migration workflow verifies exact names | Verified fact |
| Extraction gap | No fresh source build, MSPM0 compile, bench, or hardware run | Only historical source artifacts and static review are available | Runtime correctness is unproven | Execute section 8 tests during authorized migration | Verified fact |
| Extraction gap | Redistribution/license terms for the example-specific TM1650 files are not identified | No file-local license header in `user\tm1650.c` or `user\tm1650.h` | Reuse outside the user's project may require ownership review | Confirm provenance/license before external redistribution | Verified fact |

## 10. Appendix and Readiness Checklist

No source or target code is embedded verbatim in this handoff. The exact required assets are referenced by verified absolute paths and SHA-256 identifiers in section 3. This avoids altering or duplicating the source checkout while allowing a migration agent to reload every relevant implementation and evidence file.

| Appendix item | Exact identifier/scope | Source-relative path | Verified absolute path | Inclusion/reference status | Notes |
|---|---|---|---|---|---|
| TM1650 interface | Complete `user\tm1650.h` | `user\tm1650.h` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.h` | Referenced | Verified fact; hash in section 3 |
| TM1650 implementation | Complete `user\tm1650.c` | `user\tm1650.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\tm1650.c` | Referenced | Verified fact; hash in section 3 |
| Active example integration | Complete `main` and call sequence | `user\main.c` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\user\main.c` | Referenced | Verified fact; hash in section 3 |
| Debug dependency | `USART_Config`, `fputc`, USART1 ISR and transmit behavior | `user\usart.h`, `user\usart.c` | Verified absolute paths in section 3 | Referenced | Verified fact; debug dependency should not be migrated into driver |
| Build identity | Device, compiler, defines, file inputs | `project\template.uvprojx` | `D:\desktop\百度网盘\数码管模块\STM32驱动资料\STM32F103C8T6&GD32\STM32F103C8T6\调试代码\project\template.uvprojx` | Referenced | Verified fact; contains identity conflict |
| Source build/link evidence | Historical build result and exact linked symbols | `project\Objects\template.build_log.htm`, `project\Listings\template.map` | Verified absolute paths in section 3 | Referenced | Verified fact; not a fresh build |
| STM32 platform dependencies | CMSIS device/clock/startup and SPL GPIO/RCC files | `Libraries\...` paths listed in section 3 | Verified absolute paths in section 3 | Referenced | Verified fact; migration must replace rather than copy these bindings |
| TM1650 module document | One-page electrical/address reference | Not identified (external to source root) | `D:\desktop\ti_msp3507_motor\数码管模块\数码管模块资料\数码管模块资料.pdf` | Referenced | Verified fact; 92960 bytes, hash in section 3 |
| Live MSPM0 GPIO API evidence | `DL_GPIO_PIN_2`, `DL_GPIO_PIN_3`, `DL_GPIO_initDigitalInput`, `DL_GPIO_readPins`, `DL_GPIO_clearPins`, `DL_GPIO_enableOutput`, `DL_GPIO_disableOutput` | Not identified (external SDK) | `D:\ti\mspm0_sdk_2_08_00_03\source\ti\driverlib\dl_gpio.h` | Referenced | Verified fact; target snippets were not compiled |
| Target configuration evidence | Current pins, instances, and generated identifiers | Not identified (external target) | `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\empty.syscfg`; `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\Debug\syscfg\ti_msp_dl_config.h`; `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\Debug\syscfg\ti_msp_dl_config.c`; `C:\Users\Lenovo\workspace_ccstheia\EightWayTrack\BSP\Port\MSPM0\bsp_port_config.h` | Referenced | Verified fact; all files remained read-only |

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
- [x] Every target snippet is labeled `Uncompiled target snippet` unless actual compilation evidence is included.

Migration readiness remains **Not ready** because PB2/PB3 and external pull-ups are unconfirmed, exact generated target identifiers do not exist, the source bus defects require a redesigned status/timing/recovery contract, and no MSPM0 compilation or hardware verification has been performed.
