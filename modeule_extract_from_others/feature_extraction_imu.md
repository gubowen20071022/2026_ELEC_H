# Feature Extraction: YbImu I2C IMU Module

> **Extraction Date:** 2026-07-22  
> **Source Project:** YbImu_IIC  
> **Source MCU / Framework:** MSPM0G3507, TI DriverLib, NoRTOS, TI ARM Clang  
> **Source Project Root:** `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC`  
> **Feature Version:** v1.0 (extracted from the current source snapshot)  
> **Extractor:** AI-assisted extraction  
> **Handoff Status:** Ready for source-level migration through `$migrate-feature`; hardware/protocol validation gaps are listed in sections 8 and 9.

This document distinguishes three evidence levels:

- **Observed:** directly verified in a readable file under the source-project root.
- **Engineering inference:** derived from the observed code or configuration, but not confirmed by hardware measurement or a module datasheet.
- **Unverified recommendation:** a target-side improvement that is not present in the source implementation.

## 1. Feature Overview

### 1.1 Feature Name

YbImu I2C register-protocol reader and calibration command module.

### 1.2 Feature Description

The feature communicates with an IMU module at 7-bit I2C address `0x23`. It reads acceleration, angular velocity, magnetic field, quaternion, Euler angle, and barometer-related values from fixed register/function addresses. It also sends IMU, magnetometer, and temperature calibration requests.

The MSPM0 source does not run a local attitude-fusion algorithm. Quaternion and Euler values are read as 32-bit floating-point results already produced by the external IMU module.

The source uses GPIO bit-banging rather than an MSPM0 hardware I2C peripheral. `PA13` is SDA and `PA12` is SCL. A SysTick-based busy-wait supplies the bit timing. UART0 is only used for `printf` diagnostics and example output.

### 1.3 Main Characteristics

- Fixed 7-bit slave address `0x23`; transmitted address bytes are `0x46` for write and `0x47` for read.
- Register-oriented blocking reads and writes with a repeated START during reads.
- Integer conversion for raw accelerometer, gyroscope, and magnetometer data.
- IEEE-754 `float` decoding for quaternion, Euler, and barometer data.
- Polling calibration flow with 100 ms status intervals.
- No DMA, no IMU data-ready interrupt, no RTOS task, and no bus mutex.
- Example application performs six independent I2C reads per sample and prints every 50 ms after the previous work finishes.

### 1.4 Use Cases

In `empty.c`, the application initializes SysConfig and UART, prints the IMU firmware version once, then continuously calls `IMU_I2C_ReadAll(&imu_data)`. The resulting fields are printed over UART0.

Suitable target use cases include telemetry, attitude display, navigation input, or control input where blocking register reads are acceptable. The current implementation is not suitable as-is for multi-master I2C, interrupt-context use, hard real-time scheduling, or concurrent access from multiple tasks.

## 2. Hardware Requirements Analysis

### 2.1 Peripheral Requirements

| Peripheral Type | Quantity | Purpose | Required/Optional | Evidence |
|---|---:|---|---|---|
| GPIO | 2 | Software I2C SDA and SCL | Required for source-equivalent port | `empty.syscfg`, `IOI2C.h` |
| SysTick or free-running timer | 1 | Microsecond busy-wait timing | Required by current port | `delay.c`, `empty.syscfg` |
| UART | 1 | `printf` and example telemetry | Optional for core data acquisition; required by current diagnostics | `usart.c`, `empty.c` |
| Hardware I2C | 0 | Not used in the source | Optional target replacement | No I2C instance in `empty.syscfg` |
| DMA | 0 | Not used | Not required | Source inspection |
| External interrupt | 0 | No IMU data-ready input | Not required | Source inspection |

### 2.2 Pin Requirements

| Signal | Source Pin | Direction in Source | Function | Electrical Characteristics | Alternate Function |
|---|---|---|---|---|---|
| IMU SDA | `PA13` | Dynamically output/input | Bit-banged serial data | Driven high/low as GPIO output; changed to digital input for ACK/read | GPIO named `I2C_SDA` |
| IMU SCL | `PA12` | Output | Bit-banged serial clock | Driven high/low as GPIO output | GPIO named `I2C_SCL` |
| UART0 TX | `PA10` | Output | Diagnostic text | Peripheral output | UART0 TX |
| UART0 RX | `PA11` | Input | Optional receive buffer | Peripheral input, RX interrupt enabled | UART0 RX |

Observed configuration sets SDA and SCL initial values to high. Pull-up resistance, IMU supply voltage, MCU/IMU logic voltage compatibility, connector mapping, and cable length are not documented in this project.

**Electrical limitation:** standard I2C requires open-drain/open-collector behavior with pull-ups. The source drives high while SDA/SCL are outputs, and SCL is never released or sampled. This is not multi-master-safe and does not support clock stretching. Verify the module electrical interface before reproducing this behavior. A target hardware-I2C/open-drain port is recommended.

### 2.3 Clock Requirements

| Clock | Source Value | Purpose | Status |
|---|---|---|---|
| CPU clock assumption | `32000000` Hz hard-coded in `delay_us()` | Convert microseconds to SysTick counts | Observed in source; generated clock output unavailable |
| SysTick period | `32` | Free-running delay counter | Observed in `empty.syscfg` |
| MFCLK | Enabled | UART0 clock source | Observed in `empty.syscfg` |
| UART baud rate | 115200 bit/s | Diagnostic output | Observed in `empty.syscfg` |

`delay_us()` is tied to a 32 MHz assumption and the exact SysTick reload behavior. Any clock change requires revalidation of I2C timing and calibration timeouts.

### 2.4 Interrupt Requirements

The IMU and software I2C paths use no interrupt. UART0 RX interrupt is enabled by `USART_Init()` and handled by the source ISR symbol `UART_0_INST_IRQHandler`; the linked map exposes the device vector symbol as `UART0_IRQHandler` after generated-name mapping.

| Interrupt Source | Priority | Trigger | Relevance |
|---|---|---|---|
| UART0 RX | SysConfig/default priority, not explicitly set | Received UART byte | Optional logging support; not required for IMU acquisition |

### 2.5 DMA Requirements

No DMA channel is configured or referenced.

### 2.6 Estimated Resource Usage

The only available size evidence is the historical linker map `Debug/YbImu_IIC.map`, linked on 2025-10-29 with TI ARM Clang 4.0.2. It is not a current rebuild.

| Component | Code | RO data | RW data | Notes |
|---|---:|---:|---:|---|
| `IOI2C.o` | 1226 B | 0 B | 0 B | Used software-I2C functions only |
| `imu_i2c_driver.o` | 1112 B | 30 B | 0 B | Unused calibration/write routines were removed by the linker |
| `delay.o` | 138 B | 0 B | 0 B | SysTick busy-wait |
| IMU core subtotal | 2476 B | 30 B | 0 B | Excludes C library, UART, application, and generated DriverLib code |
| `imu_data` in `empty.o` | - | - | 88 B | One `imu_measurement_t` instance |
| `usart.o` | 414 B | 0 B | 131 B | Optional diagnostics |

Project-wide historical values were FLASH `0x3308` bytes used, SRAM `0x03D7` bytes used, and a 512-byte linker stack reservation. Exact IMU stack high-water usage is unavailable.

## 3. Code File List

### 3.1 File Structure

```text
YbImu_IIC/
+-- BSP/
|   +-- imu_i2c_driver.h    # Public register protocol and data structure
|   +-- imu_i2c_driver.c    # Conversion, reads, commands, calibration polling
|   +-- IOI2C.h             # MSPM0 GPIO software-I2C macros and interfaces
|   +-- IOI2C.c             # Blocking software-I2C implementation
|   +-- delay.h             # Delay interface
|   +-- delay.c             # SysTick busy-wait implementation
|   +-- usart.h             # Optional UART diagnostic interface
|   +-- usart.c             # UART0 printf redirection and RX ISR
+-- empty.c                 # Integration example and global sample
+-- empty.syscfg            # Read-only source hardware configuration
+-- Debug/
    +-- YbImu_IIC.map       # Historical link and resource evidence
```

Generated files referenced by the old build rules, including `Debug/syscfg/ti_msp_dl_config.h`, `Debug/syscfg/ti_msp_dl_config.c`, and `Debug/syscfg/device.opt`, are not present in the supplied project snapshot.

### 3.2 File Mapping to a Target Project

| Source File | Logical Layer | Suggested Target Placement | Migration Treatment |
|---|---|---|---|
| `BSP/imu_i2c_driver.h/.c` | Device driver / protocol | `Drivers/YbImu/` | Preserve public API initially; isolate bus and logging dependencies |
| `BSP/IOI2C.h/.c` | MSPM0 GPIO port | `Port/<target>/` | Replace with target bus implementation or hardware I2C |
| `BSP/delay.h/.c` | Timing port | `Port/<target>/` | Replace hard-coded SysTick dependency |
| `BSP/usart.h/.c` | Diagnostics | Existing target logging layer | Optional; do not couple data acquisition to a specific UART |
| `empty.c` | Application example | Target application/demo | Use as call-order reference only |
| `empty.syscfg` | MSPM0 configuration evidence | Manual target configuration notes | Read-only; do not copy generated identifiers blindly |

### 3.3 Dependent External Libraries and Headers

Core driver dependencies:

```c
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ti_msp_dl_config.h"
#include "ioi2c.h"
#include "delay.h"
```

Platform-specific dependencies are TI MSPM0 DriverLib GPIO calls, CMSIS `SysTick`, generated `I2C_*` and `UART_0_*` identifiers, NVIC, and the target C library's `printf` retargeting behavior.

### 3.4 Required Source-Asset Loading Manifest

Every path below was verified readable on 2026-07-22. None of these files is reproduced verbatim in the appendix; the source file remains authoritative.

| Required Source File | Source-Relative Path | Verified Absolute Project Path | Required Content / Purpose | Size / SHA-256 | Appendix Status |
|---|---|---|---|---|---|
| IMU header | `BSP/imu_i2c_driver.h` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\imu_i2c_driver.h` | Exact public signatures, register macros, `imu_measurement_t` | 2103 B / `FC8057482DA8F2BB169FAA43432F8245DDB199F77481054A365546A7B877FCFB` | Listed, not embedded |
| IMU implementation | `BSP/imu_i2c_driver.c` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\imu_i2c_driver.c` | Full protocol, conversions, read and calibration logic | 8458 B / `08D17DE45489A7594B502C230326CC859F159C2DAB0A0DA57A545EBCB9728D5B` | Listed, not embedded |
| Software-I2C header | `BSP/IOI2C.h` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\IOI2C.h` | Exact GPIO macros and low-level signatures | 1594 B / `04BA184D18FBC0581CB2EC0A4CF134BED05999F2D269D49C3E4A62A7E5C405C3` | Listed, not embedded |
| Software-I2C implementation | `BSP/IOI2C.c` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\IOI2C.c` | START/STOP/ACK/read/write and bus timing | 5623 B / `95F698C8C6FBE561827026C7D3895D526F2F61A5D0FEDAF189AC4DCEF9FDC962` | Listed, not embedded |
| Delay header | `BSP/delay.h` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\delay.h` | Delay signatures | 172 B / `BCADA1892933C5878DACBC7B3D580043937E74C1622CE93D7767ED8E7E960D18` | Listed, not embedded |
| Delay implementation | `BSP/delay.c` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\delay.c` | 32 MHz SysTick busy-wait | 1314 B / `B0F5E84D743F8D7D812F5CE36DEB8A2D9ECD7AEDCDB5E580E50BC05D247A85A1` | Listed, not embedded |
| UART header | `BSP/usart.h` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\usart.h` | Optional diagnostic interface | 177 B / `206F1D1972D644234077FC6360699C00708685CFA84342148B0F7D9401205A20` | Listed, not embedded |
| UART implementation | `BSP/usart.c` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\BSP\usart.c` | Source `printf` backend and RX ISR | 3027 B / `904644F026B6AB38861E85D64AF228FBEFE0937461F0C547CA04D393EF9F5D17` | Listed, not embedded |
| Application example | `empty.c` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\empty.c` | Initialization, sampling, and output call order | 1425 B / `80D0E382D5E3D6166A5CEA252C8DDC407D1C3B88117C5E82474FBE8C696538F3` | Listed, not embedded |
| SysConfig evidence | `empty.syscfg` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\empty.syscfg` | Device, pins, clock, SysTick, and UART settings | 2632 B / `DBA5B6B470AA26678D283F2EF57B445EB40965257B0F6A6FB56369C68DA6F024` | Listed, read-only, not embedded |
| Link evidence | `Debug/YbImu_IIC.map` | `D:\desktop\百度网盘\高精度IMU姿态传感器\5.源码\多主控通讯\MSPM0\CCS\YbImu_IIC\Debug\YbImu_IIC.map` | Historical linked symbols and resource sizes | 38933 B / `0B91C77E1EF9D42D574C7DF132B03B740D35C97655796361AF4BA7F0F412E485` | Listed, evidence only |

There is no DMP firmware array, vendor binary blob, or local sensor-fusion library in this feature.

## 4. Interface Function Documentation

### 4.1 Data Type

Exact source definition:

```c
typedef struct {
    float accel[3];
    float gyro[3];
    float mag[3];
    float quat[4];
    float euler[3];
    float baro[4];
    char  version[8];
} imu_measurement_t;
```

The structure occupies 88 bytes in the historical MSPM0 link. `version` is never populated by the current driver.

### 4.2 Raw Bus Interfaces

```c
int IMU_ReadBytes(uint8_t dev_addr, uint8_t reg_addr,
                  uint8_t *buf, uint16_t len);
int IMU_WriteBytes(uint8_t dev_addr, uint8_t reg_addr,
                   const uint8_t *buf, uint16_t len);
```

Both forward to `i2cRead()`/`i2cWrite()`. Their `uint16_t len` is narrowed to `uint8_t`, so values above 255 wrap. The source does not validate `buf` or `len`.

Low-level return codes:

| Function | Return | Meaning |
|---|---:|---|
| `i2cWrite` | 0 | Success |
| `i2cWrite` | 1 | Slave-address write phase NACK |
| `i2cWrite` | 2 | Register-address phase NACK |
| `i2cWrite` | `3 + i` | Data byte `i` NACK |
| `i2cRead` | 0 | Success |
| `i2cRead` | 1 | First slave-address write phase NACK |
| `i2cRead` | 2 | Register-address phase NACK |
| `i2cRead` | 3 | Repeated-START slave-address read phase NACK |

### 4.3 Command Interface

```c
int IMU_I2C_SendCommand(uint8_t function, uint16_t value);
```

Writes `value` as two little-endian bytes to the supplied function/register. It preserves the positive low-level write error code.

### 4.4 Measurement Interfaces

Exact signatures:

```c
int IMU_I2C_ReadAccelerometer(float out[3]);
int IMU_I2C_ReadGyroscope(float out[3]);
int IMU_I2C_ReadMagnetometer(float out[3]);
int IMU_I2C_ReadQuaternion(float out[4]);
int IMU_I2C_ReadEuler(float out[3]);
int IMU_I2C_ReadBarometer(float out[4]);
int IMU_I2C_ReadVersion();
int IMU_I2C_ReadAll(imu_measurement_t *out);
```

- Measurement functions return `0` on bus success and `-1` on any bus error.
- Individual measurement functions still perform the bus read when `out == NULL`, then discard the decoded result and return success.
- `IMU_I2C_ReadAll()` rejects `NULL`, calls six measurement functions in a fixed sequence, and stops on the first error.
- `IMU_I2C_ReadVersion()` prints a three-part version and does not return it to the caller.
- The exact version declaration uses empty parentheses, not `(void)`; preserve this fact when auditing C prototype compatibility.

### 4.5 Calibration Interfaces

```c
int IMU_I2C_CalibrationImu(void);
int IMU_I2C_CalibrationMag(void);
int IMU_I2C_CalibrationTemp(float now_temperature);
```

| Function | Request | Polling | Success | Timeout / Error |
|---|---|---|---|---|
| `IMU_I2C_CalibrationImu` | Write `0x01` to `0x70` | Read `0x70` every 100 ms | State `1` | 7000 ms timeout; `-1` timeout, `-2` bus failure, other state returned negated |
| `IMU_I2C_CalibrationMag` | Write `0x01` to `0x71` | Read `0x71` every 100 ms | State `1` | No timeout; can block forever; bus failure `-2` |
| `IMU_I2C_CalibrationTemp` | Write signed temperature x100 to `0x73` | Read `0x73` every 100 ms | State `1` | Accepts -50.00 to +50.00 C; 2000 ms timeout |

All three routines print status text through `printf`.

### 4.6 Low-Level Port Interfaces

Exact header declarations:

```c
int IIC_Start(void);
void IIC_Stop(void);
void IIC_Send_Byte(uint8_t txd);
uint8_t IIC_Read_Byte(void);
int IIC_Wait_Ack(void);
void IIC_Ack(void);
void IIC_NAck(void);
int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);
int i2cRead(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf);
```

The implementation defines `IIC_Send_Ack(unsigned char ack)` but does not declare it in `IOI2C.h`; the declared `IIC_Ack()` and `IIC_NAck()` functions are not implemented. `IIC_Start()` is declared to return `int` but reaches the end without returning a value. Current callers ignore its result.

### 4.7 Global State

```c
imu_measurement_t imu_data;                /* empty.c, 88 bytes */
volatile unsigned int delay_times = 0;     /* delay.c, unused */
volatile uint8_t  recv0_buff[128];         /* usart.c, optional */
volatile uint16_t recv0_length;
volatile uint8_t  recv0_flag;
```

No global state inside `imu_i2c_driver.c` tracks sample validity, timestamps, calibration state, or bus ownership.

## 5. Implementation Details

### 5.1 Data Flow

```text
main()
  -> SYSCFG_DL_init()
  -> USART_Init()
  -> IMU_I2C_ReadVersion()
       -> read_register(0x01, 3)
  -> repeated IMU_I2C_ReadAll(&imu_data)
       -> six typed read functions
       -> read_register(function, length)
       -> IMU_ReadBytes(0x23, function, buffer, length)
       -> i2cRead()
       -> GPIO software-I2C + delay_us()
  -> printf fields
  -> delay_ms(50)
```

There is no explicit IMU initialization or device-ready check. The application assumes the module is powered, configured, and responsive before the first version read.

### 5.2 I2C Transaction Format

Read transaction:

1. START.
2. Send `(0x23 << 1) | 0`, equal to `0x46`.
3. Send one-byte register/function address.
4. Repeated START.
5. Send `(0x23 << 1) | 1`, equal to `0x47`.
6. Read `len` bytes; ACK every byte except the final byte, which receives NACK.
7. STOP.

Write transaction:

1. START.
2. Send `0x46`.
3. Send one-byte register/function address.
4. Send `len` data bytes.
5. STOP.

No transaction-level deadline, bus-busy check, bus recovery, arbitration detection, or clock-stretch support exists.

### 5.3 Data Conversion

Raw 16-bit values are little-endian signed integers:

```c
raw = (int16_t)((bytes[1] << 8) + bytes[0]);
```

Scaling:

| Value | Register | Bytes | Conversion | Output Unit |
|---|---:|---:|---|---|
| Acceleration XYZ | `0x04` | 6 | `raw * (16.0 / 32767.0)` | g |
| Gyroscope XYZ | `0x0A` | 6 | `raw * (2000.0 / 32767.0) * pi / 180` | rad/s |
| Magnetometer XYZ | `0x10` | 6 | `raw * (800.0 / 32767.0)` | uT |
| Quaternion WXYZ | `0x16` | 16 | Four little-endian 32-bit floats | Unitless |
| Euler roll/pitch/yaw | `0x26` | 12 | Three floats multiplied by `57.2957795` | Degrees in actual implementation |
| Barometer group | `0x32` | 16 | Four little-endian 32-bit floats | See section 6 |

`memcpy()` is used to load each float, which avoids unaligned pointer dereferencing. The protocol assumes 32-bit IEEE-754 floats and matching little-endian byte order. The historical build uses `-mlittle-endian` and soft-float ABI.

### 5.4 Sampling Coherency

`IMU_I2C_ReadAll()` is not a single device snapshot. It performs six transactions in this order: accelerometer, gyroscope, magnetometer, quaternion, Euler, barometer. Values may therefore come from different internal IMU update instants.

If a later read fails, earlier fields in the caller's structure have already been overwritten while later fields remain old. The function provides no valid-field mask or timestamp.

### 5.5 Calibration State Flow

```text
write request
  -> write failure: return -2
  -> every 100 ms read same function register
       state == 0: busy, continue
       state == 1: success, return 0
       bus read failure: return -2
       configured timeout reached: return -1
       other nonzero state: return -state
```

Magnetometer calibration passes timeout `0`, which the implementation interprets as no timeout.

### 5.6 Timing and Concurrency

- All transactions and calibration waits are blocking busy-waits.
- No interrupt masking protects bit-banged timing. UART or other interrupts can stretch software-generated bit periods.
- No mutex protects SDA/SCL or the port mode changes. Only one execution context may use the bus at a time.
- Do not call the current driver from an ISR: it can block, call `printf`, and wait seconds during calibration.
- The example period is not exactly 50 ms. It is six I2C reads plus extensive blocking UART output plus `delay_ms(50)`.
- From literal delay calls, write bits use about 11 us per bit and read bits about 15 us per bit, before GPIO/function overhead. This suggests a bus rate below roughly 91 kHz for writes and 67 kHz for reads, but it is an engineering inference and has not been measured.

## 6. Configuration Parameter Table

### 6.1 Protocol and Register Constants

| Macro / Parameter | Default | Meaning | Used by Current Driver |
|---|---:|---|---|
| `IMU_I2C_ADDRESS` | `0x23` | 7-bit slave address | Yes |
| `IMU_FUNC_VERSION` | `0x01` | Three-byte firmware version | Yes |
| `IMU_FUNC_RAW_ACCEL` | `0x04` | Raw acceleration | Yes |
| `IMU_FUNC_RAW_GYRO` | `0x0A` | Raw gyroscope | Yes |
| `IMU_FUNC_RAW_MAG` | `0x10` | Raw magnetometer | Yes |
| `IMU_FUNC_QUAT` | `0x16` | Quaternion WXYZ | Yes |
| `IMU_FUNC_EULER` | `0x26` | Euler roll/pitch/yaw | Yes |
| `IMU_FUNC_BARO` | `0x32` | Height, temperature, pressure, pressure difference | Yes |
| `IMU_FUNC_CALIB_IMU` | `0x70` | IMU calibration command/status | Yes |
| `IMU_FUNC_CALIB_MAG` | `0x71` | Magnetometer calibration command/status | Yes |
| `IMU_FUNC_CALIB_BARO` | `0x72` | Barometer calibration | Macro only; no helper |
| `IMU_FUNC_CALIB_TEMP` | `0x73` | Temperature calibration command/status | Yes |
| `IMU_FUNC_REQUEST_DATA` | `0x80` | Request data | Macro only |
| `IMU_FUNC_RETURN_STATE` | `0x81` | Return state | Macro only |
| `IMU_FUNC_RESET_FLASH` | `0xA0` | Reset flash | Macro only |
| `IMU_FUNC_REBOOT_DEVICE` | `0xA1` | Reboot device | Macro only |

The external module protocol document is absent, so the semantics of the macro-only functions and legal values for `IMU_I2C_SendCommand()` are unverified.

### 6.2 Scale and Unit Parameters

| Parameter | Source Value | Valid Range / Meaning | Ownership |
|---|---:|---|---|
| Accelerometer full scale | 16 g | Raw signed range mapped by `/32767` | Hard-coded driver assumption |
| Gyroscope full scale | 2000 deg/s | Converted to rad/s | Hard-coded driver assumption |
| Magnetometer full scale | 800 uT | Raw signed range mapped by `/32767` | Hard-coded driver assumption |
| Euler conversion | `57.2957795` deg/rad | Multiplies incoming float | Hard-coded driver behavior |
| Temperature calibration multiplier | 100 | 0.01 C per LSB | Hard-coded protocol assumption |
| Temperature calibration input | -50.0 to +50.0 C inclusive | Outside range returns `-1` without bus access | Driver validation |

### 6.3 Calibration Timing

| Parameter | Default | Consequence |
|---|---:|---|
| Poll interval | 100 ms | Blocking read cadence |
| IMU calibration timeout | 7000 ms | Up to 71 status reads depending on boundary timing |
| Magnetometer timeout | 0 (disabled) | Infinite blocking if state stays zero |
| Temperature timeout | 2000 ms | Up to 21 status reads depending on boundary timing |

### 6.4 Barometer Fields

The source orders `baro[4]` as height, temperature, pressure, and pressure difference. `empty.c` labels them `m`, `C`, `Pa`, and `Pc`. The first three units are observed labels, not datasheet-verified. `Pc` is not a standard pressure unit and is treated as an unresolved source-label issue.

### 6.5 SysConfig Parameters

| Setting | Source Value |
|---|---|
| Device | MSPM0G3507 |
| Package | LQFP-64 (PM) |
| MSPM0 SDK metadata | 2.02.00.05 |
| SysConfig source metadata | tool 1.21.1+3772 |
| GPIO instance | `I2C`, PORTA, SDA `PA13`, SCL `PA12`, initial SET |
| SysTick | Enabled, period enabled, period 32 |
| UART | `UART_0`, UART0, RX `PA11`, TX `PA10`, MFCLK, 115200, RX IRQ |
| Debug | SWDIO `PA19`, SWCLK `PA20` |

Old generated make rules reference SysConfig CLI 1.23.0 and MSPM0 SDK 2.02.00.05. Those tool installations and generated outputs are not available at their recorded `E:\SoftWare\...` paths on the extraction machine.

## 7. Integration Steps

### 7.1 Target-Neutral Requirements

The target must provide:

1. A blocking register read that sends a one-byte register address, repeated START, then reads 1 to 255 bytes from 7-bit address `0x23`.
2. A blocking register write for 1 to 255 bytes.
3. A millisecond delay for calibration polling.
4. A defined 32-bit IEEE-754 little-endian decode policy, or explicit byte conversion on a different architecture.
5. Optional logging compatible with the driver's `printf` calls, or a driver edit that removes logging from the protocol layer.
6. Single-owner serialization around the bus.

### 7.2 Recommended Layer Boundary

Keep the public measurement API stable, but move platform operations behind a small port interface. A representative target-side contract is:

```c
#ifndef YBIMU_PORT_H
#define YBIMU_PORT_H

#include <stddef.h>
#include <stdint.h>

int ybimu_port_read(uint8_t address_7bit, uint8_t reg,
                    uint8_t *data, size_t length,
                    uint32_t timeout_ms);
int ybimu_port_write(uint8_t address_7bit, uint8_t reg,
                     const uint8_t *data, size_t length,
                     uint32_t timeout_ms);
void ybimu_port_delay_ms(uint32_t delay_ms);

#endif
```

This is an unverified recommendation, not source code. It prevents silent `uint16_t` to `uint8_t` truncation and gives each transaction a deadline.

### 7.3 Initialization Order

1. Initialize clocks and GPIO or the target hardware-I2C peripheral.
2. Configure SDA/SCL for open-drain operation and install pull-ups appropriate to bus capacitance and voltage.
3. Initialize the timer/delay service.
4. Initialize optional logging.
5. Wait for the external IMU's documented boot time; the source does not specify it.
6. Read register `0x01` and require an expected version/response before enabling consumers.
7. Start periodic acquisition.

For source-equivalent MSPM0 behavior, manually recreate the settings in section 6.5 with SysConfig. Do not copy or edit generated `ti_msp_dl_config.*` files.

### 7.4 Main-Loop Integration

Use a temporary sample so a failed multi-read does not partially overwrite the last accepted application value:

```c
static imu_measurement_t latest_imu;

void imu_poll_once(void)
{
    imu_measurement_t next;
    int rc = IMU_I2C_ReadAll(&next);

    if (rc == 0) {
        latest_imu = next;
        /* Publish latest_imu and a target timestamp here. */
    } else {
        /* Increment an error counter; retain the previous valid sample. */
    }
}
```

This snippet compiles with the extracted public header and a C implementation that supports structure assignment. It does not make the six underlying reads atomic at the sensor.

### 7.5 Calibration Integration

- Run calibration only from a task or main-loop state that may block.
- Replace the magnetometer's infinite wait with an application-owned deadline before production use.
- Surface distinct send, read, timeout, and device-state errors rather than only printing them.
- Prevent normal acquisition from touching the bus during calibration.
- Follow the vendor's physical motion/orientation procedure; it is absent from this project.

### 7.6 Interrupt and Concurrency Integration

No IMU ISR needs migration. If the target uses asynchronous I2C/DMA, the extracted synchronous API needs a completion/state layer. If multiple tasks use the same bus, protect complete register transactions with one mutex. Do not lock separately around individual GPIO edges.

## 8. Testing and Verification

### 8.1 Current Evidence

- All manifest source files were readable and hashed on 2026-07-22.
- `Debug/YbImu_IIC.map` records a successful historical link on 2025-10-29 and contains the symbols for the example's used read path.
- The historical link does not prove unused functions such as calibration helpers or `IMU_WriteBytes()` were compiled into the final image; linker garbage collection omitted them.
- No current `.out`, object files, generated SysConfig directory, installed compiler at the recorded path, hardware log, oscilloscope capture, or automated test is present.
- No build was run during extraction because the generated SysConfig inputs and recorded toolchain are absent, and extraction must not regenerate protected files.

### 8.2 Host Unit Tests with a Mock Bus

| Test | Input / Fault | Expected Result |
|---|---|---|
| Accelerometer scale | Raw LE `0x7FFF`, `0x8001`, `0x0000` | Approximately `+16`, `-16`, `0` g according to source formula |
| Gyroscope scale | Raw LE known values | Source formula result in rad/s |
| Magnetometer scale | Raw LE known values | Source formula result in uT |
| Float decode | Known little-endian bytes for `1.0f`, `-2.0f` | Exact decoded values |
| Euler unit | Incoming `pi/2` float | Approximately 90 degrees, documenting actual behavior |
| Read error propagation | Fail each bus phase | Typed read returns `-1`; raw API preserves positive code |
| Partial `ReadAll` | Fail third through sixth read separately | Function stops immediately; temporary-sample wrapper retains last accepted sample |
| Temperature bounds | -50, +50, below -50, above +50 | Boundary values sent; out-of-range values return `-1` without write |
| Calibration states | State sequence 0,0,1 | Poll interval and final success are correct |
| Invalid lengths | 0 and >255 | Target port rejects them; do not execute current low-level implementation with length 0 |

### 8.3 Hardware Bus Tests

1. Use a logic analyzer to confirm `0x46`/`0x47`, register byte, repeated START, ACK/NACK order, and STOP.
2. Measure SCL high/low periods and effective rate under UART RX interrupt load.
3. Verify SDA/SCL idle voltage and rise time; confirm pull-up values and that neither endpoint actively drives against another device.
4. Disconnect the IMU and confirm each low-level NACK code and application recovery.
5. Hold SDA low during startup and verify a target-added bus recovery mechanism.
6. Compare every field with the vendor tool or a known-good host implementation.

### 8.4 Data and Performance Acceptance Tests

- Stationary: log at least 60 s of acceleration, gyro, magnetometer, quaternion, and Euler data; report mean, standard deviation, dropouts, and timestamp interval.
- Rotation: compare roll/pitch/yaw direction, axis order, wrap convention, and units against a known reference.
- Coherency: compare six-read `ReadAll()` against any module-supported snapshot/burst command if documented.
- Rate: measure complete `IMU_I2C_ReadAll()` duration and maximum jitter. Do not infer a 20 Hz sample rate solely from `delay_ms(50)`.
- Calibration: test success, explicit device failure, disconnected bus, and timeout paths. Put an application timeout around magnetometer calibration.
- Long run: count bus errors and stale samples over at least one hour under expected cable length and motor/EMI conditions.

No numeric accuracy, update-rate, or calibration acceptance threshold can be verified without the specific YbImu protocol/datasheet and hardware measurements.

## 9. Notes and Known Issues

### 9.1 High-Risk Issues

1. **GPIO high level is actively driven.** The current port is not standard open-drain I2C, cannot honor clock stretching, and is unsafe for true multi-master arbitration.
2. **Magnetometer calibration has no timeout.** A state that remains zero blocks forever.
3. **Zero-length read is unsafe.** `i2cRead()` evaluates `len - 1`; with `uint8_t len == 0`, the loop bound wraps and can overrun the buffer.
4. **Length truncation is silent.** Public raw APIs accept `uint16_t` but pass an 8-bit length.
5. **No transaction deadline or bus recovery exists.** Interrupts may also distort software-I2C timing.

### 9.2 Behavioral and API Issues

1. `IMU_I2C_ReadEuler()` is documented in the header/source comment as radians, but multiplies by radians-to-degrees and the application labels the output degrees. Actual output is degrees if the incoming module float is radians.
2. `IMU_I2C_ReadAll()` is six non-atomic transactions and can leave a partially updated structure on failure.
3. `imu_measurement_t.version[8]` is never written; `IMU_I2C_ReadVersion()` only prints three bytes.
4. `uint8_t register_data[3] = {-1};` followed by `register_data[0] != -1` makes the fallback comparison ineffective due integer promotion; a successful read always prints a version.
5. `IIC_Start()` declares `int` but has no return statement.
6. `IIC_Send_Ack()` is implemented but missing from the header; `IIC_Ack()` and `IIC_NAck()` are declared but not implemented.
7. Individual typed reads accept `NULL` output, still consume bus time, and return success after discarding the result.
8. Calibration and version routines directly call `printf`, coupling protocol behavior to a logging backend.
9. `IMU_FUNC_CALIB_BARO`, `IMU_FUNC_REQUEST_DATA`, `IMU_FUNC_RETURN_STATE`, `IMU_FUNC_RESET_FLASH`, and `IMU_FUNC_REBOOT_DEVICE` have no dedicated implementation or documented legal payload.
10. Barometer pressure-difference unit is printed as `Pc`, which is unresolved.

### 9.3 Extraction Gaps

- External IMU model/revision, datasheet, register protocol, boot time, update rate, axis convention, float format guarantee, calibration procedure, and electrical limits are not included.
- Generated `ti_msp_dl_config.h/.c` and `device.opt` are absent, so exact generated macro expansions and final clock-register values cannot be inspected.
- Historical build paths refer to another workspace and an `E:` tool installation that does not exist on the extraction machine.
- No current build, hardware run, serial log, or measurement trace is available.
- The source does not state licensing or redistribution terms for the driver files. Preserve original archive/license context when redistributing.

### 9.4 Migration Recommendations

- Prefer a hardware-I2C port with open-drain pins, explicit timeout, and bus recovery when the target supports it.
- Keep protocol conversion code separate from bus and logging code.
- Validate all pointers and enforce `1 <= len <= 255` for source-compatible transactions.
- Return structured status codes and timestamps.
- Add one explicit IMU initialization/probe API.
- Clarify Euler and barometer units using the vendor protocol before changing public semantics.
- Do not treat the historical map or successful serial output as proof of sensor accuracy.

## 10. Appendix

### 10.1 Representative Exact Source Fragments

Fixed address and raw conversion:

```c
#define IMU_I2C_ADDRESS 0x23

static int16_t to_int16(const uint8_t *bytes)
{
    return (int16_t)((bytes[1] << 8) + bytes[0]);
}

static float to_float(const uint8_t *bytes)
{
    float value;
    memcpy(&value, bytes, sizeof(float));
    return value;
}
```

Observed application call order:

```c
SYSCFG_DL_init();
USART_Init();
IMU_I2C_ReadVersion();

while (1) {
    IMU_I2C_ReadAll(&imu_data);
    /* printf fields */
    delay_ms(50);
}
```

Complete source files are intentionally not duplicated here. Load the exact hashed files from the manifest in section 3.4 to avoid divergence.

### 10.2 Manual MSPM0 Configuration Checklist

For a source-equivalent MSPM0G3507 setup, apply these settings manually in the target project's SysConfig:

- Device/package: MSPM0G3507, LQFP-64 PM.
- SDA GPIO: PORTA `PA13`, initial high.
- SCL GPIO: PORTA `PA12`, initial high.
- SysTick: enabled with period enabled; source period `32` and code assumes 32 MHz.
- Optional UART0: TX `PA10`, RX `PA11`, MFCLK, 115200 baud, RX interrupt enabled.
- SWD: SWDIO `PA19`, SWCLK `PA20` if the target board uses the same debug mapping.
- Add proper external pull-ups and select open-drain behavior where supported.

Do not edit generated `ti_msp_dl_config.h` or `ti_msp_dl_config.c`; regenerate them only through the target project's normal human-controlled SysConfig workflow.

### 10.3 Handoff to `$migrate-feature`

Source-specific facts:

- MCU/framework: MSPM0G3507, TI DriverLib, NoRTOS.
- Current transport: GPIO software I2C on `PA13`/`PA12`.
- Sensor protocol: 7-bit address `0x23`, one-byte function/register addressing.
- Public API and all required files: sections 3 and 4.
- Current configuration: sections 2 and 6.
- Known correctness and validation gaps: sections 8 and 9.

Target-neutral migration contract:

- Provide serialized register read/write, delay, optional logging, and a verified electrical interface.
- Preserve the extracted conversions until the vendor protocol confirms any correction.
- Treat hardware-I2C, timeout/error redesign, and coherent sampling as target-side improvements requiring verification.
- Load every required source asset from section 3.4 before implementation.

### 10.4 Related Documents

- Source project `README.md` is a generic TI empty-project README and contains no IMU protocol details.
- No YbImu datasheet or protocol PDF was found under the source-project root.

**End of document**
