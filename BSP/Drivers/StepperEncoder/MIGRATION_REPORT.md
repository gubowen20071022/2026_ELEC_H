# Stepper Encoder Closed-Loop Migration Report

## Scope

Migrated the A/B hardware-QEI position path, encoder PWM and Z diagnostics, and
segmented stepper position controller from
`feature_extraction_stepmotor_encder.md`. The UART demo remains omitted because
the target application owns UART0 and has no stepper command console.

## Mapping

| Source behavior | Target implementation |
|---|---|
| TIMG8 16-bit QEI | `bsp_port_stepper_encoder.c` |
| Multi-turn count, zero, angle, speed | `StepperEncoder` driver |
| TIMG7 PWM period/high capture | Paired snapshot in `StepperEncoder_PwmIRQHandler()` |
| PA8 Z index | Shared GPIOA group dispatch and signed diagnostic count |
| Finite STEP burst | Existing non-blocking `Stepper42_StartSteps()` |
| 5 ms controller | `RaceController_Loop()` using the 1 ms time service |
| Position and feedback policy | `StepperClosedLoop` portable module |

The target preserves 4000 encoder counts/revolution, 3200 STEP pulses/revolution,
8-pulse maximum bursts, 400/450/900/1800/3000 Hz bands, three-cycle settling,
and no-feedback/direction/driver faults.

## Verification

- Generated readback: PB6/TIMG6_CCP0 STEP, PA1/PA0 TIMG8 QEI,
  PA31/TIMG7_CCP1 PWM, and PA8 Z confirmed.
- TI ARM compiler syntax check passed against SDK 2.08.00.03 and generated headers.
- `stepper_encoder_test`: passed.
- `stepper_encoder_port_test`: passed.
- `stepper_closed_loop_test`: passed.
- Existing `stepper42_driver_test` and `stepper42_port_test`: passed.
- Existing race controller and motor-output regressions: passed.

## Hardware Checks Remaining

- Confirm PA0 is not loaded by LaunchPad LED jumper J4.
- Verify encoder logic levels and common ground.
- Confirm one mechanical revolution produces approximately +/-4000 counts.
- Compare PWM diagnostic angle against known shaft positions and verify it
  becomes invalid 100 ms after PWM is disconnected.
- Cross Z in both directions and verify its signed count and last A/B snapshot.
- Confirm PB7 high produces increasing QEI count; otherwise call
  `StepperClosedLoop_TogglePositiveDirection()` while stopped or change the
  direction configuration.
- Test small targets first and verify the 64-pulse feedback faults before using
  multi-turn targets. There is no homing input or travel-limit protection.
