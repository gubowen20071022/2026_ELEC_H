# Line Tracking Encoder Timing Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Restore reliable ARC line tracking while collecting both wheel encoders with GPIO hardware interrupts and updating speed/odometry from a 50 ms hardware timer.

**Architecture:** E1A/PB19 and E2A/PA22 generate rising-edge GPIO interrupts; E1B/PA21 and E2B/PB20 are sampled for direction. A new TIMG0-backed port module publishes 50 ms sample events, while the race controller keeps line tracking on its independent 10 ms path and runs MPU/OLED work afterward.

**Tech Stack:** C11 host tests with MinGW GCC, TI MSPM0 DriverLib, SysConfig 1.25.0, TI Arm Clang 4.0.4 LTS, MSPM0 SDK 2.09.

## Global Constraints

- Preserve physical wiring: E1A/PB19, E1B/PA21, E2A/PA22, E2B/PB20, TB6612 STBY/PB18, PWM/PB2 and PB3.
- Grayscale polarity remains `0 = black`, `1 = white`.
- K1 starts timing; motors remain stopped for 0.5 s and then ARC tracking begins.
- Finish-bar detection must brake immediately and freeze elapsed time.
- Encoder ISR code performs integer counting only; speed and floating-point odometry stay in the main loop.
- Speed sampling period is exactly 50 ms; line tracking period remains 10 ms.
- Keep initialization and background service for OLED, MPU6050, stepper motor, buzzer, UART, and other retained modules.
- Do not add application logic to `empty.c`.
- Persist peripheral changes in `empty.syscfg`; do not hand-edit generated `Debug/syscfg` files.

---

## File Structure

- `BSP/Drivers/WheelEncoder/wheel_encoder.c`: convert encoder decoding from four-channel x4 quadrature transitions to A-rising/B-direction counting.
- `BSP/Port/MSPM0/bsp_port_wheel_encoder.c`: configure only E1A/E2A rising-edge interrupts and clear only their statuses.
- `BSP/Port/MSPM0/bsp_port_encoder_sample_timer.h`: expose the 50 ms timer event interface.
- `BSP/Port/MSPM0/bsp_port_encoder_sample_timer.c`: own TIMG0 interrupt status, event accumulation, counter start, and reset.
- `BSP/Port/MSPM0/bsp_irq_mspm0.c`: route GPIO Group 1 and TIMG0 IRQs to their port/driver handlers.
- `BSP/Portable/VehicleMotion/vehicle_odometry.h`: declare 364 counts per wheel revolution for A-rising counting.
- `BSP/Portable/RaceController/race_controller.c`: separate 10 ms line control from 50 ms speed control and move background work after motion control.
- `BSP/Portable/RaceController/race_controller_config.h`: declare the line period, timer period, and initial forward command.
- `empty.syscfg`: disable K1 interrupt, set encoder pin interrupt policy, and allocate TIMG0 Basic Periodic at 50 ms.
- `tests/stubs/wheel_encoder_port/ti_msp_dl_config.h`: model the GPIO and timer DriverLib boundary used by host port tests.
- `tests/wheel_encoder_test.c`: verify B-phase direction counting on A rising events.
- `tests/wheel_encoder_port_test.c`: verify observable encoder interrupt configuration and source filtering.
- `tests/encoder_sample_timer_port_test.c`: verify 50 ms timer event publication and consumption.
- `tests/vehicle_odometry_test.c`: verify 364 counts equals one wheel circumference.
- `tests/race_controller_drive_test.c`: verify fast tracking without a speed event, 50 ms speed updates, and foreground-before-MPU ordering.
- `tests/race_motor_output_test.c`: retain start-bar-to-PWM integration coverage with the timer boundary stubbed.

---

### Task 1: Single-edge wheel encoder counting

**Files:**
- Modify: `tests/wheel_encoder_test.c`
- Modify: `tests/wheel_encoder_port_test.c`
- Modify: `tests/stubs/wheel_encoder_port/ti_msp_dl_config.h`
- Modify: `BSP/Drivers/WheelEncoder/wheel_encoder.c`
- Modify: `BSP/Port/MSPM0/bsp_port_wheel_encoder.c`

**Interfaces:**
- Consumes: `bsp_port_wheel_encoder_take_irq_sources()` and `bsp_port_wheel_encoder_read_levels()`.
- Produces: unchanged public API `WheelEncoder_Init`, `WheelEncoder_Reset`, `WheelEncoder_GetCounts`, and `WheelEncoder_IRQHandler`.

- [ ] **Step 1: Write failing A-rising direction tests**

Replace four-transition expectations with one count per IRQ and literal expectations:

```c
g_left_ab = 0x03U;  /* A high, B high */
g_irq_sources = WHEEL_ENCODER_IRQ_LEFT;
WheelEncoder_IRQHandler();
WheelEncoder_GetCounts(&left, &right);
assert(left == -1);
assert(right == 0);

g_right_ab = 0x02U; /* A high, B low */
g_irq_sources = WHEEL_ENCODER_IRQ_RIGHT;
WheelEncoder_IRQHandler();
WheelEncoder_GetCounts(&left, &right);
assert(left == -1);
assert(right == 1);
```

Extend the port fake so it records enabled masks and polarity, then require PB19 and PA22 only:

```c
assert((g_test_enabled_gpio_b & DL_GPIO_PIN_19) != 0U);
assert((g_test_enabled_gpio_b & DL_GPIO_PIN_20) == 0U);
assert((g_test_enabled_gpio_a & DL_GPIO_PIN_22) != 0U);
assert((g_test_enabled_gpio_a & DL_GPIO_PIN_21) == 0U);
assert((g_test_polarity_b & DL_GPIO_PIN_19_EDGE_RISE) != 0U);
assert((g_test_polarity_a & DL_GPIO_PIN_22_EDGE_RISE) != 0U);
```

- [ ] **Step 2: Run the two tests and verify they fail for x4/double-edge behavior**

Run:

```powershell
gcc -std=c11 -Wall -Wextra -Itests/stubs/wheel_encoder_port -I. tests/wheel_encoder_test.c BSP/Drivers/WheelEncoder/wheel_encoder.c -o Debug/tests/wheel_encoder_test.exe
Debug/tests/wheel_encoder_test.exe
gcc -std=c11 -Wall -Wextra -Itests/stubs/wheel_encoder_port -I. tests/wheel_encoder_port_test.c BSP/Port/MSPM0/bsp_port_wheel_encoder.c -o Debug/tests/wheel_encoder_port_test.exe
Debug/tests/wheel_encoder_port_test.exe
```

Expected: the driver count assertion and port edge/mask assertions fail because current code uses transition decoding and four double-edge IRQ inputs.

- [ ] **Step 3: Implement minimal single-edge behavior**

Remove transition history and decode tables. For each published A-phase source, use the sampled B bit:

```c
static int32_t direction_delta(uint8_t ab)
{
    return ((ab & 0x01U) != 0U) ? -1 : 1;
}
```

In the port, disable output on all four encoder pins, configure input with hysteresis, set rising polarity only on PB19/PA22, and enable/clear only those two interrupt masks. Keep B inputs readable but non-interrupting.

- [ ] **Step 4: Run both encoder tests and verify they pass**

Run the commands from Step 2.

Expected: both executables print `PASS` and exit 0.

- [ ] **Step 5: Commit the isolated encoder behavior**

```powershell
git add BSP/Drivers/WheelEncoder/wheel_encoder.c BSP/Port/MSPM0/bsp_port_wheel_encoder.c tests/wheel_encoder_test.c tests/wheel_encoder_port_test.c tests/stubs/wheel_encoder_port/ti_msp_dl_config.h
git commit -m "fix: reduce wheel encoder interrupt load"
```

### Task 2: 50 ms hardware sample event

**Files:**
- Create: `tests/encoder_sample_timer_port_test.c`
- Create: `BSP/Port/MSPM0/bsp_port_encoder_sample_timer.h`
- Create: `BSP/Port/MSPM0/bsp_port_encoder_sample_timer.c`
- Modify: `tests/stubs/wheel_encoder_port/ti_msp_dl_config.h`
- Modify: `BSP/Port/MSPM0/bsp_irq_mspm0.c`

**Interfaces:**
- Produces: `bool bsp_port_encoder_sample_timer_init(void)`.
- Produces: `void bsp_port_encoder_sample_timer_reset(void)`.
- Produces: `uint32_t bsp_port_encoder_sample_timer_take_ticks(void)`.
- Produces: `void bsp_port_encoder_sample_timer_irq_handler(void)`.

- [ ] **Step 1: Write a failing timer event test**

The test fake returns a ZERO interrupt and observes counter/NVIC setup:

```c
assert(bsp_port_encoder_sample_timer_init());
assert(g_test_timer_started);
assert(g_test_timer_irq_enabled);

bsp_port_encoder_sample_timer_irq_handler();
bsp_port_encoder_sample_timer_irq_handler();
assert(bsp_port_encoder_sample_timer_take_ticks() == 2U);
assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);

bsp_port_encoder_sample_timer_irq_handler();
bsp_port_encoder_sample_timer_reset();
assert(bsp_port_encoder_sample_timer_take_ticks() == 0U);
```

- [ ] **Step 2: Compile and verify the timer test fails because the interface does not exist**

Run:

```powershell
gcc -std=c11 -Wall -Wextra -Itests/stubs/wheel_encoder_port -I. tests/encoder_sample_timer_port_test.c BSP/Port/MSPM0/bsp_port_encoder_sample_timer.c -o Debug/tests/encoder_sample_timer_port_test.exe
```

Expected: compilation fails because the timer header/source API is not present.

- [ ] **Step 3: Implement the event-only port module and IRQ routing**

Use generated `ENCODER_SAMPLE_TIMER_INST` and IRQ macros. The handler accepts only ZERO events and saturates the pending count:

```c
void bsp_port_encoder_sample_timer_irq_handler(void)
{
    if (DL_TimerG_getPendingInterrupt(ENCODER_SAMPLE_TIMER_INST) ==
        DL_TIMER_IIDX_ZERO) {
        if (g_pending_ticks != UINT32_MAX) {
            g_pending_ticks++;
        }
    }
}
```

Initialization clears pending state, clears/enables NVIC, and starts the TIMG0 counter. `take_ticks` atomically exchanges the accumulated tick count using a short PRIMASK critical section.

Route the generated timer ISR:

```c
void ENCODER_SAMPLE_TIMER_INST_IRQHandler(void)
{
    bsp_port_encoder_sample_timer_irq_handler();
}
```

- [ ] **Step 4: Compile and run the timer test**

Run the command from Step 2, then:

```powershell
Debug/tests/encoder_sample_timer_port_test.exe
```

Expected: `encoder_sample_timer_port_test: PASS`.

- [ ] **Step 5: Commit the timer boundary**

```powershell
git add BSP/Port/MSPM0/bsp_port_encoder_sample_timer.c BSP/Port/MSPM0/bsp_port_encoder_sample_timer.h BSP/Port/MSPM0/bsp_irq_mspm0.c tests/encoder_sample_timer_port_test.c tests/stubs/wheel_encoder_port/ti_msp_dl_config.h
git commit -m "feat: add encoder sample timer events"
```

### Task 3: Correct odometry resolution

**Files:**
- Modify: `tests/vehicle_odometry_test.c`
- Modify: `BSP/Portable/VehicleMotion/vehicle_odometry.h`

**Interfaces:**
- Produces: `VEHICLE_COUNTS_PER_WHEEL_REV == 364U`.
- Keeps: `VehicleOdometry_Update` public behavior and units.

- [ ] **Step 1: Write the failing one-revolution test**

Add a literal physical expectation:

```c
VehicleOdometry_Init(&odometry, 0U, 0, 0);
VehicleOdometry_Update(&odometry, 1000U, -364, 364);
assert(VehicleOdometry_GetSample(&odometry, &sample));
assert(fabsf(sample.distance_m - 0.20420352f) < 0.00001f);
assert(fabsf(sample.speed_mps - 0.20420352f) < 0.00001f);
```

- [ ] **Step 2: Run and verify the old x4 constant makes the test fail**

Run:

```powershell
gcc -std=c11 -Wall -Wextra -I. tests/vehicle_odometry_test.c BSP/Portable/VehicleMotion/vehicle_odometry.c -lm -o Debug/tests/vehicle_odometry_test.exe
Debug/tests/vehicle_odometry_test.exe
```

Expected: distance is one quarter of the wheel circumference.

- [ ] **Step 3: Change the counting factor to one**

```c
#define VEHICLE_ENCODER_COUNTING_FACTOR 1U
#define VEHICLE_COUNTS_PER_WHEEL_REV \
    (VEHICLE_ENCODER_PPR * VEHICLE_MOTOR_GEAR_RATIO * \
     VEHICLE_ENCODER_COUNTING_FACTOR)
```

- [ ] **Step 4: Run the odometry test and verify it passes**

Run the commands from Step 2.

- [ ] **Step 5: Commit the odometry correction**

```powershell
git add BSP/Portable/VehicleMotion/vehicle_odometry.h tests/vehicle_odometry_test.c
git commit -m "fix: scale odometry for single-edge encoder counts"
```

### Task 4: Decouple line and speed control scheduling

**Files:**
- Modify: `tests/race_controller_drive_test.c`
- Modify: `tests/race_motor_output_test.c`
- Modify: `BSP/Portable/RaceController/race_controller.c`
- Modify: `BSP/Portable/RaceController/race_controller_config.h`

**Interfaces:**
- Consumes: `bsp_port_encoder_sample_timer_init/reset/take_ticks`.
- Produces: 10 ms line/finish control independent of 50 ms speed samples.
- Produces: cached `int16_t` forward command initialized to 300 at motion start.

- [ ] **Step 1: Write failing scheduling tests**

Add timer stubs and assert the line loop runs before a timer event:

```c
static uint32_t g_encoder_sample_ticks;
static uint32_t g_odometry_read_count;

bool bsp_port_encoder_sample_timer_init(void) { return true; }
void bsp_port_encoder_sample_timer_reset(void) { g_encoder_sample_ticks = 0U; }
uint32_t bsp_port_encoder_sample_timer_take_ticks(void)
{
    uint32_t ticks = g_encoder_sample_ticks;
    g_encoder_sample_ticks = 0U;
    return ticks;
}

run_at(610U);
assert(g_line_call_count == 1U);
assert(g_last_forward_command == RACE_STARTUP_FORWARD_COMMAND);
assert(g_odometry_read_count == 1U); /* initial baseline only */

g_encoder_sample_ticks = 1U;
run_at(650U);
assert(g_odometry_read_count == 2U);
```

Record foreground and attitude sequence numbers, then assert the line call sequence is smaller than the MPU task sequence in the same loop.

- [ ] **Step 2: Compile and verify the tests fail against the coupled scheduler**

Run:

```powershell
gcc -std=c11 -Wall -Wextra -I. tests/race_controller_drive_test.c BSP/Portable/RaceController/race_controller.c BSP/Portable/LineTracker/arc_line_tracker.c BSP/Portable/VehicleMotion/race_motion_profile.c BSP/Portable/VehicleMotion/vehicle_odometry.c BSP/Portable/VehicleMotion/vehicle_speed_controller.c -lm -o Debug/tests/race_controller_drive_test.exe
Debug/tests/race_controller_drive_test.exe
```

Expected: missing timer symbols/config constant or scheduling assertions fail.

- [ ] **Step 3: Split the controller into fast and slow tasks**

Add:

```c
#define RACE_LINE_PERIOD_MS              10U
#define RACE_ENCODER_SAMPLE_PERIOD_MS    50U
#define RACE_STARTUP_FORWARD_COMMAND     300
```

Replace the coupled function with:

```c
static void race_speed_task(uint32_t now_ms);
static void race_line_task(uint32_t now_ms);
```

`race_line_task` reads grayscale, checks finish/safety, then immediately calls `LineWalkingAtSpeed(g_sensor_data, g_forward_command)`. `race_speed_task` reads counts, updates odometry/profile/PI, and caches the next forward command.

At motion start, reset timer events and set:

```c
g_forward_command = RACE_STARTUP_FORWARD_COMMAND;
g_last_line_ms = now_ms;
```

In `RaceController_Loop`, process race state and motor safety first, then beep timing, then `Attitude_Task`, display scheduling, and UI background work.

- [ ] **Step 4: Run controller and motor integration tests**

Compile and run `race_controller_drive_test`, `race_motor_output_test`, and `line_tracker_motor_integration_test`.

Expected: all exit 0; start bar produces non-zero PWM, left/center/right patterns retain the expected differential direction, and the line loop does not wait for a 50 ms event.

- [ ] **Step 5: Commit the scheduler change**

```powershell
git add BSP/Portable/RaceController/race_controller.c BSP/Portable/RaceController/race_controller_config.h tests/race_controller_drive_test.c tests/race_motor_output_test.c
git commit -m "fix: prioritize line tracking over background work"
```

### Task 5: Persist and generate the SysConfig changes

**Files:**
- Modify: `empty.syscfg`
- Generated and verified, not hand-edited: `Debug/syscfg/ti_msp_dl_config.c`
- Generated and verified, not hand-edited: `Debug/syscfg/ti_msp_dl_config.h`

**Interfaces:**
- Produces: generated `ENCODER_SAMPLE_TIMER_INST`, IRQn, and handler macros.
- Produces: GPIO initialization with no K1 interrupt and no encoder B-phase interrupts.

- [ ] **Step 1: Change the source SysConfig**

Disable K1 interrupt and explicitly configure encoder pins:

```javascript
GPIO2.associatedPins[0].interruptEn = false;

GPIO10.associatedPins[0].interruptEn = true;
GPIO10.associatedPins[0].polarity = "RISE";
GPIO10.associatedPins[1].interruptEn = false;
GPIO10.associatedPins[2].interruptEn = true;
GPIO10.associatedPins[2].polarity = "RISE";
GPIO10.associatedPins[3].interruptEn = false;
```

Add the free TIMG0 periodic timer:

```javascript
const TIMER = scripting.addModule("/ti/driverlib/TIMER", {}, false);
const ENCODER_SAMPLE_TIMER = TIMER.addInstance();
ENCODER_SAMPLE_TIMER.$name = "ENCODER_SAMPLE_TIMER";
ENCODER_SAMPLE_TIMER.profile = "Basic_Periodic";
ENCODER_SAMPLE_TIMER.peripheral.$assign = "TIMG0";
```

Set its GUI-backed period fields to 50 ms, ZERO_EVENT interrupt enabled, and counter start disabled so the port module controls the start.

- [ ] **Step 2: Generate into an isolated temporary output and inspect diagnostics**

Run:

```powershell
C:\ti\sysconfig_1.25.0\sysconfig_cli.bat -s D:\TI\mspm0_sdk_2_09_00_01\.metadata\product.json --script empty.syscfg -o Debug\syscfg --compiler ticlang
```

Expected: exit 0 with no pin/resource conflict; generated files define the timer instance and omit K1 interrupt enable.

- [ ] **Step 3: Build the complete TI target**

Run:

```powershell
mingw32-make -C Debug -j4 all
```

Expected: TI Arm compilation and link exit 0, including the new timer port source.

- [ ] **Step 4: Commit the persistent configuration**

```powershell
git add empty.syscfg BSP/Port/MSPM0/bsp_port_encoder_sample_timer.c BSP/Port/MSPM0/bsp_port_encoder_sample_timer.h
git commit -m "build: configure 50 ms encoder timer"
```

### Task 6: Full regression and hardware handoff

**Files:**
- Modify only if verification exposes a defect in files already scoped above.

**Interfaces:**
- Verifies all approved behavior without adding new functionality.

- [ ] **Step 1: Compile and run every active host test**

Build each active `tests/*.c` target with its real production sources and required boundary stubs, then execute every generated test binary.

Expected: zero compile warnings from changed files and every test exits 0.

- [ ] **Step 2: Regenerate SysConfig and rebuild the target from current sources**

Run the SysConfig and `mingw32-make -C Debug -j4 all` commands from Task 5 again.

Expected: both exit 0 on the final source state.

- [ ] **Step 3: Review the final diff against the written design**

Confirm:

- K1 is polling-only.
- Only E1A/E2A can trigger encoder GPIO IRQs.
- Encoder ISR does not perform floating-point work.
- TIMG0 publishes 50 ms events.
- Line tracking runs independently every 10 ms and before MPU/OLED.
- 364 counts equals one wheel revolution.
- Finish detection directly enters brake state.
- `empty.c` remains only initialization plus the main loop.
- No unrelated dirty-worktree change is reverted or staged.

- [ ] **Step 4: Provide physical verification points**

Tell the user no rewiring is required. On the vehicle, verify PB2/PB3 PWM, PB18 STBY, PB19/PA22 encoder edges, left/right correction direction, and final-bar braking distance. If one encoder direction is reversed, adjust only that wheel’s direction polarity constant rather than rewiring the interrupt architecture.
