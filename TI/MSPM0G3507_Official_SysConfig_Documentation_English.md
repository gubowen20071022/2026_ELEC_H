# MSPM0G3507 Official SysConfig Documentation Guide (English)

> Compiled on: 2026-07-24  
> Target device: MSPM0G3507, part of the MSPM0G350x family  
> Sources: official Texas Instruments SysConfig Guide, data sheet, technical reference manual, and DriverLib API.  
> Purpose: a configuration and reading guide. Device limits, register fields, pin assignments, and API parameters remain governed by the downloaded TI source documents.

## 1. Downloaded official sources

| Order | Document | Local copy | Snapshot | Primary use |
| --- | --- | --- | --- | --- |
| 1 | MSPM0 SysConfig Guide | [Local HTML](official_sources/mspm0-sysconfig-guide-1.31.html) | Documentation 1.31.00.xx | UI workflow, modules, Clock Tree, PinMux, Events, and code generation |
| 2 | MSPM0G350x Data Sheet | [Local PDF](official_sources/mspm0g350x-datasheet-SLASEX6C.pdf) | SLASEX6C, Rev. C | Device capabilities, package pins, electrical specifications, and peripheral limits |
| 3 | MSPM0 G-Series 80-MHz TRM | [Local PDF](official_sources/mspm0g-technical-reference-manual-SLAU846D.pdf) | SLAU846D, Rev. D | Clocks, registers, state machines, events, interrupts, and DMA behavior |
| 4 | MSPM0G1X0X/G3X0X DriverLib API | [Local entry](official_sources/driverlib-2.11.00.07/index.html) | DriverLib 2.11.00.07 | `DL_*` APIs used by generated code and handwritten drivers |

Original URLs, file sizes, and SHA-256 hashes are recorded in the [source manifest](official_sources/README.md).

Official online entry points:

- [MSPM0 SysConfig Guide](https://software-dl.ti.com/msp430/esd/MSPM0-SDK/latest/docs/english/tools/sysconfig_guide/doc_guide/doc_guide-srcs/sysconfig_guide.html)
- [MSPM0G3507 product page](https://www.ti.com/product/MSPM0G3507)
- [MSPM0G350x data sheet](https://www.ti.com/lit/gpn/mspm0g3507)
- [MSPM0 G-Series technical reference manual](https://www.ti.com/lit/pdf/SLAU846)
- [MSPM0G1X0X/G3X0X DriverLib API](https://software-dl.ti.com/msp430/esd/MSPM0-SDK/latest/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/html/index.html)

## 2. How the four documents work together

```text
Application requirement
    -> SysConfig Guide: where to configure and how to allocate/generate
    -> Data Sheet: whether the device/package/pin and electrical limits allow it
    -> TRM: how the hardware, events, states, registers, and interrupts operate
    -> DriverLib API: which DL_* call controls the hardware and what its parameters mean
    -> Generated-code review, build, and hardware measurement
```

No single document is sufficient:

- SysConfig allocates resources but does not validate the external circuit.
- The data sheet defines capabilities and limits but not every programming sequence.
- The TRM explains hardware behavior but does not prove that a project enabled a resource.
- DriverLib provides hardware-access APIs, not an application protocol, ISR implementation, or complete cross-module design.

## 3. Key points from the official SysConfig Guide

### 3.1 Supported workflows

The guide describes SysConfig as:

- integrated with Code Composer Studio;
- manually integrable with IAR and Keil;
- available as a standalone installation;
- available through TI cloud tools at `dev.ti.com`.

Standalone SysConfig can configure a device and generate code, but it does not build, flash, or run an example by itself.

### 3.2 Before editing a configuration

1. Verify the exact device and package against the board.
2. Record the SysConfig version used by the project.
3. Inventory debug, oscillator, reset, boot, VREF, and already allocated pins.
4. Define peripheral instances, data rates, pins, interrupts, events, and DMA requirements.
5. Preserve a recoverable project state before changing an existing configuration.

### 3.3 Software Modules

MSPM0 peripherals are generally added as SysConfig Software Modules. A module can contain:

- functional peripheral parameters;
- Clock Configuration;
- Event Configuration;
- PinMux - Peripheral and Pin Configuration;
- interrupt, DMA, or module-specific settings.

The presence of a module in SysConfig is not proof that application code actively uses it. Confirm the generated initialization and application call path.

### 3.4 Clock Tree

The official guide uses the `SYSCTL` module and the `Use Clock Tree` option to enable graphical clock-tree-driven code generation.

Review the following:

- SYSOSC, LFOSC, HFXT, LFXT, PLL, and board-level clock assumptions;
- CPU/MCLK and peripheral clock frequencies;
- UART, timer, PWM, ADC, and software-delay frequency assumptions;
- whether a displayed clock node is actually enabled for code generation;
- Flash, power-policy, and low-power implications after a clock change.

### 3.5 PinMux

The default `Any` assignment lets SysConfig choose a valid peripheral and pin. A fixed PCB design should normally use explicit instances and package pins.

Confirm:

- package pin and schematic signal;
- peripheral mux function;
- digital input/output, analog, or open-drain mode;
- pull resistor, drive strength, and initial level;
- conflicts with SWD, oscillators, VREF, NRST, boot pins, and other peripherals.

### 3.6 Event Configuration

The MSPM0 Event Manager routes a Publisher event to a Subscriber so peripherals can trigger one another without CPU intervention.

The official workflow is:

1. select an event and Event Channel ID in the Publisher module;
2. select the same channel in the Subscriber module;
3. confirm the relationship displayed by SysConfig;
4. review generated code and validate the physical trigger chain.

For a timer-triggered ADC, also verify timer rate, ADC sample time, conversion handling, and interrupt or DMA throughput.

### 3.7 Reserve Peripheral

Reserve Peripheral tells the resource solver that a peripheral or pin is owned by board logic, external code, or future allocation. Reserving a resource does not initialize it.

### 3.8 Info, Warning, and Error

- Errors normally require resolution before the configuration is valid.
- Warnings require engineering review; successful generation does not make them harmless.
- Information messages document dependencies, calculations, or usage guidance.

Keep a short rationale for every accepted warning.

### 3.9 Code Generation

SysConfig provides generated-file and code-difference views. Output can include:

- C headers and sources;
- device/compiler options;
- linker command files;
- startup-file references;
- SDK static-library selection data.

If a project configuration file must be maintained manually, the official guide recommends disabling generation for that file first. Do not keep automatic generation enabled while patching its output.

### 3.10 `SYSCONFIG_WEAK`

Some generated functions use `SYSCONFIG_WEAK`. An application can provide a strong definition with the same symbol, provided that:

- the generated top-level initialization still calls the expected symbol;
- the replacement has a compatible signature and initialization responsibility;
- the generated file itself is not edited;
- the override is documented and revalidated after SDK or SysConfig updates.

## 4. MSPM0G3507 data-sheet summary

The following is a navigation summary of SLASEX6C, not a replacement for its specification tables.

| Category | Current document information | Configuration implication |
| --- | --- | --- |
| CPU | Arm Cortex-M0+, up to 80 MHz | Establishes performance, clock, and real-time budgets |
| Memory | MSPM0G3507: 128 KB Flash and 32 KB SRAM | Check linker layout, buffers, and stack |
| Operating range | 1.62 V to 3.6 V; -40°C to 125°C extended temperature range | Verify supply, I/O levels, and environment |
| ADC | Two simultaneous-sampling 12-bit ADCs, up to 4 Msps, up to 17 external channels as a family capability | Confirm exact package pins, channels, and sampling conditions |
| Analog | DAC, OPAs, GPAMP, comparators, VREF, and temperature sensor | Validate analog pins and reference configuration |
| Timers | Seven timers and up to 22 PWM channels across the family; capabilities vary by timer type | Allocate an instance before selecting channels and pins |
| Communications | Four UARTs, two I2C, two SPI, and one CAN/CAN-FD interface as family capabilities | Availability and routing depend on device/package |
| GPIO | Up to 60 GPIOs depending on device/package | Do not treat a family maximum as a package-specific count |
| Debug | Two-wire SWD | Account for debug-pin conflicts during PinMux assignment |

Data-sheet PDF navigation:

| PDF page | Section | Use |
| --- | --- | --- |
| 6 | Device Comparison | G3505/G3506/G3507 differences |
| 7 | Pin Configuration and Functions | Packages, pin attributes, and signal descriptions |
| 25 | Specifications | Absolute maximums, recommended conditions, electrical and timing data |
| 52 | Detailed Description | Device-level functional description |
| 76 | Applications, Implementation, and Layout | Connection and layout guidance |
| 77 | Device and Documentation Support | Ordering, support, and documentation information |

These are PDF page numbers; printed page labels may differ.

## 5. Technical Reference Manual map

The downloaded SLAU846D contains 2661 PDF pages. The SysConfig-relevant chapters are:

| PDF start | TRM chapter | Configuration question |
| --- | --- | --- |
| 14 | 1 Architecture | Address map, buses, boot, and system organization |
| 208 | 2 PMCU | Power, Clock Module, reset, and operating modes |
| 521 | 5 DMA | Channels, triggers, widths, addresses, and transfer modes |
| 751 | 7 Events | Publisher/subscriber routing |
| 761 | 8 IOMUX | Pin multiplexing and pin control |
| 772 | 9 GPIO | Direction, I/O, interrupts, and filtering |
| 1127 | 18 ADC | Sampling, triggers, sequences, results, and interrupts |
| 1223 | 19 COMP | Comparator inputs, references, outputs, and events |
| 1265 | 20 DAC | DAC data, trigger, output, and buffering |
| 1306 | 21 OPA | Operational-amplifier configuration |
| 1328 | 22 GPAMP | General-purpose amplifier configuration |
| 1333 | 23 VREF | Internal reference startup and ready state |
| 1347 | 24 UART | State machine, FIFO, interrupts, and DMA |
| 1427 | 25 I2C | Controller/target modes, timing, and errors |
| 1518 | 26 SPI | Clock mode, frames, FIFO, and DMA |
| 1850 | 31 CAN-FD | MCAN/CAN-FD and message RAM |
| 2203 | 34 Timers (TIMx) | Counting, capture/compare, PWM, and events |
| 2349 | 35 TIMB | TIMB-specific capabilities |
| 2396 | 36 LFSS_B | Low-frequency subsystem |
| 2522 | 37 RTC | Calendar, alarm, and interrupts |
| 2605 | 38 IWDT | Independent watchdog |
| 2608 | 39 WWDT | Window watchdog |
| 2632 | 40 Debug | Debug subsystem |

## 6. DriverLib API navigation

DriverLib 2.11.00.07 wraps peripheral register access with `DL_*` APIs. TI explicitly notes that DriverLib controls peripherals but does not implement application logic, interrupt handlers, or every cross-module dependency.

| Function | Local API page | Representative API area |
| --- | --- | --- |
| SYSCTL/Clock | [SYSCTL](official_sources/driverlib-2.11.00.07/group___s_y_s_c_t_l___m_s_p_m0_g1_x0_x___g3_x0_x.html) | Power policy, MCLK switching, PLL and clock status |
| GPIO/PinMux | [GPIO](official_sources/driverlib-2.11.00.07/group___g_p_i_o.html) | Digital I/O, mux, pulls, and pin operations |
| NVIC/Group IRQ | [Interrupt](official_sources/driverlib-2.11.00.07/group___i_n_t_e_r_r_u_p_t.html) | Group status, pending interrupt, registration, and clear |
| UART | [UART](official_sources/driverlib-2.11.00.07/group___u_a_r_t.html) | Initialization, baud rate, FIFO, interrupt, and DMA |
| I2C | [I2C](official_sources/driverlib-2.11.00.07/group___i2_c.html) | Controller/target transfer, FIFO, state, and errors |
| SPI | [SPI](official_sources/driverlib-2.11.00.07/group___s_p_i.html) | Modes, frames, FIFO, interrupt, and DMA |
| ADC12 | [ADC12](official_sources/driverlib-2.11.00.07/group___a_d_c12.html) | Sampling, memory results, trigger, averaging, and events |
| DMA | [DMA](official_sources/driverlib-2.11.00.07/group___d_m_a.html) | Channel setup, transfer configuration, width, and priority |
| Generic timer | [TIMx](official_sources/driverlib-2.11.00.07/group___t_i_m_x.html) | Clock, count, capture/compare, PWM, and events |
| TIMA | [TIMA](official_sources/driverlib-2.11.00.07/group___t_i_m_a.html) | Advanced timer features |
| TIMG | [TIMG](official_sources/driverlib-2.11.00.07/group___t_i_m_g.html) | General-purpose timer features |
| VREF | [VREF](official_sources/driverlib-2.11.00.07/group___v_r_e_f.html) | Reference setup, startup, and ready state |
| MCAN | [MCAN](official_sources/driverlib-2.11.00.07/group___m_c_a_n.html) | CAN/CAN-FD setup, interrupts, and message objects |
| SysTick | [SysTick](official_sources/driverlib-2.11.00.07/group___s_y_s_t_i_c_k.html) | Core system tick |
| WWDT | [WWDT](official_sources/driverlib-2.11.00.07/group___w_w_d_t.html) | Window watchdog configuration and service |

API names and parameters can change with SDK versions. Use the API guide shipped with the actual project SDK when writing code.

## 7. End-to-end configuration workflow

### Step 1: Define the requirement

Record interface, data rate, pins, voltage, period, accuracy, interrupt, DMA, buffering, and recovery requirements.

### Step 2: Qualify resources with the data sheet

Confirm that the selected package provides the candidate peripheral and pins, and that electrical and timing limits are satisfied.

### Step 3: Understand the hardware in the TRM

Trace clocks, reset, triggers, events, FIFOs, status flags, interrupts, and DMA sequencing.

### Step 4: Allocate resources in SysConfig

Use the sequence `Clock Tree -> Module -> PinMux -> Event/IRQ/DMA -> Conflict Review`.

### Step 5: Generate and read back

Review at least:

- intent in `.syscfg`;
- instance, pin, IOMUX, IRQ, and parameter macros in `ti_msp_dl_config.h`;
- effective values and initialization order in `ti_msp_dl_config.c`;
- execution of the top-level generated initialization entry;
- application references to current generated symbols;
- generated resources with no application consumer.

### Step 6: Integrate with DriverLib

Use handwritten `DL_*` calls only where a driver requires them. Do not duplicate SysConfig initialization of the same peripheral. Keep ISRs short and move protocols, filtering, and control behavior to the appropriate main-loop or task context.

### Step 7: Validate

A successful build confirms syntax, symbols, and linkage for the toolchain. It does not prove hardware timing. Measure:

- clocks and PWM frequency;
- UART, I2C, and SPI waveforms;
- ADC input, reference, and sample rate;
- interrupt period, latency, and execution time;
- DMA length, boundaries, and sustained operation;
- disconnect, NACK, overflow, timeout, and reset recovery.

## 8. Cross-reference by peripheral

| Feature | Start in SysConfig | Confirm in data sheet | Study in TRM | Look up in DriverLib |
| --- | --- | --- | --- | --- |
| System clock | SYSCTL + Clock Tree | Clock Specifications | PMCU/CKM | SYSCTL |
| GPIO | GPIO Module + PinMux | Pin Attributes, Digital IO | IOMUX, GPIO | GPIO |
| UART | UART Module + PinMux | UART electrical/timing | UART | UART/UART-Main |
| I2C | I2C Module + PinMux | I2C timing | I2C | I2C |
| SPI | SPI Module + PinMux | SPI timing | SPI | SPI |
| ADC | ADC12 + VREF + Event | ADC/VREF specifications | ADC, VREF, Events | ADC12, VREF |
| PWM | Timer Module + PinMux | TIMx timing | TIMx/TIMB | TIMx/TIMA/TIMG |
| DMA | DMA + peripheral DMA | Device capabilities | DMA + target peripheral | DMA + target peripheral |
| CAN-FD | MCAN + PinMux | CAN pins/capability | CAN-FD | MCAN |
| Low power | SYSCTL/Clock Tree | Operating modes/current | PMCU, LFSS | SYSCTL |

## 9. Generated-file boundary

Treat these as generated configuration artifacts:

- `*.syscfg`, maintained through the graphical configuration workflow;
- `ti_msp_dl_config.h`;
- `ti_msp_dl_config.c`;
- linker, startup, and compiler-option files whose headers identify them as SysConfig output.

Recommended project rules:

1. Do not patch generated output as a quick fix.
2. Apply configuration changes in SysConfig and regenerate manually.
3. Disable generation for a project-configuration file before maintaining it manually.
4. Place a strong replacement for a weak function in application source and document the override.
5. Re-read generated output and the API guide after any SDK or SysConfig upgrade.

## 10. Final checklist

- [ ] Device and package match the PCB.
- [ ] SysConfig, SDK, and DriverLib versions are recorded.
- [ ] Clock sources, frequencies, and low-power assumptions are reviewed.
- [ ] PinMux matches the schematic and special pins do not conflict.
- [ ] Every peripheral, channel, IRQ, event, and DMA channel has one owner.
- [ ] Every warning is justified and all errors are resolved.
- [ ] Generated-code differences have been reviewed.
- [ ] The application calls the correct generated initialization entry.
- [ ] ISR, DMA, and foreground shared data have a synchronization strategy.
- [ ] Critical digital waveforms and analog values have been measured.
- [ ] Build, flash, runtime, and recovery results are recorded.
- [ ] Family maximum capability is not reported as package-specific availability.

## 11. Version and copyright notes

- This is a 2026-07-24 download snapshot. TI `latest` URLs can move to a newer SDK release.
- This guide summarizes and cross-references the source set; it does not reproduce the complete official text.
- The downloaded TI PDFs, HTML, trademarks, and copyrights remain the property of Texas Instruments and are subject to the notices and terms in the source documents.
