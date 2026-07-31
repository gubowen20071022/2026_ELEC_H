# Stepper Encoder SysConfig Readback

SysConfig and generated `ti_msp_dl_config.[ch]` files are read-only to the
firmware migration workflow. Apply future changes manually in CCS and regenerate.

The configuration generated on 2026-07-31 was verified as:

| Resource | Generated setting |
|---|---|
| STEP PWM | `STEPPER_PULSE`, TIMG6_CCP0, PB6, 1 MHz timer clock, active-high 10 us pulse |
| QEI | `STEPPER_ENCODER_QEI`, TIMG8, two-input mode, load 65535, auto-start |
| PHA | PA1 / TIMG8_CCP0, non-inverted |
| PHB | PA0 / TIMG8_CCP1, non-inverted |
| Encoder PWM | `CAPTURE_0`, TIMG7 combined capture, input channel 1, PA31 / CCP1 |
| PWM timer | BUSCLK / 32 = 1 MHz, load 49999, 50 ms range, generated stopped |
| PWM interrupts | CC0_DN rising/period and CC1_DN falling/high-time |
| Encoder Z | `ENCODER_Z`, PA8 GPIO input, rising-edge interrupt |
| DMA | None |
| QEI interrupt | None; the counter is polled every 5 ms |

Expected generated identifiers are `STEPPER_ENCODER_QEI_INST`,
`GPIO_STEPPER_ENCODER_QEI_PHA_PIN`, and
`GPIO_STEPPER_ENCODER_QEI_PHB_PIN`, `CAPTURE_0_INST`,
`CAPTURE_0_INST_LOAD_VALUE`, `GPIO_CAPTURE_0_C1_PIN`, and
`ENCODER_Z_Z_PIN`.

The generated Z input has no pull resistor. Firmware intentionally reapplies
PA8 as an input with pull-down and hysteresis before enabling its interrupt.
TIMG7 is generated stopped and is started by the port after IRQ setup.

The same readback shows MPU6050 software I2C as `SDA=PB9`, `SCL=PB8`.
The hand-written port treats PA28 ENA as active high and waits 10 us after an
actual PB7 DIR level change before starting STEP pulses.
