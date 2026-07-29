# L520 Dual Motor Driver

This module controls two 12 V L520 geared brushed motors through a high-current
`IN1/IN2/PWM` bridge. TIMA1 provides two 10 kHz PWM channels; four GPIOs select
direction and PB18 is the shared power-stage enable. Generated identifiers keep
the historical `TB6612` name, but a normal TB6612 module is not rated for the
motor's 3.2 A stall current.

## Active Open-Loop Path

The active path is:

```text
8-channel grayscale sensor
  -> OpenLoopLineTracker (pure P/D and lost-line state)
  -> BasicLineFollower (run/fault state)
  -> DifferentialDrive (left/right permille adapter)
  -> L520Motor (paired signed PWM)
  -> MSPM0 port (TIMA1 + direction GPIO + PB18)
```

Boot is fail-safe: both PWM channels are zero, all direction inputs are low,
and PB18 is low. The application arms or disarms both channels together. Direct
encoder inputs and the former TIMG0 speed-loop resource have been removed.

`DifferentialDrive_SetOpenLoopPermille()` is the application-facing motor API.
It accepts logical left/right commands in `-1000..1000`, maps motor A to the
left side and motor B to the right side, applies board polarity, and converts to
the current 3200-count PWM period. This adapter is the only file that must
change when replacing the power driver.

The L520 driver also exposes paired low-level operations:

```c
L520_Motor_Init();
L520_Motor_EnablePair(true);
L520_Motor_SetPairSignedPwm(motor_a_counts, motor_b_counts);
L520_Motor_StopAll();
L520_Motor_EnablePair(false);
```

A polarity reversal first stops both outputs for one caller update. The next
matching command applies the new direction. `L520_Motor_GetStatus()` reports
enable state, applied PWM, and whether this reversal guard is active. Existing
single-channel APIs remain available for direct open-loop use.

Always perform first motion with lifted wheels and a current-limited supply.
Software limiting does not replace hardware over-current, thermal, and
under-voltage protection.
