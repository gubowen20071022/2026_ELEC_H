# StartupServo

`StartupServo` controls the existing 270-degree positional servo on PB9 before
the race lap-selection window begins.

## Behavior

- Starts from the angle established by `Servo_Init()` (normally 135 degrees).
- Moves to 0 degrees, then continuously sweeps `0 -> 270 -> 0`.
- Advances 5 degrees every 50 ms, approximately 100 degrees per second.
- Locks immediately when `stop_requested` is true.
- Keeps the PWM timer running after locking so the servo holds its position.
- Uses no blocking delay and performs no direct MSPM0 register access.

## Integration

The feature is currently disabled by `RACE_STARTUP_SERVO_ENABLED` in
`race_controller_config.h`. Set the macro to `1` and rebuild to restore it.

Call `StartupServo_Init()` after `Servo_Init()`. Call `StartupServo_Task()`
from the main loop using the monotonic millisecond timebase. RaceController
passes the latched OpenMV startup-stop event into the task and starts the full
five-second selection window only after `StartupServo_IsLocked()` becomes true.

The OpenMV stop-line matcher is intentionally disabled until the exact UART
message is defined. Ordinary distance messages therefore cannot lock the servo.
