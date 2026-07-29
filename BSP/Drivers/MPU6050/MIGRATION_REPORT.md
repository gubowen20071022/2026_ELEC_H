# MPU6050 DMP Migration Report

## Source-to-target API map

| Source API | Target API | Notes |
| --- | --- | --- |
| `MPU6050_WriteReg()` | `MPU6050_WriteReg()` -> `bsp_port_mpu6050_write()` | Synchronous software-I2C register write. |
| `MPU6050_ReadData()` | `MPU6050_ReadData()` -> `bsp_port_mpu6050_read()` | Uses a repeated start and final-byte NACK. |
| GPIO I2C macros | `bsp_port_mpu6050.c` | DriverLib access is isolated in the MSPM0 port layer. |
| `mget_ms()` stub | `bsp_port_time_ms()` | Real monotonic 1 ms SysTick timebase. |
| `mpu_dmp_init()` | `Attitude_Init()` | Initialization failures are now propagated. |
| `mpu_dmp_get_data()` | `Attitude_Task()` / `Attitude_GetLatest()` | Runs at 100 Hz and drains queued FIFO packets. |

## Resource allocation

| Resource | Allocation |
| --- | --- |
| MPU6050 address | `0x68`, AD0 low |
| Software-I2C SDA | PA0 / `I2C_SDA_PIN` |
| Software-I2C SCL | PA1 / `I2C_SCL_PIN` |
| GPIO electrical mode | Open-drain, externally pulled up to 3.3 V |
| Nominal half-period | 5 us plus software overhead |
| DMP output rate | 100 Hz |
| DMP packet | 32 bytes |
| Timebase | SysTick reconfigured at runtime to 1 ms |
| MPU interrupt / DMA | Not used; FIFO is polled |

PA0/PA1 are separate from the hardware I2C1 OLED bus on PA16/PA15. No
transport can use PA0/PA1 concurrently unless it shares the same software-I2C
implementation and serialization policy.

## SysConfig confirmation

No manual SysConfig change was required. The existing generated configuration
was verified read-only:

1. GPIO group `I2C` assigns PA0 as SDA and PA1 as SCL.
2. Both pins start high and are declared open-drain.
3. The generated names are `I2C_PORT`, `I2C_SDA_PIN`, `I2C_SCL_PIN`,
   `I2C_SDA_IOMUX`, and `I2C_SCL_IOMUX`.
4. Hardware I2C1 remains assigned to the OLED on PA16/PA15.
5. No MPU GPIO interrupt or DMA resource is allocated.

`empty.syscfg`, `ti_msp_dl_config.h`, and `ti_msp_dl_config.c` were not edited or
regenerated during this migration.

## Corrected source behavior

- Register constants are stored in real `uint8_t` objects before writes; the
  invalid integer-to-pointer calls from the source were not copied.
- DMP initialization returns error `10` when the underlying `mpu_init()` fails.
- eMPL timestamps now use a monotonic millisecond timebase.
- The attitude task runs every 10 ms and drains up to 32 queued FIFO packets,
  retaining the newest quaternion.
- Quaternion pitch input is clamped before `asinf()` to prevent rounding-domain
  errors.
- Raw gyro, acceleration, temperature, and ID APIs return explicit transport
  status and initialize outputs on read failure.

## Verification

- All new and modified translation units pass TI ARM Clang 4.0.4 LTS in
  syntax-only mode with the project's generated `device.opt`.
- A direct link against the current generated configuration succeeded without
  invoking SysConfig.
- Linked usage: 37,848 bytes Flash and 4,888 bytes SRAM.
- The linker retained the existing default 2 KiB heap warning.

Hardware verification still required:

1. Confirm PA0/PA1 idle near 3.3 V and have suitable external pull-ups.
2. Verify `WHO_AM_I` returns `0x68` and startup prints `MPU6050 DMP init: 0`.
3. Capture the software-I2C waveform and check rise time and absence of
   push-pull contention.
4. Run at 100 Hz for at least 10 minutes with no FIFO overflow or growing error
   count.
5. Calibrate `gyro_orientation` for the actual sensor mounting.
6. Measure stationary yaw drift; the six-axis DMP yaw is relative, not a compass
   heading.
