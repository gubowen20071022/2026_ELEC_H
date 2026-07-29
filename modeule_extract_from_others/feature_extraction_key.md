# Feature Extraction: Key Module

> **Extraction Date:** 2026-07-11  
> **Source Project:** 03_key, MSPM0G3507 DriverLib/SysConfig CCS project  
> **Feature Version:** v1.0  
> **Extractor:** AI-assisted extraction

---

## 1. Feature Overview

### 1.1 Feature Name

Key GPIO Input Module

### 1.2 Feature Description

This feature reads a digital key input on MSPM0G3507 GPIOA pin PA18 and mirrors the key state to an LED output on GPIOB pin PB2. When PA18 reads high, PB2 is driven high. When PA18 reads low, PB2 is driven low.

The source project implements the feature as a simple main-loop polling example using TI MSPM0 DriverLib and SysConfig-generated initialization.

### 1.3 Main Characteristics

- Uses one GPIO input named `KEY` on `GPIOA.18` / `PA18`.
- Uses one GPIO output named `LED1` on `GPIOB.2` / `PB2` as a visible status output.
- `KEY` input is configured with internal pulldown and no hysteresis.
- Main-loop logic polls `DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN)`.
- SysConfig enables rising-edge interrupt generation for PA18, but the application does not enable NVIC or implement a GPIO ISR.

### 1.4 Use Cases

In the source project, the module demonstrates basic key input detection and LED control. It is suitable as a minimal GPIO input/output example or as a starting point for integrating a pushbutton into another MSPM0 project.

---

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Purpose | Required/Optional |
|-----------------|----------|---------|-------------------|
| GPIO input | 1 | Read key level on PA18 | Required |
| GPIO output | 1 | Drive LED/status output on PB2 | Optional for key-only migration, required to preserve source behavior |
| SYSCTL | 1 | Configure default system clock and enable MFCLK | Required by generated project init |
| UART | 0 | - | - |
| I2C | 0 | - | - |
| SPI | 0 | - | - |
| ADC | 0 | - | - |
| PWM | 0 | - | - |
| Timer | 0 | - | - |

### 2.2 Pin Requirements

| Signal Name | Direction | Function | Electrical Characteristics | Alternate Function |
|-------------|-----------|----------|----------------------------|--------------------|
| `KEY_PIN_18` | Input | Key/button logic input | Internal pulldown, inversion disabled, hysteresis disabled, wakeup disabled | GPIO on `PA18`, `IOMUX_PINCM40`, package pin 11 |
| `LED1_PIN_2` | Output | LED/status output | Internal pulldown configured, low drive strength, Hi-Z disabled, initial output low | GPIO on `PB2`, `IOMUX_PINCM15`, package pin 50 |
| SWCLK | Debug | Debug clock | LaunchPad debug connection | `PA20` |
| SWDIO | Debug | Debug data | LaunchPad debug connection | `PA19` |

### 2.3 Clock Requirements

| Clock Source | Frequency Requirement | Purpose |
|--------------|-----------------------|---------|
| CPUCLK | `CPUCLK_FREQ` = 32000000 Hz | CPU executes polling loop and DriverLib calls |
| SYSOSC | Base frequency selected by `DL_SYSCTL_setSYSOSCFreq(DL_SYSCTL_SYSOSC_FREQ_BASE)` | Default system clock setup |
| MFCLK | Enabled | Generated SYSCTL configuration enables MFCLK; key polling itself does not depend on MFCLK timing |

### 2.4 Interrupt Requirements

| Interrupt Source | Priority | Trigger Condition | Processing Time |
|------------------|----------|-------------------|-----------------|
| `KEY_INT_IRQN` / `GPIOA_INT_IRQn` | Not configured in application | SysConfig sets `DL_GPIO_PIN_18_EDGE_RISE` and enables GPIO interrupt status for `KEY_PIN_18_PIN` | No ISR exists in source application |

Observed fact: `empty.syscfg` sets `GPIO1.associatedPins[0].interruptEn = true` and `polarity = "RISE"`. Generated code calls `DL_GPIO_enableInterrupt(KEY_PORT, KEY_PIN_18_PIN)`. However, no `NVIC_EnableIRQ(KEY_INT_IRQN)` or GPIO IRQ handler is present in source files. The feature's runtime behavior is polling, not interrupt-driven.

### 2.5 DMA Requirements

| DMA Channel | Purpose | Transfer Direction | Required/Optional |
|-------------|---------|--------------------|-------------------|
| - | - | - | - |

### 2.6 Estimated Resource Usage

- **Flash:** Very small; source application logic is one polling loop plus SysConfig GPIO/SYSCTL init.
- **RAM:** No feature-specific global variables.
- **Pins:** 2 total in source behavior: PA18 input and PB2 output.
- **Timers:** 0.
- **DMA:** 0.
- **Interrupts:** GPIOA interrupt is configured in peripheral registers but not connected to application logic.

---

## 3. Code File List

### 3.1 File Structure

```text
03_key/
+-- empty.c                    # Application main loop; polls key and controls LED
+-- empty.syscfg               # SysConfig source for KEY, LED1, SYSCTL, and board pins
+-- README.md                  # TI empty-project README and LaunchPad debug notes
+-- Debug/
    +-- ti_msp_dl_config.h     # Generated DriverLib macros and init declarations
    +-- ti_msp_dl_config.c     # Generated GPIO, power, and SYSCTL init
    +-- subdir_rules.mk        # Generated build rules showing SDK/toolchain paths
```

### 3.2 File Mapping to the Target Project

| Source File | Target Project Layer | Suggested Target Path |
|-------------|----------------------|-----------------------|
| `empty.c` key polling logic | Application layer or portable input service | `App/key_demo.c` or integrate into target main loop/task |
| `empty.syscfg` GPIO definitions | Board/peripheral configuration | Target project's SysConfig file |
| `Debug/ti_msp_dl_config.h` generated macros | Generated BSP/config layer | Regenerate from target SysConfig; do not hand-maintain if using SysConfig |
| `Debug/ti_msp_dl_config.c` generated init | Generated BSP/config layer | Regenerate from target SysConfig |

### 3.3 Dependent External Libraries / Header Files

```c
#include "ti_msp_dl_config.h"
```

The generated header includes:

```c
#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>
```

Build dependencies observed in generated rules:

- MSPM0 SDK: `mspm0_sdk@2.02.00.05`
- SysConfig tool: `1.21.1+3772`
- TI Arm Clang: `ti-cgt-armllvm_4.0.0.LTS`
- Device: `MSPM0G3507`, package `LQFP-64(PM)`

---

## 4. Interface Function Documentation

### 4.1 Driver-Layer Interfaces

The source project does not define a standalone key driver API. It directly uses SysConfig-generated macros and TI DriverLib calls in `main`.

#### 4.1.1 Initialization Function

```c
void SYSCFG_DL_init(void);
```

**Description:**

- Calls `SYSCFG_DL_initPower()`.
- Calls `SYSCFG_DL_GPIO_init()`.
- Calls `SYSCFG_DL_SYSCTL_init()`.
- Must be called before reading `KEY` or driving `LED1`.

#### 4.1.2 Key Read Function

```c
uint32_t DL_GPIO_readPins(GPIO_Regs* gpio, uint32_t pins);
```

Source usage:

```c
if (DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0)
```

**Description:**

- Reads the current PA18 input bit through `KEY_PORT` and `KEY_PIN_18_PIN`.
- The source treats any nonzero value as key high/active.

#### 4.1.3 LED Control Functions

```c
void DL_GPIO_setPins(GPIO_Regs* gpio, uint32_t pins);
void DL_GPIO_clearPins(GPIO_Regs* gpio, uint32_t pins);
```

Source usage:

```c
DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN);
DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
```

**Description:**

- Drives PB2 high when key input is high.
- Drives PB2 low when key input is low.

### 4.2 Global Variables

No feature-specific global variables are defined by the source application.

Relevant generated macros:

```c
#define KEY_PORT        (GPIOA)
#define KEY_INT_IRQN    (GPIOA_INT_IRQn)
#define KEY_INT_IIDX    (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define KEY_PIN_18_IIDX (DL_GPIO_IIDX_DIO18)
#define KEY_PIN_18_PIN  (DL_GPIO_PIN_18)
#define KEY_PIN_18_IOMUX (IOMUX_PINCM40)

#define LED1_PORT       (GPIOB)
#define LED1_PIN_2_PIN  (DL_GPIO_PIN_2)
#define LED1_PIN_2_IOMUX (IOMUX_PINCM15)
```

### 4.3 Port-Layer Interfaces

If migrating into a layered BSP, the source behavior can be wrapped with target-neutral functions:

```c
void key_init(void);
bool key_is_high(void);
void key_status_led_set(bool on);
```

Representative MSPM0 implementation:

```c
void key_init(void)
{
    SYSCFG_DL_init();
}

bool key_is_high(void)
{
    return DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0;
}

void key_status_led_set(bool on)
{
    if (on) {
        DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN);
    } else {
        DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
    }
}
```

---

## 5. Implementation Details

### 5.1 Working Principle

1. `main()` calls `SYSCFG_DL_init()`.
2. `SYSCFG_DL_initPower()` resets and powers GPIOA and GPIOB, then waits `POWER_STARTUP_DELAY`.
3. `SYSCFG_DL_GPIO_init()` configures PA18 as a digital input with pulldown and PB2 as a digital output.
4. The program enters an infinite `while (1)` loop.
5. Each loop iteration reads PA18 using `DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN)`.
6. If the value is nonzero, PB2 is set high with `DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN)`.
7. If the value is zero, PB2 is cleared low with `DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN)`.

### 5.2 Key Algorithms

The algorithm is level-following GPIO polling:

```c
if (DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0) {
    DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN);
} else {
    DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
}
```

There is no debounce, edge detection, long-press detection, short-press detection, or event queue in the source project.

### 5.3 Interrupt Service Routine Logic

No ISR logic is implemented in the application.

Generated interrupt-related configuration:

```c
DL_GPIO_setUpperPinsPolarity(KEY_PORT, DL_GPIO_PIN_18_EDGE_RISE);
DL_GPIO_clearInterruptStatus(KEY_PORT, KEY_PIN_18_PIN);
DL_GPIO_enableInterrupt(KEY_PORT, KEY_PIN_18_PIN);
```

Generated macros identify the interrupt route:

```c
#define KEY_INT_IRQN (GPIOA_INT_IRQn)
#define KEY_INT_IIDX (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define KEY_PIN_18_IIDX (DL_GPIO_IIDX_DIO18)
```

To use interrupts in a migrated design, add target-specific NVIC enablement and an IRQ handler. This is an extension beyond observed source behavior.

### 5.4 State Machine

The source behavior has two states derived directly from input level:

```text
PA18 low  -> PB2 low
PA18 high -> PB2 high
```

No retained state exists between loop iterations.

---

## 6. Configuration Parameter Table

### 6.1 Hardware Configuration Parameters

| Parameter Name | Default Value | Description | Adjustable Range |
|----------------|---------------|-------------|------------------|
| `KEY_PORT` | `GPIOA` | GPIO port for key input | Any target GPIO port |
| `KEY_PIN_18_PIN` | `DL_GPIO_PIN_18` | GPIO pin mask for key input | Any available digital input pin |
| `KEY_PIN_18_IOMUX` | `IOMUX_PINCM40` | Pin control mux for PA18 | Device/package dependent |
| `KEY_INT_IRQN` | `GPIOA_INT_IRQn` | GPIOA interrupt number generated for key | Device/port dependent |
| `KEY_INT_IIDX` | `DL_INTERRUPT_GROUP1_IIDX_GPIOA` | Interrupt index for GPIOA in group interrupt logic | Device/port dependent |
| `KEY_PIN_18_IIDX` | `DL_GPIO_IIDX_DIO18` | GPIO interrupt index for DIO18 | Pin dependent |
| `LED1_PORT` | `GPIOB` | GPIO port for LED output | Any target GPIO port |
| `LED1_PIN_2_PIN` | `DL_GPIO_PIN_2` | GPIO pin mask for LED output | Any available output pin |
| `LED1_PIN_2_IOMUX` | `IOMUX_PINCM15` | Pin control mux for PB2 | Device/package dependent |

### 6.2 Software Configuration Parameters

| Parameter Name | Default Value | Description | Adjustable Range |
|----------------|---------------|-------------|------------------|
| `POWER_STARTUP_DELAY` | `16` cycles | Delay after enabling GPIO power | Device/SysConfig dependent |
| `CPUCLK_FREQ` | `32000000` Hz | Generated CPU clock frequency macro | Target clock dependent |
| KEY input resistor | `DL_GPIO_RESISTOR_PULL_DOWN` | Keeps PA18 low when key is inactive/open | Pullup, pulldown, or external resistor depending on circuit |
| KEY inversion | `DL_GPIO_INVERSION_DISABLE` | No logical inversion in GPIO input | Enable if active-low mapping is desired |
| KEY hysteresis | `DL_GPIO_HYSTERESIS_DISABLE` | Input hysteresis disabled | Enable for noisy/mechanical inputs if supported |
| KEY wakeup | `DL_GPIO_WAKEUP_DISABLE` | GPIO wakeup disabled | Enable only if low-power wake is required |
| KEY interrupt polarity | `DL_GPIO_PIN_18_EDGE_RISE` | Rising-edge interrupt configured by SysConfig | Rise, fall, both/level where supported |
| LED drive strength | `DL_GPIO_DRIVE_STRENGTH_LOW` | PB2 output drive strength | Device-supported drive settings |
| LED initial state | Cleared low | Generated init calls `DL_GPIO_clearPins()` | Low or high depending on external LED circuit |

### 6.3 Performance Parameters

| Metric | Value |
|--------|-------|
| Detection method | Busy-loop polling |
| Poll interval | Not fixed; loop runs as fast as CPU and compiler output allow |
| Debounce time | None |
| Key event latency | Not measured; expected to be very low in this single-loop demo |
| CPU usage | Approximately 100% because the main loop never sleeps |
| Interrupt response | Not applicable in source runtime behavior |

---

## 7. Integration Steps

### 7.1 Initialization Order

For an MSPM0 DriverLib/SysConfig target:

```c
#include "ti_msp_dl_config.h"

int main(void)
{
    SYSCFG_DL_init();

    while (1) {
        /* Application loop */
    }
}
```

When integrating into a larger project, ensure GPIO power and pinmux initialization happen before any key read or LED write.

### 7.2 Main-Loop Calls

To preserve the source behavior:

```c
while (1) {
    if (DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0) {
        DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN);
    } else {
        DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
    }
}
```

For a cooperative scheduler, call the same logic from a periodic task. If mechanical switch bounce matters, add debounce in the target application because the source project does not include it.

### 7.3 Interrupt Configuration

No interrupt integration is required to reproduce source behavior.

If the target design wants to use the already-configured rising-edge interrupt, add code equivalent to:

```c
NVIC_EnableIRQ(KEY_INT_IRQN);

void GROUP1_IRQHandler(void)
{
    uint32_t pending = DL_GPIO_getEnabledInterruptStatus(KEY_PORT, KEY_PIN_18_PIN);

    if ((pending & KEY_PIN_18_PIN) != 0) {
        DL_GPIO_clearInterruptStatus(KEY_PORT, KEY_PIN_18_PIN);
        /* Handle key rising edge here. */
    }
}
```

The exact IRQ handler name and interrupt-group dispatch must be checked against the target startup file and MSPM0 SDK version. The snippet above is a representative migration pattern, not observed source code.

---

## 8. Testing and Verification

### 8.1 Unit Tests

**Test 1: Idle Pulldown**

1. Leave PA18 unpressed/open according to the board circuit.
2. Run firmware.
3. Observe PB2.

Expected result: PB2 is low because PA18 is pulled down.

**Test 2: Active High Key**

1. Drive PA18 high, or press the key if the hardware connects the key to VCC.
2. Observe PB2.

Expected result: PB2 goes high while PA18 is high.

**Test 3: Release Key**

1. Return PA18 to low/open.
2. Observe PB2.

Expected result: PB2 returns low.

### 8.2 Integration Test Scenarios

**Scenario 1: Polling Integration**

- Integrate `SYSCFG_DL_init()` and the polling logic.
- Toggle the key input slowly.
- Confirm that the application continues to run and PB2 mirrors PA18.

**Scenario 2: Pin Migration**

- Move `KEY` to another target GPIO in SysConfig.
- Regenerate `ti_msp_dl_config.h/c`.
- Confirm the application uses the regenerated `KEY_PORT` and `KEY_PIN_*_PIN` macros.

**Scenario 3: Shared Application Loop**

- Place key polling inside a larger main loop or periodic task.
- Confirm no other code reconfigures PA18 or PB2.
- Confirm LED polarity matches the target board's LED circuit.

### 8.3 Performance Test

No measured performance data is available in the source project.

Suggested verification:

```c
while (1) {
    bool key_high = DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0;
    if (key_high) {
        DL_GPIO_setPins(LED1_PORT, LED1_PIN_2_PIN);
    } else {
        DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
    }
}
```

Use a logic analyzer or oscilloscope to compare PA18 transitions to PB2 transitions. In this demo, latency is determined by loop execution time and any added target application workload.

---

## 9. Notes and Known Issues

### 9.1 Usage Notes

1. The source assumes an active-high key signal. PA18 high turns the LED output on.
2. The input uses an internal pulldown. If the target key circuit is active-low or already has an external pull resistor, update the SysConfig resistor and application polarity.
3. There is no debounce. Mechanical switches may cause rapid PB2 flicker during press/release.
4. The main loop is a busy loop and does not enter low-power mode.
5. SysConfig enables a rising-edge GPIO interrupt for PA18, but the source application does not use it.
6. `README.md` is the default TI empty-project README and does not list the PA18/PB2 user GPIO assignments; the authoritative pin information is in `empty.syscfg` and generated `ti_msp_dl_config.h/c`.

### 9.2 Known Issues

1. **Issue:** Key bounce is not filtered.
   - **Cause:** Direct GPIO level polling.
   - **Solution:** Add software debounce or hardware filtering in the target design.

2. **Issue:** Interrupt configuration is partially generated but unused.
   - **Cause:** SysConfig enables GPIO interrupt for PA18, but application does not enable NVIC or provide handler logic.
   - **Solution:** Disable key interrupt in SysConfig for pure polling, or implement interrupt handling in the target project.

3. **Issue:** CPU is always active.
   - **Cause:** Infinite busy polling loop.
   - **Solution:** Poll from a timed task, use sleep between polls, or migrate to interrupt-driven handling.

---

## 10. Appendix

### 10.1 Complete Code Files

**File: `empty.c`**

```c
#include "ti_msp_dl_config.h"

int main(void)
{

        SYSCFG_DL_init();

        while (1)
        {
                //如果读取到的引脚值大于0，说明PA18引脚为高电平
	// If the pin value read is greater than 0, it means that the PA18 pin is high level.
                if( DL_GPIO_readPins(KEY_PORT, KEY_PIN_18_PIN) > 0 )
                {
                        DL_GPIO_setPins(LED1_PORT,LED1_PIN_2_PIN);  //LED控制输出高电平 LED control output high level
                }
                else//如果PA18引脚为低电平 If the PA18 pin is low
                {
                        DL_GPIO_clearPins(LED1_PORT,LED1_PIN_2_PIN);//LED控制输出低电平 LED control output low level
                }
        }
}
```

**File: `empty.syscfg` key/LED-relevant configuration**

```js
const GPIO   = scripting.addModule("/ti/driverlib/GPIO", {}, false);
const GPIO1  = GPIO.addInstance();
const GPIO2  = GPIO.addInstance();
const SYSCTL = scripting.addModule("/ti/driverlib/SYSCTL");

const gate7  = system.clockTree["MFCLKGATE"];
gate7.enable = true;

GPIO1.$name                               = "KEY";
GPIO1.port                                = "PORTA";
GPIO1.associatedPins[0].$name             = "PIN_18";
GPIO1.associatedPins[0].direction         = "INPUT";
GPIO1.associatedPins[0].internalResistor  = "PULL_DOWN";
GPIO1.associatedPins[0].hysteresisControl = "DISABLE";
GPIO1.associatedPins[0].assignedPin       = "18";
GPIO1.associatedPins[0].interruptEn       = true;
GPIO1.associatedPins[0].polarity          = "RISE";

GPIO2.$name                              = "LED1";
GPIO2.port                               = "PORTB";
GPIO2.associatedPins[0].$name            = "PIN_2";
GPIO2.associatedPins[0].internalResistor = "PULL_DOWN";
GPIO2.associatedPins[0].assignedPin      = "2";

SYSCTL.forceDefaultClkConfig = true;
SYSCTL.clockTreeEn           = true;

GPIO1.associatedPins[0].pin.$suggestSolution = "PA18";
GPIO2.associatedPins[0].pin.$suggestSolution = "PB2";
```

**File: `Debug/ti_msp_dl_config.h` key/LED-relevant generated definitions**

```c
#define POWER_STARTUP_DELAY                                                (16)
#define CPUCLK_FREQ                                                     32000000

#define KEY_PORT                                                         (GPIOA)
#define KEY_INT_IRQN                                            (GPIOA_INT_IRQn)
#define KEY_INT_IIDX                            (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define KEY_PIN_18_IIDX                                     (DL_GPIO_IIDX_DIO18)
#define KEY_PIN_18_PIN                                          (DL_GPIO_PIN_18)
#define KEY_PIN_18_IOMUX                                         (IOMUX_PINCM40)

#define LED1_PORT                                                        (GPIOB)
#define LED1_PIN_2_PIN                                           (DL_GPIO_PIN_2)
#define LED1_PIN_2_IOMUX                                         (IOMUX_PINCM15)

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
```

**File: `Debug/ti_msp_dl_config.c` key/LED-relevant generated initialization**

```c
SYSCONFIG_WEAK void SYSCFG_DL_init(void)
{
    SYSCFG_DL_initPower();
    SYSCFG_DL_GPIO_init();
    /* Module-Specific Initializations*/
    SYSCFG_DL_SYSCTL_init();
}

SYSCONFIG_WEAK void SYSCFG_DL_initPower(void)
{
    DL_GPIO_reset(GPIOA);
    DL_GPIO_reset(GPIOB);

    DL_GPIO_enablePower(GPIOA);
    DL_GPIO_enablePower(GPIOB);
    delay_cycles(POWER_STARTUP_DELAY);
}

SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
{

    DL_GPIO_initDigitalInputFeatures(KEY_PIN_18_IOMUX,
		 DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
		 DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);

    DL_GPIO_initDigitalOutputFeatures(LED1_PIN_2_IOMUX,
		 DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
		 DL_GPIO_DRIVE_STRENGTH_LOW, DL_GPIO_HIZ_DISABLE);

    DL_GPIO_setUpperPinsPolarity(KEY_PORT, DL_GPIO_PIN_18_EDGE_RISE);
    DL_GPIO_clearInterruptStatus(KEY_PORT, KEY_PIN_18_PIN);
    DL_GPIO_enableInterrupt(KEY_PORT, KEY_PIN_18_PIN);
    DL_GPIO_clearPins(LED1_PORT, LED1_PIN_2_PIN);
    DL_GPIO_enableOutput(LED1_PORT, LED1_PIN_2_PIN);

}
```

### 10.2 Related Document Links

- Source application: `empty.c`
- Source SysConfig: `empty.syscfg`
- Generated configuration: `Debug/ti_msp_dl_config.h`, `Debug/ti_msp_dl_config.c`
- Project README: `README.md`
- LaunchPad reference from README: `https://www.ti.com/tool/LP-MSPM0G3507`
- MSPM0 SDK observed in project: `mspm0_sdk@2.02.00.05`

---

**End of document**
