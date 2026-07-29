# MSPM0G3507 Smart Car New-Feature Development Workflow

## Context

This document provides the team with a standardized workflow for systematically adding new features from the hardware layer to the application layer. It is based on the current project's three-layer architecture:

- **Hardware Layer:** pins, clocks, and peripheral configuration
- **Driver/BSP Layer:** hardware abstraction interfaces
- **Application Layer:** feature logic implementation

The project uses the MSPM0G3507 microcontroller and TI SysConfig for hardware configuration management.

---

## Architecture Overview

```text
+-----------------------------------------+
| Application Layer (Portable)             |
| - Line tracking algorithm, PID control   |
| - OpenMV protocol processing             |
| - Motion control logic                   |
+----------------+------------------------+
                 |
+----------------v------------------------+
| Driver Layer (Drivers)                   |
| - Motor driver-board communication       |
| - Grayscale sensor driver                |
| - OLED display driver                    |
+----------------+------------------------+
                 |
+----------------v------------------------+
| Board Port Layer (Port/MSPM0)            |
| - GPIO wrapper                           |
| - UART/I2C/DMA wrappers                  |
| - Interrupt management                   |
| - Delay service                          |
+----------------+------------------------+
                 |
+----------------v------------------------+
| Hardware Configuration Layer             |
| (SysConfig + HAL)                        |
| - Pinmux configuration                   |
| - Clock-tree configuration               |
| - Peripheral initialization              |
+-----------------------------------------+
```

---

## Complete Development Process (5 Stages)

### Stage 1: Hardware Planning and Pin Assignment

### Stage 2: Clock Configuration and Resource Allocation

### Stage 3: Driver-Layer Development

### Stage 4: Feature-Layer Implementation

### Stage 5: Integration Testing and Verification

---

## Stage 1: Hardware Planning and Pin Assignment

### 1.1 Requirement Analysis

**Task checklist:**

- [ ] Clarify hardware requirements for the new feature, such as sensors, actuators, and communication interfaces.
- [ ] List required peripheral types, such as UART, I2C, SPI, GPIO, ADC, PWM, and Timer.
- [ ] Estimate resource usage, including pin count, DMA channels, and interrupt sources.
- [ ] Check conflicts with existing features.

**Example: Add an ultrasonic ranging module**

```text
Requirement: HC-SR04 ultrasonic sensor
Hardware interfaces:
  - Trig pin: GPIO output for triggering measurement
  - Echo pin: GPIO input + Timer capture for measuring echo duration
Resource requirements:
  - 2 GPIO pins
  - 1 Timer channel in input capture mode
  - 1 external interrupt, optional for edge detection
```

### 1.2 Pin Assignment

**Procedure:**

1. **Open the pin assignment table**
   - Reference file: `README.md` or the pin table in project documentation.
   - Check occupied pins.

2. **Select suitable pins**
   - Prefer unused GPIO pins.
   - If a special function is required, such as UART, I2C, or PWM, select pins that support the required alternate function.
   - Pay attention to electrical characteristics, such as open-drain, push-pull, and 5 V tolerance.

3. **Record pin assignment**

| Feature | Pin | Alternate Function | Notes |
|---------|-----|--------------------|-------|
| Ultrasonic Trig | PB0 | GPIO output | Trigger ranging |
| Ultrasonic Echo | PB1 | TIMG0_C0 | Timer capture |

### 1.3 Update Hardware Configuration File

**File:** `BSP/Port/MSPM0/bsp_port_config.h`

```c
// ========== Ultrasonic Sensor Configuration ==========
#define BSP_ULTRASONIC_PORT       GPIOB
#define BSP_ULTRASONIC_TRIG_PIN   DL_GPIO_PIN_0
#define BSP_ULTRASONIC_ECHO_PIN   DL_GPIO_PIN_1

// Timer configuration
#define BSP_ULTRASONIC_TIMER_INST TIMG0
#define BSP_ULTRASONIC_TIMER_CC   DL_TIMER_CC_0_INDEX
```

**Key principles:**

- Keep all hardware mappings centralized in `bsp_port_config.h`.
- Use macros to make porting and modification easier.
- Add clear comments that describe the purpose.

---

## Stage 2: Clock Configuration and Resource Allocation

### 2.1 Configure Hardware with TI SysConfig

**Procedure:**

1. **Open SysConfig**
   - File: `empty.syscfg`
   - Tool: Code Composer Studio or SysConfig Standalone

2. **Add peripheral instances**
   - Click "+" in the left panel to add Timer, UART, I2C, or other peripherals.
   - Configure pin multiplexing (Pinmux).
   - Set peripheral parameters, such as baud rate, clock source, and trigger mode.

3. **Configure Timer (ultrasonic example)**

   ```text
   Add TIMG0:
     - Mode: Capture Mode
     - Clock Source: BUSCLK (32 MHz)
     - Prescaler: 32 (1 MHz, 1 us resolution)
     - Capture Edge: Both rising and falling edges
     - Interrupt: Enable Capture Interrupt

   Pin configuration:
     - TIMG0_C0 -> PB1 (Echo pin)
   ```

4. **Generate code**
   - SysConfig automatically generates `ti_msp_dl_config.c` and `ti_msp_dl_config.h`.
   - The generated files include the peripheral initialization function `SYSCFG_DL_init()`.

### 2.2 Clock System Check

**Current project clock configuration:**

| Clock Source | Frequency | Purpose |
|--------------|-----------|---------|
| CPUCLK | 32 MHz | CPU frequency |
| MFCLK | 4 MHz | UART clock source |
| BUSCLK | 32 MHz | Peripheral bus clock |
| SysTick | 1 us period | Delay service |

**Notes:**

- Confirm whether the clock source for each new peripheral is enabled.
- Timer frequency calculation: `Timer_Clock = BUSCLK / (Prescaler + 1)`.
- UART baud-rate calculation: `BaudRate = Clock / (Divisor * Oversampling)`.

### 2.3 DMA and Interrupt Resource Allocation

**Occupied resources:**

| Resource | Usage | Feature |
|----------|-------|---------|
| DMA_CH0 | Occupied | Motor UART TX |
| UART0_IRQ | Occupied | Debug UART |
| UART1_IRQ | Occupied | Motor driver-board communication |
| UART3_IRQ | Occupied | OpenMV communication |

**New resource allocation (ultrasonic example):**

- Timer0 Capture Interrupt -> `TIMG0_IRQHandler`
- Priority: medium, so critical communication interrupts are not affected.

---

## Stage 3: Driver-Layer Development

### 3.1 Create Driver File Structure

**Directory:** `BSP/Drivers/<ModuleName>/`

**Example: ultrasonic driver**

```text
BSP/Drivers/Ultrasonic/
+-- ultrasonic.h          # Driver interface header
+-- ultrasonic.c          # Driver implementation
```

### 3.2 Define Driver Interface (.h File)

**File:** `BSP/Drivers/Ultrasonic/ultrasonic.h`

```c
#ifndef __ULTRASONIC_H__
#define __ULTRASONIC_H__

#include <stdint.h>
#include <stdbool.h>

// Initialization function
void Ultrasonic_Init(void);

// Trigger ranging
void Ultrasonic_Trigger(void);

// Get distance in cm
uint16_t Ultrasonic_Get_Distance(void);

// Check whether new data is available
bool Ultrasonic_Data_Ready(void);

// Global variables updated by the interrupt service routine
extern volatile uint16_t ultrasonic_distance_cm;
extern volatile bool ultrasonic_new_data;

#endif
```

**Interface design principles:**

- Initialization function: `<Module>_Init()`
- Read function: `<Module>_Get_<Data>()`
- Write/control function: `<Module>_Set_<Param>()` or `<Module>_<Action>()`
- Status query: `<Module>_Data_Ready()`, `<Module>_Is_Busy()`

### 3.3 Implement Driver Logic (.c File)

**File:** `BSP/Drivers/Ultrasonic/ultrasonic.c`

```c
#include "ultrasonic.h"
#include "bsp_port_ultrasonic.h"
#include "bsp_port_delay.h"

volatile uint16_t ultrasonic_distance_cm = 0;
volatile bool ultrasonic_new_data = false;

void Ultrasonic_Init(void)
{
    // Initialize through the board port layer.
    bsp_port_ultrasonic_init();
    ultrasonic_distance_cm = 0;
    ultrasonic_new_data = false;
}

void Ultrasonic_Trigger(void)
{
    // Send a 10 us trigger pulse.
    bsp_port_ultrasonic_trig_high();
    bsp_port_delay_us(10);
    bsp_port_ultrasonic_trig_low();
}

uint16_t Ultrasonic_Get_Distance(void)
{
    if (ultrasonic_new_data) {
        ultrasonic_new_data = false;  // Clear flag.
        return ultrasonic_distance_cm;
    }
    return 0;  // No new data.
}

bool Ultrasonic_Data_Ready(void)
{
    return ultrasonic_new_data;
}
```

**Key points:**

- The Drivers layer does not access registers directly.
- Hardware is accessed through the board port layer.
- Global variables are used for data updated by interrupt service routines.

### 3.4 Implement the Board Port Layer

**File:** `BSP/Port/MSPM0/bsp_port_ultrasonic.h`

```c
#ifndef __BSP_PORT_ULTRASONIC_H__
#define __BSP_PORT_ULTRASONIC_H__

#include <stdint.h>
#include "ti_msp_dl_config.h"
#include "bsp_port_config.h"

// Initialization: GPIO + Timer + interrupt
void bsp_port_ultrasonic_init(void);

// GPIO control
void bsp_port_ultrasonic_trig_high(void);
void bsp_port_ultrasonic_trig_low(void);

// Timer operations
void bsp_port_ultrasonic_timer_start(void);
void bsp_port_ultrasonic_timer_stop(void);
uint32_t bsp_port_ultrasonic_timer_get_capture(void);

// Interrupt enable
void bsp_port_ultrasonic_enable_irq(void);

#endif
```

**File:** `BSP/Port/MSPM0/bsp_port_ultrasonic.c`

```c
#include "bsp_port_ultrasonic.h"

void bsp_port_ultrasonic_init(void)
{
    // Initialize GPIO for the Trig pin.
    DL_GPIO_initDigitalOutput(BSP_ULTRASONIC_TRIG_PIN);
    DL_GPIO_clearPins(BSP_ULTRASONIC_PORT, BSP_ULTRASONIC_TRIG_PIN);

    // Timer is initialized by SysConfig. Only enable interrupts here.
    bsp_port_ultrasonic_enable_irq();
}

void bsp_port_ultrasonic_trig_high(void)
{
    DL_GPIO_setPins(BSP_ULTRASONIC_PORT, BSP_ULTRASONIC_TRIG_PIN);
}

void bsp_port_ultrasonic_trig_low(void)
{
    DL_GPIO_clearPins(BSP_ULTRASONIC_PORT, BSP_ULTRASONIC_TRIG_PIN);
}

void bsp_port_ultrasonic_enable_irq(void)
{
    NVIC_ClearPendingIRQ(TIMER_0_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);
}

uint32_t bsp_port_ultrasonic_timer_get_capture(void)
{
    return DL_Timer_getCaptureCompareValue(
        BSP_ULTRASONIC_TIMER_INST,
        BSP_ULTRASONIC_TIMER_CC
    );
}
```

### 3.5 Implement the Interrupt Service Routine

**File:** `BSP/Port/MSPM0/bsp_irq_mspm0.c`

```c
#include "ultrasonic.h"
#include "bsp_port_ultrasonic.h"

static uint32_t echo_start_time = 0;
static uint32_t echo_end_time = 0;
static bool echo_rising = true;

void TIMER_0_INST_IRQHandler(void)
{
    switch (DL_Timer_getPendingInterrupt(BSP_ULTRASONIC_TIMER_INST)) {
        case DL_TIMER_IIDX_CC0_DN:  // Capture event
            if (echo_rising) {
                // Rising edge: record start time.
                echo_start_time = bsp_port_ultrasonic_timer_get_capture();
                echo_rising = false;
            } else {
                // Falling edge: record end time and calculate distance.
                echo_end_time = bsp_port_ultrasonic_timer_get_capture();

                uint32_t echo_duration_us;
                if (echo_end_time >= echo_start_time) {
                    echo_duration_us = echo_end_time - echo_start_time;
                } else {
                    // Handle Timer overflow.
                    echo_duration_us = (0xFFFFFFFF - echo_start_time) + echo_end_time;
                }

                // distance = (time * speed of sound) / 2
                // speed of sound = 340 m/s = 0.034 cm/us
                ultrasonic_distance_cm = (uint16_t)(echo_duration_us * 0.034 / 2);
                ultrasonic_new_data = true;

                echo_rising = true;  // Prepare for next measurement.
            }
            break;
    }
}
```

**Interrupt handling principles:**

- Keep the ISR as short as possible and do only necessary processing.
- Update global variables declared with `volatile`.
- Set flags and leave complex processing to the main loop.

---

## Stage 4: Feature-Layer Implementation

### 4.1 Integrate into Application Logic

**File:** `BSP/Portable/CarCore/car_core.c`

#### 4.1.1 Add Initialization Call

```c
void car_system_init(void)
{
    // Existing initialization...
    USART_Init();
    bsp_port_motor_uart_init();
    bsp_port_openmv_uart_init();
    OLED_Init();
    Grayscale_Sensor_Init();

    // Added: ultrasonic initialization
    Ultrasonic_Init();

    // Motor configuration...
    Set_Motor(MOTOR_TYPE);
    send_motor_PID(1.9, 0.2, 0.8);
    send_upload_data(false, false, true);
}
```

#### 4.1.2 Add Main-Loop Logic

```c
void car_system_loop(void)
{
    static uint32_t ultrasonic_tick = 0;

    // Existing sensor reading...
    Grayscale_Sensor_Read_All(g_sensor_data);

    // Added: trigger ultrasonic ranging every 50 ms.
    if (++ultrasonic_tick >= 50) {
        ultrasonic_tick = 0;
        Ultrasonic_Trigger();
    }

    // Added: process ultrasonic data.
    if (Ultrasonic_Data_Ready()) {
        uint16_t distance = Ultrasonic_Get_Distance();

        // Adjust car behavior according to distance.
        if (distance < 20) {
            // Too close: slow down or stop.
            g_line_speed = 200;
        } else if (distance < 50) {
            // Medium distance: normal speed.
            g_line_speed = 500;
        } else {
            // Far enough: allow faster movement.
            g_line_speed = 700;
        }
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

### 4.2 Create a Standalone Feature Module (Optional)

If the feature logic is complex, create a standalone module.

**Directory:** `BSP/Portable/ObstacleAvoidance/`

**File:** `obstacle_avoidance.h`

```c
#ifndef __OBSTACLE_AVOIDANCE_H__
#define __OBSTACLE_AVOIDANCE_H__

#include <stdint.h>
#include <stdbool.h>

// Obstacle-avoidance mode
typedef enum {
    AVOID_MODE_OFF,      // Off
    AVOID_MODE_SLOW,     // Slow down
    AVOID_MODE_STOP,     // Stop
    AVOID_MODE_DETOUR    // Detour
} AvoidMode_t;

// Initialization
void Obstacle_Avoidance_Init(void);

// Update obstacle-avoidance state, called every loop.
void Obstacle_Avoidance_Update(uint16_t distance_cm);

// Get suggested speed adjustment.
int16_t Obstacle_Get_Speed_Adjust(void);

// Get current mode.
AvoidMode_t Obstacle_Get_Mode(void);

#endif
```

**File:** `obstacle_avoidance.c`

```c
#include "obstacle_avoidance.h"
#include "ultrasonic.h"

// Distance thresholds
#define DISTANCE_STOP    15   // Stop distance
#define DISTANCE_SLOW    30   // Slow-down distance
#define DISTANCE_SAFE    50   // Safe distance

static AvoidMode_t current_mode = AVOID_MODE_OFF;
static int16_t speed_adjust = 0;

void Obstacle_Avoidance_Init(void)
{
    Ultrasonic_Init();
    current_mode = AVOID_MODE_OFF;
    speed_adjust = 0;
}

void Obstacle_Avoidance_Update(uint16_t distance_cm)
{
    if (distance_cm < DISTANCE_STOP) {
        current_mode = AVOID_MODE_STOP;
        speed_adjust = -1000;  // Full stop.
    } else if (distance_cm < DISTANCE_SLOW) {
        current_mode = AVOID_MODE_SLOW;
        speed_adjust = -300;   // Slow down.
    } else if (distance_cm < DISTANCE_SAFE) {
        current_mode = AVOID_MODE_SLOW;
        speed_adjust = -100;   // Slight slow down.
    } else {
        current_mode = AVOID_MODE_OFF;
        speed_adjust = 0;      // No adjustment.
    }
}

int16_t Obstacle_Get_Speed_Adjust(void)
{
    return speed_adjust;
}

AvoidMode_t Obstacle_Get_Mode(void)
{
    return current_mode;
}
```

**Integrate into the main loop:**

```c
void car_system_loop(void)
{
    // ... Sensor reading ...

    // Ultrasonic ranging
    if (ultrasonic_tick++ >= 50) {
        ultrasonic_tick = 0;
        Ultrasonic_Trigger();
    }

    if (Ultrasonic_Data_Ready()) {
        uint16_t dist = Ultrasonic_Get_Distance();
        Obstacle_Avoidance_Update(dist);  // Update obstacle-avoidance state.
    }

    // Apply obstacle-avoidance adjustment.
    int16_t base_speed = g_line_speed;
    int16_t adjusted_speed = base_speed + Obstacle_Get_Speed_Adjust();

    // Line tracking control using adjusted speed.
    LineWalking_WithSpeed(g_sensor_data, adjusted_speed);

    // ... Other logic ...
}
```

### 4.3 Parameter Configuration and Debugging

**Add configuration parameters (optional):**

Create `config.h` for global configuration:

```c
// ========== Obstacle Avoidance Configuration ==========
#define OBSTACLE_ENABLE          1       // 1 = enable obstacle avoidance
#define OBSTACLE_DISTANCE_STOP   15      // Stop distance in cm
#define OBSTACLE_DISTANCE_SLOW   30      // Slow-down distance in cm
#define OBSTACLE_UPDATE_MS       50      // Update period in ms

// ========== Line Tracking Configuration ==========
#define LINETRACK_KP             500
#define LINETRACK_KI             0
#define LINETRACK_KD             0
```

**Debug output:**

```c
void car_system_loop(void)
{
    // ... Feature logic ...

    // Output debug information every 500 loops.
    if (++debug_tick >= 500) {
        debug_tick = 0;
        printf("Distance: %d cm, Mode: %d, Speed: %d\r\n",
               Ultrasonic_Get_Distance(),
               Obstacle_Get_Mode(),
               adjusted_speed);
    }
}
```

---

## Stage 5: Integration Testing and Verification

### 5.1 Unit Tests (Drivers Layer)

**Test file:** `Tests/test_ultrasonic.c` (optional)

```c
void test_ultrasonic_basic(void)
{
    printf("Testing Ultrasonic Module...\r\n");

    Ultrasonic_Init();

    for (int i = 0; i < 10; i++) {
        Ultrasonic_Trigger();
        bsp_port_delay_ms(60);  // Wait for echo.

        if (Ultrasonic_Data_Ready()) {
            uint16_t dist = Ultrasonic_Get_Distance();
            printf("Measurement %d: %d cm\r\n", i + 1, dist);
        } else {
            printf("Measurement %d: No echo\r\n", i + 1);
        }
    }

    printf("Test completed.\r\n");
}
```

**Test checklist:**

- [ ] GPIO output test, observing the Trig pin with an oscilloscope.
- [ ] Timer capture test, manually triggering the Echo signal.
- [ ] Interrupt response test, verifying that the ISR is called correctly.
- [ ] Distance calculation accuracy, comparing with actual distance.

### 5.2 Feature Integration Tests

**Test scenario 1: basic obstacle avoidance**

```text
Steps:
1. Place the car in an open area and start line tracking.
2. Place an obstacle 20 cm in front of the car.
3. Observe whether the car slows down.

Expected:
- When distance < 20 cm, speed decreases to 200.
- When distance is 20-50 cm, speed decreases to 500.
- When distance > 50 cm, normal speed 700 is restored.
```

**Test scenario 2: multi-sensor coordination**

```text
Steps:
1. Let the car track a black line.
2. Place an obstacle 50 cm in front of it.
3. Observe coordination between line tracking and obstacle avoidance.

Expected:
- Line tracking PID works correctly.
- Obstacle-avoidance speed adjustment takes effect.
- No jitter or conflict occurs.
```

**Test scenario 3: boundary conditions**

```text
Test items:
- Distance measurement limits, 2 cm to 400 cm.
- No-echo condition, such as out of range or sound absorption.
- High-frequency ranging, such as triggering every 10 ms.
- Motor noise interference.

Expected:
- Out-of-range values return 0 or the maximum value.
- No echo does not affect other functions.
- High-frequency ranging does not lose data.
- Interference resistance is acceptable.
```

### 5.3 Performance Tests

**Metrics:**

| Metric | Target | Test Method |
|--------|--------|-------------|
| Ranging accuracy | +/- 2 cm | Compare with actual distance |
| Response time | < 100 ms | Time from obstacle appearance to speed reduction |
| Refresh rate | >= 20 Hz | Number of measurements per second |
| CPU usage | < 5% | Main-loop period change |
| Memory usage | < 500 B | Count global variables + stack |

**Performance test code:**

```c
void performance_test(void)
{
    uint32_t start_time = DL_Timer_getTimerCount(TIMER_INST);

    // Perform 100 measurements.
    for (int i = 0; i < 100; i++) {
        Ultrasonic_Trigger();
        while (!Ultrasonic_Data_Ready());
        uint16_t dist = Ultrasonic_Get_Distance();
    }

    uint32_t end_time = DL_Timer_getTimerCount(TIMER_INST);
    uint32_t elapsed_us = end_time - start_time;

    printf("100 measurements took %lu us\r\n", elapsed_us);
    printf("Average: %lu us per measurement\r\n", elapsed_us / 100);
}
```

### 5.4 Integration Verification Checklist

**Hardware-layer verification:**

- [ ] Pin configuration is correct, checked with a multimeter or oscilloscope.
- [ ] Clock configuration is correct, including Timer frequency.
- [ ] Interrupt priority is reasonable and has no conflicts.
- [ ] Power supply is sufficient for the sensor operating current.

**Driver-layer verification:**

- [ ] Initialization function has no errors.
- [ ] Read/write interfaces work correctly.
- [ ] Interrupt service routine is triggered correctly.
- [ ] Data format matches expectations.

**Feature-layer verification:**

- [ ] Feature logic satisfies requirements.
- [ ] No conflicts with other modules.
- [ ] Parameters are configured reasonably.
- [ ] Exception handling is complete.

**System integration verification:**

- [ ] Startup flow is normal.
- [ ] Main loop runs stably.
- [ ] Multiple sensors work together correctly.
- [ ] Long-duration run does not crash.

### 5.5 Debugging Tools and Tips

**1. UART debug output**

```c
// Add prints at key points.
printf("[INIT] Ultrasonic initialized\r\n");
printf("[TRIG] Trigger sent\r\n");
printf("[ISR] Rising edge at %lu us\r\n", echo_start_time);
printf("[DATA] Distance: %d cm\r\n", ultrasonic_distance_cm);
```

**2. OLED real-time display**

```c
char buffer[32];
sprintf(buffer, "D:%3dcm M:%d", distance, mode);
OLED_ShowStr(0, 4, (unsigned char*)buffer, 1);
```

**3. LED indicator**

```c
// Blink LED when distance < 20 cm.
if (distance < 20) {
    DL_GPIO_togglePins(LED_PORT, LED_PIN);
}
```

**4. CCS debugger**

- Set a breakpoint at ISR entry.
- Watch variables such as `echo_start_time` and `echo_end_time`.
- Step through the distance calculation logic.

**5. Oscilloscope analysis**

- CH1: Trig signal, expected to be a 10 us pulse.
- CH2: Echo signal, where pulse width is round-trip time.
- Trigger mode: rising edge on the Trig signal.

---

## Best Practices and Design Principles

### 1. Code Organization Principles

**Three-layer separation:**

```text
Portable (feature logic)
  -> Calls interfaces and ignores hardware details
Drivers (device drivers)
  -> Calls the Port layer and does not directly access registers
Port/MSPM0 (board port layer)
  -> The only layer allowed to access registers and HAL
Hardware (registers/HAL)
```

**File naming conventions:**

- Drivers layer: `<module_name>.c/h`, such as `ultrasonic.c`.
- Port layer: `bsp_port_<module>.c/h`, such as `bsp_port_ultrasonic.c`.
- Feature layer: `app_<function>.c/h`, such as `app_obstacle_avoidance.c`.
- Configuration file: `bsp_port_config.h`, centralized hardware mapping.
- Interrupt file: `bsp_irq_mspm0.c`, centralized interrupt management.

### 2. Interface Design Principles

**Initialization functions:**

```c
void <Module>_Init(void);                    // Drivers-layer initialization
void bsp_port_<module>_init(void);           // Port-layer initialization
```

**Read/write functions:**

```c
// Read data.
<Type> <Module>_Get_<Data>(void);            // Example: Ultrasonic_Get_Distance()

// Write/control.
void <Module>_Set_<Param>(<Type> value);     // Example: Motor_Set_Speed(500)
void <Module>_<Action>(void);                // Example: Ultrasonic_Trigger()
```

**Status query:**

```c
bool <Module>_Data_Ready(void);              // Data-ready flag
bool <Module>_Is_Busy(void);                 // Busy state
<State> <Module>_Get_State(void);            // Get state machine state
```

### 3. Interrupt Handling Principles

**Do:**

- Keep ISRs short and return quickly.
- Only read or clear hardware flags.
- Update global variables declared with `volatile`.
- Set software flags.

**Do not:**

- Perform complex calculations; leave them to the main loop.
- Use blocking delays such as `delay_ms()`.
- Call `printf`, because UART may conflict.
- Access non-atomic variables unsafely.

**Interrupt-to-main-loop communication pattern:**

```c
// Interrupt service routine
void ISR_Handler(void) {
    g_data = read_hardware();  // Read data.
    g_flag = true;             // Set flag.
}

// Main loop
void main_loop(void) {
    if (g_flag) {
        g_flag = false;        // Clear flag.
        process(g_data);       // Process data.
    }
}
```

### 4. Variable Declaration Rules

**Global variables:**

```c
// Driver module internal state, static to limit scope.
static uint32_t module_internal_state;

// Data exposed for external reading, extern + volatile.
volatile uint16_t module_public_data;

// Configuration parameter, const.
const uint16_t MODULE_THRESHOLD = 100;
```

**When to use `volatile`:**

- Variables modified by interrupt service routines.
- Buffers used by DMA operations.
- Hardware register mappings.
- Shared variables across threads, if an RTOS is used.

### 5. Error Handling

**Return-value conventions:**

```c
// Success/failure.
int Module_Init(void);  // 0 = success, -1 = failure

// Data validity.
uint16_t Module_Get_Data(void);  // 0 = invalid/error, >0 = valid value

// Boolean state.
bool Module_Is_Ready(void);  // true/false
```

**Timeout handling:**

```c
uint16_t Ultrasonic_Get_Distance_Timeout(uint32_t timeout_ms)
{
    uint32_t start_time = get_systick();

    Ultrasonic_Trigger();

    while (!Ultrasonic_Data_Ready()) {
        if ((get_systick() - start_time) > timeout_ms) {
            return 0;  // Return 0 on timeout.
        }
    }

    return Ultrasonic_Get_Distance();
}
```

### 6. Memory Management

**Avoid dynamic allocation:**

- Do not use `malloc()` or `free()`.
- Use static arrays or global variables.
- Allocate buffers in advance.

**Stack usage notes:**

- Avoid large local arrays.
- Limit recursion depth.
- Minimize stack usage in ISRs.

### 7. Performance Optimization

**Reduce main-loop load:**

```c
// Bad: trigger on every loop.
void main_loop(void) {
    Ultrasonic_Trigger();
    uint16_t dist = Ultrasonic_Get_Distance();
}

// Good: trigger only when needed.
void main_loop(void) {
    static uint32_t tick = 0;
    if (++tick >= 50) {  // Trigger every 50 ms.
        tick = 0;
        Ultrasonic_Trigger();
    }
}
```

**Use DMA to accelerate data transfer:**

- UART TX for sending large amounts of data.
- UART RX for continuous reception into a buffer.
- ADC for multi-channel sampling.

**Reuse Timer resources:**

- Multiple CC channels on the same Timer.
- PWM and input capture sharing the same Timer when supported.

---

## Common Issues and Solutions

### Issue 1: Pin Conflict

**Symptom:** Other features behave abnormally after configuring a new peripheral.

**Cause:** Pin multiplexing conflict.

**Solution:**

1. Check pin assignments in `empty.syscfg`.
2. Refer to the datasheet and select unused pins.
3. Update macros in `bsp_port_config.h`.

### Issue 2: Interrupt Not Triggered

**Symptom:** ISR never executes.

**Checklist:**

- [ ] Interrupt is enabled in SysConfig.
- [ ] NVIC interrupt is enabled with `NVIC_EnableIRQ()`.
- [ ] Interrupt flag is cleared with `NVIC_ClearPendingIRQ()`.
- [ ] ISR function name is correct and matches the vector table in the startup file.
- [ ] Interrupt priority is configured reasonably.

**Debug method:**

```c
void ISR_Handler(void) {
    // Toggle LED to verify that the ISR is called.
    DL_GPIO_togglePins(LED_PORT, LED_PIN);

    // Handle interrupt...
}
```

### Issue 3: Unstable Data

**Symptom:** Sensor readings jump or contain heavy noise.

**Possible causes and solutions:**

1. **Hardware interference**
   - Check whether the power supply is stable and add decoupling capacitors.
   - Keep signal wires away from motor wires.
   - Add hardware filtering circuits.

2. **Software filtering**

   ```c
   #define FILTER_SIZE 5
   uint16_t distance_filter[FILTER_SIZE];
   uint8_t filter_index = 0;

   void add_sample(uint16_t sample) {
       distance_filter[filter_index++] = sample;
       if (filter_index >= FILTER_SIZE) filter_index = 0;
   }

   uint16_t get_filtered_value(void) {
       uint32_t sum = 0;
       for (int i = 0; i < FILTER_SIZE; i++) {
           sum += distance_filter[i];
       }
       return sum / FILTER_SIZE;
   }
   ```

3. **Boundary checks**

   ```c
   if (distance < MIN_VALID || distance > MAX_VALID) {
       return last_valid_distance;  // Use last valid value.
   }
   ```

### Issue 4: Communication Protocol Parsing Error

**Symptom:** Data frame parsing occasionally fails.

**Solutions:**

1. **Add checksum**

   ```c
   uint8_t calc_checksum(uint8_t *data, uint8_t len) {
       uint8_t sum = 0;
       for (int i = 0; i < len; i++) {
           sum += data[i];
       }
       return sum;
   }
   ```

2. **Validate frame header and tail**

   ```c
   if (data[0] == FRAME_HEAD && data[len - 1] == FRAME_TAIL) {
       // Parse data.
   }
   ```

3. **Timeout and retry**

   ```c
   void send_with_retry(uint8_t *data, uint8_t len) {
       for (int i = 0; i < 3; i++) {
           uart_send(data, len);
           if (wait_for_ack(100)) {  // 100 ms timeout.
               return;  // Success.
           }
       }
       // Failure handling.
   }
   ```

### Issue 5: System Hang or Crash

**Possible causes:**

1. **Stack overflow**
   - Check stack size in the linker script.
   - Reduce local variables and recursion depth.

2. **Watchdog reset**
   - Main loop is stuck in a dead loop or blocking `while`.
   - Interrupt frequency is too high, and the CPU cannot respond.

3. **Memory corruption**
   - Array out-of-bounds access.
   - Wild pointer access.

**Debugging tip:**

```c
// Add heartbeat output at key points.
void main_loop(void) {
    static uint32_t heartbeat = 0;
    if (++heartbeat >= 1000) {
        heartbeat = 0;
        printf("Heartbeat: OK\r\n");  // If output stops, the code is stuck before this point.
    }

    // ... Feature code ...
}
```

---

## Complete Development Checklist

### Stage 1: Hardware Planning

- [ ] Requirement analysis completed and required hardware interfaces are clear.
- [ ] Pin assignment table updated with no conflicts.
- [ ] New module macros added to `bsp_port_config.h`.
- [ ] Datasheet checked for pin alternate-function capability.
- [ ] Electrical parameters checked, including voltage, current, and frequency.

### Stage 2: Clock Configuration

- [ ] Peripheral instances added with SysConfig.
- [ ] Pin multiplexing (Pinmux) configured.
- [ ] Peripheral parameters set, including baud rate, clock source, and prescaler.
- [ ] Code generated and `SYSCFG_DL_init()` verified.
- [ ] Clock tree checked and clock sources confirmed enabled.
- [ ] DMA and interrupt resources allocated without conflicts.

### Stage 3: Driver Development

- [ ] Driver directory `BSP/Drivers/<Module>/` created.
- [ ] Driver interface `.h` file defined.
- [ ] Driver logic `.c` file implemented.
- [ ] Port-layer adaptation files created: `BSP/Port/MSPM0/bsp_port_<module>.h/c`.
- [ ] Interrupt service routine implemented in `bsp_irq_mspm0.c`.
- [ ] Build passes with no warnings.

### Stage 4: Feature Integration

- [ ] Initialization call added to `car_system_init()`.
- [ ] Feature logic added to `car_system_loop()`.
- [ ] Standalone feature module created if needed.
- [ ] Parameter configuration added, such as `config.h`.
- [ ] Debug output added through UART or OLED.
- [ ] Code reviewed and logic confirmed correct.

### Stage 5: Test Verification

- [ ] Drivers-layer unit tests pass.
- [ ] Feature integration tests pass.
- [ ] Performance tests meet requirements.
- [ ] Boundary-condition tests completed.
- [ ] Long-duration stability test for at least 1 hour completed.
- [ ] Code comments completed.
- [ ] Project README updated.

---

## Quick Reference

### Key File Paths

| File | Path | Purpose |
|------|------|---------|
| Main program | `empty.c` | Program entry |
| System initialization | `BSP/Portable/CarCore/car_core.c` | Initialization + main loop |
| Hardware configuration | `BSP/Port/MSPM0/bsp_port_config.h` | Pin/peripheral mapping |
| Interrupt management | `BSP/Port/MSPM0/bsp_irq_mspm0.c` | All ISRs |
| SysConfig | `empty.syscfg` | Visual hardware configuration |

### Common Code Templates

**GPIO read/write:**

```c
DL_GPIO_setPins(PORT, PIN);         // Output high
DL_GPIO_clearPins(PORT, PIN);       // Output low
DL_GPIO_togglePins(PORT, PIN);      // Toggle
uint32_t val = DL_GPIO_readPins(PORT, PIN);  // Read
```

**UART transmit:**

```c
DL_UART_Main_transmitData(UART_INST, data);  // Transmit one byte
// For DMA transmit, see the example in bsp_port_motor_uart.c.
```

**Timer operations:**

```c
DL_Timer_startCounter(TIMER_INST);                    // Start
DL_Timer_stopCounter(TIMER_INST);                     // Stop
uint32_t val = DL_Timer_getCaptureCompareValue(...);  // Read capture value
```

**Delay:**

```c
bsp_port_delay_us(100);   // Microsecond delay
bsp_port_delay_ms(10);    // Millisecond delay
```

### Debug Commands

**CCS console commands:**

```text
reset                     // Reset MCU
load                      // Download program
run                       // Run
halt                      // Pause
step                      // Step
```

**Serial monitoring:**

```powershell
# Windows PowerShell
mode COM3 BAUD=115200 PARITY=N DATA=8 STOP=1
Get-Content COM3 -Wait
```

```bash
# Linux/macOS
screen /dev/ttyUSB0 115200
# Or use minicom.
minicom -D /dev/ttyUSB0 -b 115200
```

---

## Summary

This workflow provides a complete development process from the hardware layer to the application layer:

1. **Stage 1: Hardware planning** - Pin assignment and resource checks
2. **Stage 2: Clock configuration** - SysConfig configuration and clock-tree verification
3. **Stage 3: Driver development** - Three-layer architecture implementation and interrupt handling
4. **Stage 4: Feature integration** - Main-loop integration and standalone module development
5. **Stage 5: Test verification** - Unit tests, integration tests, and performance verification

**Key design principles:**

- Three-layer separation: Portable / Drivers / Port
- Consistent interfaces: Init / Get / Set naming conventions
- Centralized configuration: `bsp_port_config.h`
- Efficient interrupts: fast handling and flag-driven processing

Following this workflow makes it possible to add new features systematically while keeping the code structure clear and maintainable.
