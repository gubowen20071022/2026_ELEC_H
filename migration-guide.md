# Feature Migration Guide

## Usage

**Purpose:** Use this document in the target project (the current MSPM0 project). It guides the AI to migrate a feature based on a feature extraction document.

**Prerequisites:**

1. A feature document generated in the source project according to the feature extraction template, such as `feature_extraction_ultrasonic_ranging.md`.
2. The current project has `development-workflow.md`.

**How to use:** Send the following prompt to the AI in the target project:

```text
I have a feature extraction document from another project:
"feature_extraction_[feature_name].md".

Please follow this feature migration guide and migrate the feature into the current project.
Use the 5 stages from `development-workflow.md` to complete the migration.
```

---

## Migration Process (7 Steps)

### Step 1: Read and Understand the Feature Document

**The AI should:**

1. Read the complete `feature_extraction_XXX.md` document.
2. Understand the feature's:
   - Hardware requirements, including peripherals, pins, clocks, interrupts, and DMA.
   - Code structure, including file list and interface functions.
   - Implementation logic, including algorithms, state machines, and interrupt handling.
   - Configuration parameters, including hardware configuration and software parameters.
   - Integration method, including initialization and main-loop calls.

**Output:**

- Feature requirement summary
- Key technical points list
- Potential conflict identification

---

### Step 2: Hardware Requirement Mapping and Conflict Check

#### 2.1 Check Current Project Resource Usage

**Files to check:**

- `BSP/Port/MSPM0/bsp_port_config.h` - occupied UART, I2C, GPIO, and DMA resources
- `README.md` - pin assignment table
- `BSP/Port/MSPM0/bsp_irq_mspm0.c` - occupied interrupts

**Checklist:**

| Resource Type | Source Project Requirement | Occupied in Current Project | Conflict? | Solution |
|---------------|----------------------------|-----------------------------|-----------|----------|
| UART0 | - | Debug UART | - | - |
| UART1 | - | Motor driver board | - | - |
| UART3 | - | OpenMV | - | - |
| I2C1 | - | OLED | - | - |
| DMA_CH0 | - | Motor UART TX | - | - |
| GPIO PA17 | - | Grayscale sensor | - | - |
| Timer0 | Required | Unused | No conflict | Available |

#### 2.2 Pin Assignment

**Principles:**

- Prefer unused GPIO pins.
- For pins that require special functions such as Timer capture, UART, or I2C, choose pins with the matching alternate function.
- Avoid pins used by existing features.

**Pin mapping table:**

| Source Project Pin | Function | Target Project Pin | Notes |
|--------------------|----------|--------------------|-------|
| [source pin] | Trig | PB0 | Select an unused GPIO |
| [source pin] | Echo | PB1 (TIMG0_C0) | Requires Timer capture |

#### 2.3 Interrupt Priority Assignment

**Interrupts already used in the current project:**

- UART0_IRQ: debug UART (low priority)
- UART1_IRQ: motor communication (high priority)
- UART3_IRQ: OpenMV (medium priority)

**New feature interrupt priority:**

- Timer0 Capture: recommended medium priority

---

### Step 3: Code Structure Mapping

#### 3.1 Three-Layer Architecture Mapping

**Target project structure:**

```text
BSP/
+-- Drivers/          # Device drivers and device logic
+-- Port/MSPM0/       # Hardware porting layer, MCU-specific
+-- Portable/         # Business logic, platform-independent
```

**Mapping rules:**

| Source Project Layer | File Characteristics | Target Project Layer | Target Path |
|----------------------|----------------------|----------------------|-------------|
| Driver layer | Device operation interfaces | Drivers | `BSP/Drivers/<ModuleName>/` |
| Hardware adaptation layer | GPIO/UART/Timer operations | Port/MSPM0 | `BSP/Port/MSPM0/bsp_port_<module>.h/c` |
| Application layer | Algorithms and business logic | Portable | `BSP/Portable/<FeatureName>/` |
| Interrupt handling | ISR functions | Port/MSPM0 | `BSP/Port/MSPM0/bsp_irq_mspm0.c` |

#### 3.2 File Naming Mapping

**Naming conventions:**

- Drivers layer: `<module_name>.h/c`, such as `ultrasonic.h`.
- Port layer: `bsp_port_<module>.h/c`, such as `bsp_port_ultrasonic.c`.
- Portable layer: `app_<feature>.h/c`, such as `app_obstacle_avoidance.c`.

**Example mapping:**

| Source File | Target File |
|-------------|-------------|
| ultrasonic_driver.h | BSP/Drivers/Ultrasonic/ultrasonic.h |
| ultrasonic_driver.c | BSP/Drivers/Ultrasonic/ultrasonic.c |
| hal_ultrasonic.h | BSP/Port/MSPM0/bsp_port_ultrasonic.h |
| hal_ultrasonic.c | BSP/Port/MSPM0/bsp_port_ultrasonic.c |
| obstacle_avoid.h | BSP/Portable/ObstacleAvoidance/app_obstacle_avoidance.h |
| obstacle_avoid.c | BSP/Portable/ObstacleAvoidance/app_obstacle_avoidance.c |

---

### Step 4: Implement by Following the 5-Stage New-Feature Workflow

Refer to `development-workflow.md` in the project root and execute the following stages:

#### Stage 1: Hardware Planning and Pin Assignment

- Hardware requirement mapping has already been completed in Step 2.
- Update `bsp_port_config.h` with macros for the new module.

#### Stage 2: Clock Configuration and Resource Allocation

- Configure peripherals with TI SysConfig (`empty.syscfg`).
- Add Timer, UART, I2C, or other required instances.
- Configure pin multiplexing (Pinmux).
- Generate code.

#### Stage 3: Driver-Layer Development

- Create the directory structure.
- Port driver code and adapt interfaces.
- Implement the Port layer using TI DriverLib APIs.
- Add interrupt service routines.

#### Stage 4: Feature-Layer Implementation

- Add initialization to `car_system_init()`.
- Add feature logic to `car_system_loop()`.
- Create a standalone feature module if needed.
- Add debug output.

#### Stage 5: Integration Testing and Verification

- Unit tests
- Feature integration tests
- Performance tests
- Long-duration stability tests

---

### Step 5: Code Adaptation Checklist

#### 5.1 Interface Function Adaptation

**Items to adapt:**

1. **Header includes**

   ```c
   // Source project
   #include "hal_gpio.h"
   #include "hal_timer.h"

   // Target project
   #include "ti_msp_dl_config.h"
   #include "bsp_port_config.h"
   #include "bsp_port_delay.h"
   ```

2. **GPIO operations**

   ```c
   // Source project
   GPIO_SetPin(TRIG_PORT, TRIG_PIN);

   // Target project
   DL_GPIO_setPins(BSP_ULTRASONIC_PORT, BSP_ULTRASONIC_TRIG_PIN);
   ```

3. **Timer operations**

   ```c
   // Source project
   TIMER_GetCaptureValue(TIMER0, CHANNEL0);

   // Target project
   DL_Timer_getCaptureCompareValue(BSP_ULTRASONIC_TIMER_INST, BSP_ULTRASONIC_TIMER_CC);
   ```

4. **Delay functions**

   ```c
   // Source project
   delay_us(10);

   // Target project
   bsp_port_delay_us(10);
   ```

5. **Interrupt enable**

   ```c
   // Source project
   NVIC_EnableInterrupt(TIMER0_IRQn);

   // Target project
   NVIC_ClearPendingIRQ(BSP_ULTRASONIC_TIMER_INT_IRQN);
   NVIC_EnableIRQ(BSP_ULTRASONIC_TIMER_INT_IRQN);
   ```

#### 5.2 Configuration Parameter Adaptation

**Add to `bsp_port_config.h`:**

```c
// ========== [Feature Name] Configuration ==========
// GPIO configuration
#define BSP_ULTRASONIC_PORT       GPIOB
#define BSP_ULTRASONIC_TRIG_PIN   DL_GPIO_PIN_0
#define BSP_ULTRASONIC_ECHO_PIN   DL_GPIO_PIN_1

// Timer configuration
#define BSP_ULTRASONIC_TIMER_INST      TIMG0
#define BSP_ULTRASONIC_TIMER_CC        DL_TIMER_CC_0_INDEX
#define BSP_ULTRASONIC_TIMER_INT_IRQN  TIMER_0_INST_INT_IRQN

// Feature parameters
#define ULTRASONIC_TRIG_PULSE_US  10
#define ULTRASONIC_MIN_DISTANCE   2
#define ULTRASONIC_MAX_DISTANCE   400
```

#### 5.3 Interrupt Service Routine Adaptation

**Add to `BSP/Port/MSPM0/bsp_irq_mspm0.c`:**

```c
#include "ultrasonic.h"
#include "bsp_port_ultrasonic.h"

void TIMER_0_INST_IRQHandler(void)
{
    switch (DL_Timer_getPendingInterrupt(BSP_ULTRASONIC_TIMER_INST)) {
        case DL_TIMER_IIDX_CC0_DN:  // Capture event
            // Port the interrupt handling logic from the source project here.
            break;
    }
}
```

---

### Step 6: Integrate into the Main Program

#### 6.1 Update System Initialization

**File:** `BSP/Portable/CarCore/car_core.c`

```c
void car_system_init(void)
{
    // Existing initialization...
    USART_Init();
    bsp_port_motor_uart_init();
    bsp_port_openmv_uart_init();
    OLED_Init();
    Grayscale_Sensor_Init();

    // Added: feature initialization
    Ultrasonic_Init();

    // Motor configuration...
    Set_Motor(MOTOR_TYPE);
    send_motor_PID(1.9, 0.2, 0.8);
    send_upload_data(false, false, true);

    printf("System initialized with Ultrasonic\r\n");
}
```

#### 6.2 Update Main Loop

**File:** `BSP/Portable/CarCore/car_core.c`

```c
void car_system_loop(void)
{
    static uint32_t ultrasonic_tick = 0;

    // Existing sensor reading...
    Grayscale_Sensor_Read_All(g_sensor_data);

    // Added: feature logic
    if (++ultrasonic_tick >= 60) {  // Trigger every 60 ms.
        ultrasonic_tick = 0;
        Ultrasonic_Trigger();
    }

    if (Ultrasonic_Data_Ready()) {
        uint16_t distance = Ultrasonic_Get_Distance();
        // Use distance data.
    }

    // Existing control logic...
    if (g_recv_flag) {
        Deal_data_real();
        g_recv_flag = 0;
    }

    update_line_speed();
    LineWalking(g_sensor_data);

    // OLED display...
}
```

#### 6.3 Add Debug Output

```c
// Add this to OLED display output.
char buffer[32];
sprintf(buffer, "D:%3dcm", distance);
OLED_ShowStr(0, 6, (unsigned char*)buffer, 1);

// Or output through UART.
printf("Distance: %d cm\r\n", distance);
```

---

### Step 7: Test and Verify

#### 7.1 Build Verification

**Checklist:**

- [ ] Build passes with no errors.
- [ ] No warnings, or only accepted warnings remain.
- [ ] Link succeeds, and Flash/RAM do not overflow.

#### 7.2 Unit Tests

Run the tests described in the "Testing and Verification" section of the feature extraction document:

1. GPIO output test
2. Timer capture test
3. Interrupt response test
4. Distance measurement accuracy test

#### 7.3 Integration Tests

**Test scenarios:**

1. Standalone feature test that does not affect other modules.
2. Multi-sensor coordination test, such as line tracking plus obstacle avoidance.
3. Long-duration stability test for at least 1 hour.

#### 7.4 Performance Verification

**Metrics to check:**

- Whether the feature works correctly.
- Whether other modules, such as line tracking and motor control, are affected.
- Whether CPU load is within a reasonable range.
- Whether memory usage exceeds expectations.

---

## Common Issues and Solutions

### Issue 1: Build Error - Header File Not Found

**Symptom:**

```text
fatal error: hal_timer.h: No such file or directory
```

**Cause:** The source project's header file does not exist in the target project.

**Solution:**

1. Check the "Dependent External Libraries / Header Files" section in the feature extraction document.
2. Replace source-project header includes with target-project headers.
3. Refer to Step 5.1, "Interface Function Adaptation".

---

### Issue 2: Pin Conflict

**Symptom:** The new feature does not work, or another feature behaves abnormally.

**Cause:** The selected pin is already used by another module.

**Solution:**

1. Recheck pin assignments in `bsp_port_config.h`.
2. Refer to the pin table in `README.md`.
3. Use unused pins.
4. Update Pinmux configuration in `empty.syscfg`.

---

### Issue 3: Interrupt Not Triggered

**Symptom:** The interrupt service routine never executes.

**Checklist:**

- [ ] Interrupt is enabled in SysConfig.
- [ ] `NVIC_EnableIRQ()` has been called.
- [ ] `NVIC_ClearPendingIRQ()` has been called.
- [ ] ISR function name matches the vector table.
- [ ] Interrupt priority is reasonable.

**Debug method:**

Add an LED toggle or a global counter in the ISR to verify whether it is called.

---

### Issue 4: Feature Works but Affects Other Modules

**Symptom:** The new feature works, but line tracking or motor control behaves abnormally.

**Possible causes:**

1. Interrupt priority is too high and preempts critical interrupts.
2. Main-loop processing takes too long and affects real-time behavior.
3. Shared resources, such as UART or DMA, conflict.

**Solution:**

1. Adjust interrupt priority. New feature interrupts should be lower than critical communication interrupts.
2. Optimize main-loop logic and reduce blocking operations.
3. Check for resource conflicts and stagger usage when possible.

---

### Issue 5: Performance Drops After Porting

**Symptom:** Ranging accuracy decreases or refresh rate becomes low.

**Possible causes:**

1. Timer clock frequency is different.
2. System clock frequency is different.
3. Interrupt response time is too long.

**Solution:**

1. Adjust the Timer prescaler to keep the required resolution.
2. Optimize interrupt handling and reduce processing time.
3. Add performance test code to locate bottlenecks.

---

## Migration Acceptance Checklist

### Code Level

- [ ] All source files are placed in the correct directories according to the three-layer architecture.
- [ ] Header includes are adapted to target-project headers.
- [ ] GPIO, Timer, and UART operations are converted to TI DriverLib APIs.
- [ ] Delay functions are converted to `bsp_port_delay_us/ms()`.
- [ ] Interrupt enable functions are adapted.
- [ ] Configuration macros are added to `bsp_port_config.h`.
- [ ] ISR is added to `bsp_irq_mspm0.c`.
- [ ] Build passes with no errors or warnings.

### Hardware Level

- [ ] Pin assignment has no conflicts.
- [ ] Peripheral instances are configured in SysConfig.
- [ ] Pinmux is configured.
- [ ] Clock configuration is correct.
- [ ] Interrupt priorities are reasonable.
- [ ] DMA channels have no conflicts.

### Feature Level

- [ ] Initialization function is added to `car_system_init()`.
- [ ] Main-loop logic is added to `car_system_loop()`.
- [ ] The feature works correctly.
- [ ] Other modules are not affected, including line tracking, motors, and OLED.
- [ ] Debug output works through UART or OLED.

### Test Level

- [ ] Unit tests pass.
- [ ] Integration tests pass.
- [ ] Performance tests meet requirements.
- [ ] Boundary-condition tests pass.
- [ ] Long-duration stability test passes for at least 1 hour.

---

## Reference Documents

1. `development-workflow.md` - detailed 5-stage development process
2. `feature-extraction-template.md` - how to extract a feature from the source project
3. `feature_extraction_XXX.md` - extraction document for a specific feature
4. `README.md` - project documentation, including pin tables and configuration notes

---

## Migration Process Summary

```text
1. Read feature document -> understand requirements
2. Hardware mapping -> check conflicts and allocate resources
3. Code mapping -> classify files into the three-layer architecture
4. Implement by following the 5 stages -> refer to `development-workflow.md`
5. Adapt code -> APIs, interfaces, and configuration
6. Integrate into main program -> initialization and main loop
7. Test and verify -> unit, integration, and performance tests
```

Following this process allows features from other projects to be migrated systematically into the current MSPM0 project while keeping the code structure clear and maintainable.

---

**End of document**
