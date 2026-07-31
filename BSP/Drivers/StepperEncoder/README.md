# Stepper Encoder

This module reads the MS42CG A/B quadrature output through the MSPM0G3507
TIMG8 hardware QEI decoder. It extends the 16-bit hardware counter to a signed
32-bit relative multi-turn position.

## Hardware

| Signal | Pin | Generated function |
|---|---|---|
| Encoder A / PHA | PA1 | TIMG8_CCP0 |
| Encoder B / PHB | PA0 | TIMG8_CCP1 |
| Encoder PWM | PA31 | TIMG7_CCP1 combined capture |
| Encoder Z | PA8 | GPIO rising-edge interrupt |

The LaunchPad PA0 LED circuit can load encoder B. Open jumper J4 or verify the
signal electrically before hardware testing. Confirm the encoder output voltage
is compatible with 3.3 V MSPM0 inputs.

Encoder PWM reports a diagnostic 0 to 360 degree angle and becomes invalid when
no valid capture pair arrives for 100 ms. Encoder Z reports signed index
crossings and the A/B count at the last crossing. A/B QEI remains the only
closed-loop feedback path; PWM and Z never command or correct motor motion.

## Runtime

`StepperEncoder_Init()` snapshots the already-running generated QEI counter.
It also starts TIMG7 capture and configures PA8 with a pull-down, hysteresis,
and a rising-edge interrupt. The PWM ISR snapshots period and high-time capture
registers as one pair and manually reloads TIMG7 for the `TIMER_ERR_01`
workaround.
`StepperEncoder_Tick()` must run every 5 ms before
`StepperClosedLoop_Process()`. A movement greater than 32767 QEI counts between
ticks is ambiguous because the hardware counter is 16-bit.

The controller initializes at the current shaft position and stays idle until
`StepperClosedLoop_SetTargetAngle()` receives a target.
