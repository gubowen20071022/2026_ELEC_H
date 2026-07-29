# L520 Open-Loop Migration Report

## Source-to-Target Map

| Behavior | Implementation |
| --- | --- |
| DriverLib PWM/GPIO access | `bsp_port_l520_motor.c` |
| Signed PWM policy | `l520_motor.c` |
| Left/right open-loop adapter | `differential_drive.c` |
| Forward/turn application facade | `chassis_drive.c` |

## Resource Allocation

| Resource | Allocation |
| --- | --- |
| Motor A PWM/direction | PB2 TIMA1_CCP0, PA7, PA18 |
| Motor B PWM/direction | PB3 TIMA1_CCP1, PA24, PA27 |
| Shared enable | PB18, reset/init low |
| DMA | None |

PB6, PB7, PA28, PA31 and TIMG0 are no longer allocated to the motor stack.

## Safety Behavior

- PWM is limited to 2560 of the 3200-count period.
- A sign reversal produces one zero-PWM update before applying the new direction.
- STOP drives both direction inputs low.
- The shared bridge is disabled whenever both motor channels are disabled.
- Startup never commands motion automatically.

The active stack has no encoder speed loop, stall detection, current feedback,
or hardware fault input. First motion must use lifted wheels and a
current-limited supply. Hardware over-current, thermal, and under-voltage
protection remain mandatory.
