# Open-Loop Line Tracker

This is a pure control module: eight digital grayscale samples enter and two
logical `-1000..1000` permille commands leave. It has no MSPM0, motor, encoder,
or PWM-period dependency. The input contract is `1 = black line`, `0 = white
background`, with sensor index 0 at the left edge by default.

The tracker restores the legacy weights `[-10,-8,-5,-1,1,5,8,10]` and uses a
P/D correction. Defaults are 225 permille base, 50 minimum forward, 500 maximum
forward, `Kp=25`, and `Kd=2`. With the current 3200-count L520 adapter these map
to 720 base, 160 minimum, and 1600 maximum counts.

All-black input is an intersection and commands the base value straight.
Initial all-white input commands zero. After a known line is lost, the tracker
searches in the last direction at 50/300 permille for 100 updates (500 ms),
then commands zero while remaining ready to reacquire the line.
