# Feature Extraction: MPU6050 DMP Attitude Module

> **Extraction Date:** 2026-07-12  
> **Source Project:** `10_i2c`  
> **Feature Version:** v1.0 (source version not declared)  
> **Extractor:** AI-assisted extraction

## 1. Feature Overview

### 1.1 Feature Name

MPU6050 software-I2C and DMP six-axis attitude module.

### 1.2 Feature Description

The module connects an InvenSense MPU6050 at 7-bit I2C address `0x68` to an MSPM0G3507. It bit-bangs I2C through GPIO, loads a 3,062-byte DMP image, reads DMP FIFO packets, and converts the Q30 quaternion to pitch, roll, and yaw in degrees.

The source application initializes the board, calls `MPU6050_Init()`, repeatedly calls `mpu_dmp_init()` until it returns zero, then polls `mpu_dmp_get_data()` and prints integer angles over UART every 200 ms.

### 1.3 Main Characteristics

- Uses GPIOA.0 as SCL and GPIOA.1 as SDA; no MSPM0 hardware I2C peripheral is configured.
- Supports direct raw gyro, accelerometer, temperature, and `WHO_AM_I` access through `bsp_mpu6050.c`.
- Uses the InvenSense eMPL driver and embedded DMP firmware for a six-axis quaternion, tap, Android-orientation, raw acceleration, calibrated gyro, and gyro calibration.
- Uses a 100 Hz MPU and DMP output rate (`DEFAULT_MPU_HZ`); the DMP engine itself runs at 200 Hz.
- Uses polling only. The MPU INT pin is neither assigned in SysConfig nor connected to an ISR in this project.

### 1.4 Use Cases

The supplied application sends pitch, roll, and yaw telemetry over UART. The module can also provide raw acceleration/gyro samples, temperature, DMP tap callbacks, Android orientation callbacks, and pedometer APIs exposed by eMPL. It is suitable as a starting point for chassis tilt estimation, stabilization, or motion telemetry, subject to the limitations in section 9.

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Purpose | Required/Optional |
|---|---:|---|---|
| GPIO | 2 | Software-I2C SCL/SDA | Required in source implementation |
| Hardware I2C | 0 | Not used by source; recommended replacement for a target | Optional migration choice |
| SysTick/timebase | 1 | `delay_us()`/`delay_ms()` used by bit-banged bus and reset delays | Required by source implementation |
| MPU6050 FIFO/DMP | 1 | Sensor fusion and buffered result delivery | Required for attitude API |
| MPU INT GPIO/IRQ | 0 | Not configured; source polls FIFO | Optional but recommended for a target |
| UART | 1 | Debug output only (`UART0`, 9600 baud) | Optional for the MPU feature |
| DMA | 0 | None | Not used |

### 2.2 Pin Requirements

| Signal Name | Source Pin | Direction | Function | Electrical Characteristics | Alternate Function |
|---|---|---|---|---|---|
| MPU SCL | PA0, package pin 33 | Bidirectional | Software-I2C clock | SysConfig declares open-drain (`ioStructure = "OD"`); provide external pull-up to sensor I/O supply | GPIO / `IOMUX_PINCM1` |
| MPU SDA | PA1, package pin 34 | Bidirectional | Software-I2C data | SysConfig declares open-drain; `SDA_IN()` releases/configures it as input during ACK/read; provide external pull-up | GPIO / `IOMUX_PINCM2` |
| MPU INT | Unassigned | Input | Optional DMP/data-ready interrupt | Source writes the sensor's INT configuration but does not use this pin | GPIO interrupt if adopted |
| UART TX | PA10 | Output | Example telemetry | Source board support uses UART0 at 9600 baud | UART0 TX |
| UART RX | PA11 | Input | Example console input | Not needed for MPU operation | UART0 RX |

Observed fact: `empty.syscfg` assigns PA0/PA1 as the `I2C` GPIO group, initially high, with open-drain structure. Generated `Debug/ti_msp_dl_config.c` configures both as digital outputs and high; `SDA_OUT()` later reconfigures PA1 using `DL_GPIO_initDigitalOutput()`. Confirm the final output mode is open-drain on the target device and do not connect a 5 V pull-up to these 3.3 V MCU pins.

### 2.3 Clock Requirements

| Clock Source | Source Value | Purpose |
|---|---:|---|
| MSPM0 CPU clock | `CPUCLK_FREQ = 32000000` Hz | `delay_us()` calculates `32` ticks/us |
| SysTick | reload `32` | Source delay loop timebase; generated code comments this as 1.00 us |
| MPU/DMP sample/output | `DEFAULT_MPU_HZ = 100` Hz | MPU sampling and requested DMP FIFO rate |
| DMP internal rate | `DMP_SAMPLE_RATE = 200` Hz | Firmware runtime and DMP rate divider |

The software-I2C clock is not explicitly specified. Each bit contains nominal 5 us high and low delays plus software overhead, so its actual frequency must be measured after porting. The source's ACK timeout is only `10 * 5 us = 50 us`.

### 2.4 Interrupt Requirements

| Interrupt Source | Priority | Trigger Condition | Source Behavior |
|---|---|---|---|
| MPU INT | Not configured | DMP/data-ready possible | No source IRQ assignment, handler, or `reg_int_cb()` registration |
| UART0 RX | CMSIS default, not set here | Receive byte | Enabled by `board_init()`; unrelated to MPU |
| SysTick | SysConfig value `0` | Period event | Counter is enabled, but no MPU ISR uses it |

For an interrupt-driven target, route MPU INT to an interrupt-capable GPIO and have the task/ISR drain all pending FIFO packets. Do not execute long blocking I2C transfers from a high-priority ISR.

### 2.5 DMA Requirements

| DMA Channel | Purpose | Transfer Direction | Required/Optional |
|---|---|---|---|
| - | - | - | Not used |

### 2.6 Estimated Resource Usage

- **Flash:** linked module object code is 10,022 bytes (`bsp_mpu6050.o` 4,208 B, `inv_mpu.o` 4,026 B, `inv_mpu_dmp_motion_driver.o` 1,788 B) plus 3,068 B DMP firmware/read-only data, according to `Debug/10_i2c.map`. Math/printf/UART dependencies add further application image size.
- **Static RAM:** approximately 119 B for these three objects in the same map; stack use is not measured. `mpu_dmp_get_data()` has several local arrays and floating-point calculations.
- **Pins:** 2 required for polling; 1 additional GPIO if MPU INT is adopted.
- **Peripherals:** GPIO and SysTick in the source; no I2C peripheral, timer, DMA, or MPU interrupt resource.

## 3. Code File List

### 3.1 File Structure

```text
10_i2c/
|-- empty.c                              # Application integration and UART reporting
|-- board.h / board.c                    # SysConfig startup, delays, UART helpers
|-- empty.syscfg                         # Read-only source configuration evidence
|-- Debug/ti_msp_dl_config.h/.c          # Generated, read-only configuration evidence
`-- BSP/
    |-- bsp_mpu6050.h / bsp_mpu6050.c    # GPIO I2C port and direct MPU6050 register API
    `-- eMPL/
        |-- inv_mpu.h / inv_mpu.c        # InvenSense MPU driver and application DMP helpers
        |-- inv_mpu_dmp_motion_driver.h/.c # DMP APIs and 3,062-byte DMP image
        |-- dmpmap.h                     # DMP memory map constants
        `-- dmpKey.h                     # DMP key constants
```

### 3.2 File Mapping to the Target Project

| Source File | Target Project Layer | Suggested Target Path |
|---|---|---|
| `BSP/bsp_mpu6050.h/.c` | Port / transport layer | `BSP/Port/<target>/mpu6050_bus.h/.c` |
| `BSP/eMPL/inv_mpu.h/.c` | Portable driver layer | `BSP/Drivers/MPU6050/inv_mpu.h/.c` |
| `BSP/eMPL/inv_mpu_dmp_motion_driver.h/.c` | Portable DMP layer | `BSP/Drivers/MPU6050/dmp/` |
| `BSP/eMPL/dmpmap.h`, `dmpKey.h` | DMP support headers | `BSP/Drivers/MPU6050/dmp/` |
| `board.h/.c` delay functions | Target time/UART abstraction | Existing target BSP; do not copy UART unless wanted |
| `empty.c` | Application layer | `App/attitude_task.c` or equivalent |

### 3.3 Dependent External Libraries / Header Files

```c
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "board.h"          /* source-specific: delay_ms(), TI DriverLib config */
#include "bsp_mpu6050.h"    /* source transport */
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"
```

Platform dependencies in `inv_mpu.c` are the `i2c_write`, `i2c_read`, `delay_ms`, `get_ms`, logging, `fabsf`, and `min` bindings. In this project they resolve to `MPU6050_WriteReg`, `MPU6050_ReadData`, `delay_ms`, `mget_ms`, `printf`, `fabsf`, and a macro. A target port must supply equivalent, synchronous, serialized operations.

## 4. Interface Function Documentation

### 4.1 Driver-Layer Interfaces

#### 4.1.1 Transport and Direct Register Interfaces

```c
char MPU6050_WriteReg(uint8_t addr, uint8_t regaddr, uint8_t num, uint8_t *regdata);
char MPU6050_ReadData(uint8_t addr, uint8_t regaddr, uint8_t num, uint8_t *Read);
char MPU6050_Init(void);
void MPU6050ReadGyro(short *gyroData);
void MPU6050ReadAcc(short *accData);
float MPU6050_GetTemp(void);
uint8_t MPU6050ReadID(void);
```

- `MPU6050_WriteReg()` issues start, address-write, register, `num` bytes, then stop. Return 0 is success; nonzero values identify the transaction stage that lacked ACK.
- `MPU6050_ReadData()` sends a register address, issues repeated start, then reads `num` bytes. Return 0 is success; 1, 2, or 3 identifies an ACK failure.
- `MPU6050ReadGyro()` and `MPU6050ReadAcc()` read six big-endian bytes into XYZ `short` arrays only when the transaction succeeds. They expose no error result.
- `MPU6050_GetTemp()` uses `36.53 + raw / 340.0` degrees C, but ignores a read failure.
- `MPU6050ReadID()` treats `WHO_AM_I == 0x68` as found and returns 0; return semantics are inverse to its comment.

#### 4.1.2 eMPL/DMP Application Interfaces

```c
u8 mpu_dmp_init(void);
u8 mpu_dmp_get_data(float *pitch, float *roll, float *yaw);
unsigned short inv_orientation_matrix_to_scalar(const signed char *mtx);
unsigned short inv_row_2_scale(const signed char *row);
u8 run_self_test(void);
```

- `mpu_dmp_init()` configures gyro plus accelerometer, FIFO, MPU/DMP rate, DMP firmware, orientation, DMP features, and starts DMP. Documented source return stages are 1 through 9; see section 9 for an error propagation flaw.
- `mpu_dmp_get_data()` reads one DMP packet and converts its Q30 quaternion to angles in degrees. Return 0 means angles were assigned; 1 means `dmp_read_fifo()` failed; 2 means the quaternion flag was absent.
- The source orientation matrix is identity: `{1,0,0, 0,1,0, 0,0,1}`. It must be changed for the target board's physical mounting.

#### 4.1.3 Key Lower-Layer Interfaces

```c
int mpu_init(void);
int mpu_set_sensors(unsigned char sensors);
int mpu_configure_fifo(unsigned char sensors);
int mpu_set_sample_rate(unsigned short rate);
int mpu_set_dmp_state(unsigned char enable);
int mpu_reset_fifo(void);
int dmp_load_motion_driver_firmware(void);
int dmp_set_orientation(unsigned short orient);
int dmp_enable_feature(unsigned short mask);
int dmp_set_fifo_rate(unsigned short rate);
int dmp_read_fifo(short *gyro, short *accel, long *quat,
    unsigned long *timestamp, short *sensors, unsigned char *more);
```

`dmp_read_fifo()` is designed to be called for every MPU data-ready event. It fills optional raw data, Q30 quaternion, sensor bitmask, timestamp, and number of remaining packets. In the current feature selection its packet length is 32 bytes.

### 4.2 Global Variables and State

- `static struct gyro_state_s st` in `inv_mpu.c` tracks register map, device address (`0x68`), FIFO state, selected sensors, DMP state, and configuration cache.
- `static struct dmp_s dmp` in `inv_mpu_dmp_motion_driver.c` tracks feature mask, FIFO rate, packet length, orientation, and optional callbacks.
- `static signed char gyro_orientation[9]` is the mutable board-to-body orientation matrix.
- `static const unsigned char dmp_memory[DMP_CODE_SIZE]` is the 3,062-byte DMP firmware image.
- No MPU data global is exported. The application owns `pitch`, `roll`, and `yaw` variables.

All access is synchronous and unsynchronized. Do not call the transport or eMPL APIs concurrently from multiple tasks/ISRs without one module lock or a single dedicated MPU task.

### 4.3 Port-Layer Interfaces

The port-specific bit-banged functions are file-local (not declared by `bsp_mpu6050.h`):

```c
void IIC_Start(void);
void IIC_Stop(void);
void IIC_Send_Ack(unsigned char ack);
unsigned char I2C_WaitAck(void);
void Send_Byte(uint8_t dat);
unsigned char Read_Byte(void);
```

Their hardware bindings are the macros `SDA_OUT()`, `SDA_IN()`, `SDA_GET()`, `SDA(x)`, and `SCL(x)` in `bsp_mpu6050.h`, which directly call MSPM0 DriverLib GPIO functions and depend on generated names `I2C_PORT`, `I2C_SCL_PIN`, `I2C_SDA_PIN`, `I2C_SCL_IOMUX`, and `I2C_SDA_IOMUX`.

## 5. Implementation Details

### 5.1 Working Principle

```text
application -> mpu_dmp_init()
    -> mpu_init(): reset/wake and establish MPU defaults
    -> enable gyro + accelerometer, source FIFO, set 100 Hz
    -> load 3,062-byte DMP image at DMP address 0x0400
    -> set identity mounting matrix and enabled feature mask
    -> set DMP FIFO rate to 100 Hz, enable DMP/FIFO

poll loop -> mpu_dmp_get_data()
    -> dmp_read_fifo() -> read FIFO count and one 32-byte packet through I2C
    -> decode Q30 quaternion and raw sensor fields
    -> quaternion-to-Euler conversion -> pitch / roll / yaw in degrees
```

The DMP feature mask used by `mpu_dmp_init()` is:

```c
DMP_FEATURE_6X_LP_QUAT | DMP_FEATURE_TAP |
DMP_FEATURE_ANDROID_ORIENT | DMP_FEATURE_SEND_RAW_ACCEL |
DMP_FEATURE_SEND_CAL_GYRO | DMP_FEATURE_GYRO_CAL
```

That yields 16-byte quaternion + 6-byte accelerometer + 6-byte gyro + 4-byte gesture data = 32 bytes per FIFO packet. Pedometer support is always enabled internally by `dmp_enable_feature()`.

### 5.2 Key Algorithms

**Software-I2C transactions:** `MPU6050_ReadData()` uses write-address/register, repeated start, read-address, byte reads with ACK for all but the final byte, NACK on final byte, and stop. ACK wait polls SDA at 5 us intervals for at most 50 us.

**DMP firmware loading:** `dmp_load_motion_driver_firmware()` delegates to `mpu_load_firmware(3062, dmp_memory, 0x0400, 200)`. The driver writes DMP memory in bank-sized chunks, verifies the image, and sets DMP start address and sampling rate.

**Quaternion-to-Euler conversion:**

```c
q0 = quat[0] / 1073741824.0f;
q1 = quat[1] / 1073741824.0f;
q2 = quat[2] / 1073741824.0f;
q3 = quat[3] / 1073741824.0f;

*pitch = asin(-2 * q1 * q3 + 2 * q0 * q2) * 57.3;
*roll  = atan2(2 * q2 * q3 + 2 * q0 * q1,
               -2 * q1 * q1 - 2 * q2 * q2 + 1) * 57.3;
*yaw   = atan2(2 * (q1 * q2 + q0 * q3),
               q0 * q0 + q1 * q1 - q2 * q2 - q3 * q3) * 57.3;
```

Yaw is relative and will drift because this is a six-axis solution with no magnetometer.

### 5.3 State Machine

```text
RESET -> MPU defaults -> sensors/FIFO enabled -> DMP image loaded
      -> DMP configured -> DMP running -> FIFO packet available
      -> packet decoded -> Euler result
                          ^              |
                          |--------------|

FIFO overflow / I2C error -> mpu_reset_fifo() or caller-visible error
```

The source has no explicit application state enum, no recovery backoff, and no automatic device reinitialization after persistent bus errors.

### 5.4 Timing, Error Handling, and Concurrency

- `mpu_init()` waits 100 ms after reset. `MPU6050_Init()` waits 10 ms before and 100 ms after reset.
- `mpu_reset_fifo()` waits 50 ms when enabling/resetting FIFO/DMP.
- The source main loop delays 200 ms between calls, although the configured DMP rate is 100 Hz. This is not sustainable for 32-byte packets in a 1,024-byte FIFO; see section 9.
- eMPL returns nonzero errors for transport/FIFO failures. `mpu_dmp_get_data()` maps those to 1 and does not reset/reinitialize itself.
- No interrupt, DMA, mutex, critical section, or cache coherency mechanism is present.

## 6. Configuration Parameter Table

### 6.1 Hardware Configuration Parameters

| Parameter Name | Source Value | Description | Adjustable Range / Consequence |
|---|---:|---|---|
| MPU I2C address | `0x68` | `st.hw->addr`; AD0 must be low | `0x68` or `0x69` based on AD0 wiring; code is hard-coded to `0x68` |
| SCL GPIO | PA0 / `IOMUX_PINCM1` | Software clock | Any GPIO pair on target if port macros/adapter change |
| SDA GPIO | PA1 / `IOMUX_PINCM2` | Software data | Any GPIO pair on target if port macros/adapter change |
| CPU clock | 32 MHz | Delay arithmetic assumes this exact rate | Must revise source delay or use a target time API |
| MPU INT | None | FIFO readiness is polled | Add GPIO/IRQ for reliable high-rate service |
| FIFO capacity | 1024 B | MPU6050 FIFO limit used by `st.hw->max_fifo` | Fixed by MPU6050 hardware |

### 6.2 Software Configuration Parameters

| Parameter Name | Default Value | Description | Adjustable Range / Consequence |
|---|---:|---|---|
| `DEFAULT_MPU_HZ` | 100 Hz | MPU sample and requested DMP FIFO output rate | eMPL and DMP rate must be coordinated; current DMP max is 200 Hz |
| `DMP_SAMPLE_RATE` | 200 Hz | DMP firmware operating rate | Firmware-defined constant; DMP FIFO output cannot exceed it |
| `DMP_CODE_SIZE` | 3062 B | Embedded DMP image size | Fixed for this image |
| DMP start address | `0x0400` | Entry address passed to `mpu_load_firmware()` | Firmware-defined |
| Gyro FSR | 2000 dps | `mpu_init()` default | 250, 500, 1000, or 2000 dps via `mpu_set_gyro_fsr()` |
| Accel FSR | 2 g | `mpu_init()` default | 2, 4, 8, or 16 g via `mpu_set_accel_fsr()` |
| DLPF | 42 Hz | `mpu_init()` default | Supported values are selected by eMPL/device |
| Low-level sample rate | 50 Hz inside `mpu_init()` | Temporary default before wrapper sets 100 Hz | Wrapper subsequently changes to `DEFAULT_MPU_HZ` |
| Orientation matrix | Identity | `gyro_orientation` mapping chip frame to body frame | Must match physical mounting |
| I2C ACK retry window | 50 us | `ack_flag = 10`, `delay_us(5)` | Source fixed; too short for a slow/contended implementation |

### 6.3 Performance Parameters

| Metric | Source Value / Status |
|---|---|
| DMP output request | 100 Hz |
| DMP internal processing | 200 Hz |
| Packet size with enabled feature mask | 32 B |
| FIFO fill rate | 3,200 B/s nominal |
| FIFO time to full | about 320 ms nominal |
| Application polling period | 200 ms (5 Hz) |
| Maximum service interval before overflow | less than about 320 ms, but service must drain all queued packets |
| Attitude accuracy / drift | Not measured in source; yaw cannot be absolute without magnetometer correction |

## 7. Integration Steps

### 7.1 Initialization Order

1. Connect MPU6050 VDD/VLOGIC according to the sensor board specification, share ground, set AD0 low for `0x68`, and add appropriate I2C pull-ups to the bus voltage.
2. Configure two open-drain GPIOs or a hardware I2C controller, and provide a monotonic millisecond clock plus a blocking delay function.
3. Port the `i2c_write`/`i2c_read` bindings in `inv_mpu.c` to the target transport. Preserve the exact register-address transaction semantics and return nonzero on failure.
4. Compile `bsp_mpu6050`, `inv_mpu`, `inv_mpu_dmp_motion_driver`, `dmpmap`, and `dmpKey` as one feature. Do not omit the DMP image source.
5. Set the physical mounting matrix before `dmp_set_orientation()` is used.
6. Call `mpu_dmp_init()` once after system GPIO/timebase startup, check its status, then service FIFO at or above the configured output rate. Do not retain the redundant `MPU6050_Init()` call from `empty.c` without fixing the source issues in section 9.

Representative source-compatible application code:

```c
#include "inv_mpu.h"

int attitude_start(void)
{
    return mpu_dmp_init() == 0 ? 0 : -1;
}

int attitude_poll(float *pitch, float *roll, float *yaw)
{
    return mpu_dmp_get_data(pitch, roll, yaw) == 0 ? 0 : -1;
}
```

The snippet is compilable against the extracted headers, but the target port must correct the documented error-propagation behavior before treating a zero initialization return as trustworthy.

### 7.2 Main-Loop or Task Calls

For the source's 100 Hz packet rate, schedule at 100 Hz or faster and drain backlog. The current public wrapper reads only one packet and does not expose `more`; a production target should either add a wrapper around `dmp_read_fifo()` or use MPU INT to drive a dedicated acquisition task.

```c
/* Prefer a 100 Hz task or IRQ-notified worker, not a 200 ms loop. */
void attitude_task_10ms(void)
{
    float pitch, roll, yaw;

    if (attitude_poll(&pitch, &roll, &yaw) == 0) {
        /* Publish one coherent attitude sample. */
    }
}
```

### 7.3 Interrupt Configuration

No MPU interrupt configuration is needed to reproduce the source polling design. For a robust target, configure the sensor INT output and an edge-triggered MCU GPIO interrupt, then notify a worker that repeatedly calls `dmp_read_fifo()` while `more != 0`. Keep the bus transfer outside the ISR where an RTOS is used.

### 7.4 Manual SysConfig/Board Configuration for MSPM0 Source Equivalent

This extraction does not modify `empty.syscfg` or generated files. To reproduce the source manually in another MSPM0 project:

1. Select MSPM0G3507, LQFP-64 if matching the source board, with CPU clock 32 MHz.
2. Configure PA0 and PA1 as GPIO outputs initially high with open-drain behavior for SCL/SDA; ensure external pull-ups are fitted.
3. Enable SysTick or replace `board.c` delays with a verified target delay implementation.
4. Optionally configure UART0 TX PA10 and RX PA11 at 9600 baud only for diagnostics.
5. For interrupt-driven service, allocate an additional GPIO for MPU INT; no existing source allocation can be reused for this.

The checked-in `empty.syscfg` declares `mspm0_sdk@2.02.00.05`, while the checked-in Debug make rules reference `mspm0_sdk_2_08_00_03`. Resolve this SDK-version mismatch intentionally when creating the target configuration.

## 8. Testing and Verification

### 8.1 Unit Tests

**Test 1: Bus idle and device identification**

```c
uint8_t id = MPU6050ReadID();
/* Source convention: 0 means WHO_AM_I matched 0x68. */
```

Expected: SCL/SDA idle high, valid start/stop waveforms, and source return value 0. Capture the waveform with a logic analyzer and verify no push-pull contention occurs.

**Test 2: Raw register read**

```c
short gyro[3];
short accel[3];

MPU6050ReadGyro(gyro);
MPU6050ReadAcc(accel);
```

Expected: stationary data is stable and each axis changes with deliberate rotation/tilt. Add target-side error returns before relying on these calls for safety behavior.

**Test 3: DMP initialization and packet decode**

```c
float pitch, roll, yaw;

if (mpu_dmp_init() == 0) {
    (void)mpu_dmp_get_data(&pitch, &roll, &yaw);
}
```

Expected: after the source defects in section 9 are fixed, pitch/roll respond to a known 90-degree fixture rotation. Compare sign and axes against the selected mounting matrix.

### 8.2 Integration Test Scenarios

1. **Rate and FIFO test:** run service at 100 Hz for at least 10 minutes. Count I2C errors, `mpu_dmp_get_data()` failures, FIFO resets, and packet gaps. There must be no FIFO overflow.
2. **Orientation test:** place the assembly level, then rotate each body axis by +90 and -90 degrees. Verify pitch and roll sign/range, then update `gyro_orientation` if axes do not match the body frame.
3. **Yaw drift test:** keep the unit stationary and log yaw for 10 minutes; then rotate 360 degrees and compare return-to-start yaw. Record drift rather than asserting an unverified accuracy target.
4. **Bus fault recovery:** disconnect SDA or power-cycle the sensor during operation. Verify the target reports the fault, releases the bus, resets/reinitializes intentionally, and does not block indefinitely.
5. **Electrical test:** verify bus high voltage, rise time, and absence of contention at the selected speed across the target's power and temperature range.

### 8.3 Performance Test

Measure acquisition service time and backlog using a real monotonic counter, not the source `mget_ms()` stub. Record the worst-case interval between servicing FIFO and the largest observed `more` value. With 32-byte packets at 100 Hz, the task should normally keep `more` near zero.

## 9. Notes and Known Issues

### 9.1 Usage Notes

1. **Use a real I2C transport where available.** The current driver bit-bangs GPIO and timing depends on a 32 MHz CPU plus SysTick implementation. A hardware I2C port is more portable and robust.
2. **Drain FIFO at the configured rate.** One 32-byte packet every 200 ms cannot sustain 100 Hz output. Service at least every 10 ms or use interrupt-driven draining.
3. **Calibrate mounting orientation.** The identity matrix assumes MPU X/Y/Z aligns with the target body X/Y/Z. Change it before interpreting angle signs.
4. **Treat yaw as relative.** Six-axis DMP operation has no magnetometer reference, so yaw drifts and is not a compass heading.
5. **Preserve bus ownership.** `st`, `dmp`, and GPIO transport state are mutable and not thread-safe.

### 9.2 Known Issues

1. **Critical: `MPU6050_Init()` passes integer constants as data pointers.**
   - **Evidence:** `BSP/bsp_mpu6050.c` calls `MPU6050_WriteReg(..., (uint8_t *)0x80)` and similar values, while `MPU6050_WriteReg()` dereferences `regdata[i]`.
   - **Impact:** Undefined access to low memory / likely fault or incorrect register data on a normal MCU. `empty.c` calls this function before DMP setup.
   - **Migration action:** replace each with a real local `uint8_t data` variable and pass `&data`; do not copy this function unchanged.

2. **Critical: `mpu_dmp_init()` reports success when `mpu_init()` fails.**
   - **Evidence:** all setup is inside `if (res == 0)`, followed by unconditional `return 0;`.
   - **Impact:** missing/unresponsive hardware can appear initialized and fail later during polling.
   - **Migration action:** return a nonzero status immediately when `mpu_init()` fails.

3. **High: source polling rate causes FIFO overflow.**
   - **Evidence:** `DEFAULT_MPU_HZ` is 100 Hz, feature packet length is 32 bytes, FIFO capacity is 1,024 bytes, and `empty.c` delays 200 ms after reading one packet.
   - **Impact:** FIFO fills in about 320 ms; only 5 packets/s are removed while 100 packets/s are produced.
   - **Migration action:** use MPU INT or a 100 Hz-plus task and drain queued packets.

4. **High: status timestamp is not implemented.**
   - **Evidence:** `mget_ms(unsigned long *time)` in `inv_mpu.c` has an empty body.
   - **Impact:** timestamps returned by FIFO APIs are uninitialized/invalid; they happen not to be used by `mpu_dmp_get_data()`.
   - **Migration action:** implement a monotonic millisecond source.

5. **Medium: direct raw/temperature APIs hide transfer failure.**
   - **Evidence:** `MPU6050ReadGyro()`, `MPU6050ReadAcc()`, and `MPU6050_GetTemp()` do not return or check a persistent error to callers.
   - **Impact:** callers may consume stale/uninitialized data after a bus error.
   - **Migration action:** return explicit status and initialize output values.

6. **Medium: source `MPU6050_Init()` return conventions conflict with its comment.**
   - **Evidence:** on a matching ID, `MPU6050ReadID()` returns 0 and `MPU6050_Init()` returns 1, contrary to its documented "0 success". Its return is ignored in `empty.c`.
   - **Migration action:** define one consistent status convention and check it.

7. **Medium: GPIO open-drain behavior needs hardware verification.**
   - **Evidence:** SysConfig declares PA0/PA1 open drain, while source GPIO macros dynamically reinitialize SDA with generic output/input calls.
   - **Impact:** an incorrectly ported pin mode can drive a shared I2C line high and cause electrical contention.
   - **Migration action:** use the target I2C peripheral or explicitly configure open-drain and external pull-ups; verify with a scope.

8. **Low: generated configuration/build SDK mismatch.**
   - **Evidence:** `empty.syscfg` records SDK 2.02.00.05; `Debug` make rules include SDK 2.08.00.03.
   - **Impact:** regenerated pin/DriverLib output may differ.
   - **Migration action:** select and validate one SDK version before porting.

## 10. Appendix

### 10.1 Relevant Complete Source Files

The complete feature sources are retained in the source project and should be supplied to a migration effort as files, not duplicated into this document:

- `BSP/bsp_mpu6050.h` and `BSP/bsp_mpu6050.c`
- `BSP/eMPL/inv_mpu.h` and `BSP/eMPL/inv_mpu.c`
- `BSP/eMPL/inv_mpu_dmp_motion_driver.h` and `BSP/eMPL/inv_mpu_dmp_motion_driver.c`
- `BSP/eMPL/dmpmap.h` and `BSP/eMPL/dmpKey.h`

`inv_mpu_dmp_motion_driver.c` contains the complete 3,062-byte proprietary-style DMP firmware image and is intentionally listed rather than copied here. Preserve applicable InvenSense/TI license notices when moving it.

### 10.2 Configuration Evidence and Related Files

- `empty.c`: source application initialization order and 200 ms polling example.
- `board.h` / `board.c`: MSPM0 delay and UART integration used by the source port.
- `empty.syscfg`: source SysConfig configuration. Read-only during extraction.
- `Debug/ti_msp_dl_config.h` / `.c`: generated MSPM0 pin/clock names and values. Read-only during extraction.
- `Debug/10_i2c.map`: extracted Flash/RAM estimates from the existing linked image.

### 10.3 Platform-Specific Dependencies to Replace

| Source Dependency | Source Binding | Target-Neutral Replacement |
|---|---|---|
| Register write | `MPU6050_WriteReg` | serialized I2C write of register address + payload |
| Register read | `MPU6050_ReadData` | serialized I2C write-read with repeated start |
| Millisecond delay | `delay_ms` | verified blocking delay or scheduler wait during initialization |
| Timestamp | empty `mget_ms` | monotonic millisecond counter |
| GPIO names | `I2C_PORT`, `I2C_SCL_PIN`, `I2C_SDA_PIN` | target board pin definitions |
| Logging | `printf` | optional target logger; not required for sensor operation |

**End of document**
