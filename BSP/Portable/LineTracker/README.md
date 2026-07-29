# LineTracker

The race controller keeps the existing five-second K2 mode selection:

- `K2=0`: arc mode calls the existing `LineWalking()` implementation.
- `K2=1`: square mode uses `LineWalking()` on straight segments and lets
  `SquareLineTracker` take control only for corner detection, the timed
  approach, and the MPU yaw turn.

## Square Mode

Square mode uses the existing line-sensor convention: `0` is black and any
nonzero value is white. While tracking, `SquareLineTracker_Update()` only
counts black sensors among the left five inputs (`sensor[0]` through
`sensor[4]`). If fewer than four of those inputs are black, it returns no motor
command and RaceController calls `LineWalking()` with the fixed `g_line_speed`
(`300` by default). The right three inputs do not participate in corner
detection. OpenMV distance data is not connected to this speed input.

Four or more black inputs among the left five for two consecutive 5 ms updates
starts a corner. The tracker captures the current line speed and commands that
speed with zero turn for 150 ms. At the end of the 150 ms approach it captures
the latest yaw and sets the target to `wrap(current_yaw + 90 degrees)`.

The turn command is MPU-only: RaceController continues to acquire all eight
grayscale inputs, but those values do not control the motors while the tracker
owns the approach or turn. Forward speed is zero during the pivot, and a 10 ms
yaw PID produces the turn command. Defaults are KP=25, KI=0, KD=0.8, integral
limit +/-100, and output limit +/-2200. A yaw error strictly below 10 degrees
completes the turn; exactly 10 degrees remains under MPU control. The tracker
first emits a zero-speed command and `corner_completed`; normal grayscale
tracking resumes on the next loop. A 2000 ms turn timeout emits a zero-speed
command and `SQUARE_LINE_TURN_TIMEOUT`.

After a completed turn, another corner cannot trigger until the left-five
black count has fallen below four at least once. This prevents the same wide
corner marker from being detected twice.

All tunable values are in `square_line_tracker_config.h`.

## Ownership and Interfaces

`SquareLineTracker` only calculates commands and does not access GPIO, MPU, or
motor hardware. `LineWalking()` retains the existing grayscale PID and forwards
its fixed-speed/turn result through `ChassisDrive_SetMotion()`, returning `false`
if the drive rejects the command. RaceController owns sensor and yaw acquisition,
applies square and heading commands through the same ChassisDrive facade, and
handles line, MPU, motor, and timeout faults.

`SquareLineTracker_GetState()` exposes tracking, approach, turning, or fault
state for the OLED. `SquareLineTracker_GetTargetYaw()` and
`SquareLineTracker_GetYawError()` provide read-only UART diagnostics.

Both square and arc modes still use `RaceLapTracker`. Square mode uses a
five-degree lap heading window and latches a 360-degree lap event during the
MPU turn; the lap is not committed until `corner_completed`.

## Hardware Validation

No GPIO, peripheral, or SysConfig changes are required. On hardware, verify
that `yaw + 90 degrees` and the configured output sign both produce a physical
left turn. If the MPU mounting direction differs, adjust only the yaw offset
or output sign in `square_line_tracker_config.h`.
