# BSP API Index

This index lists the public interfaces declared by the project's BSP headers.
Generated SysConfig declarations and third-party InvenSense DMP internals are
not application APIs and are intentionally excluded.

## Portable modules

| Module | Public API | Purpose |
| --- | --- | --- |
| RaceController | `RaceController_Init`, `RaceController_Loop` | Initialize and advance the independent race state machine. |
| RaceController | `RaceController_GetTargetLaps`, `RaceController_GetCompletedLaps`, `RaceController_GetModePressCount`, `RaceController_GetState` | Read frozen selection results and current race progress. |
| RaceLapTracker | `RaceLapTracker_Init`, `RaceLapTracker_Update`, `RaceLapTracker_ResetOrigin` | Reusable hardware-independent signed-yaw accumulation and MPU-only lap detection. |
| RaceLapTracker | `RaceLapTracker_GetSignedTurn`, `RaceLapTracker_GetRelativeHeading` | Read the current signed accumulated turn and wrapped relative heading. |
| RaceSelection | `RaceSelection_Init`, `RaceSelection_IsExpired`, `RaceSelection_IsPollDue`, `RaceSelection_ProcessKeys` | Reusable hardware-independent selection window, rising-edge counting, and debounce. |
| RaceSelection | `RaceSelection_GetRemainingMs`, `RaceSelection_GetTargetLaps`, `RaceSelection_GetTrackMode`, `RaceSelection_GetModePressCount` | Read selection timing, lap count, and the ARC/SQUARE/HEADING_HOLD mode. |
| RaceControllerUI | `RaceControllerUI_Init`, `RaceControllerUI_Task`, `RaceControllerUI_ShowServoSearch`, `RaceControllerUI_ShowSelection`, `RaceControllerUI_StartRunning`, `RaceControllerUI_ShowRunning`, `RaceControllerUI_ShowFault`, `RaceControllerUI_ShowNoLaps`, `RaceControllerUI_ShowFinished` | OLED pages owned by RaceController; the running page is staged in RAM and incrementally renders at most one changed character per UI task period. |
| BluetoothLink | `BluetoothLink_Init`, `BluetoothLink_Task`, `BluetoothLink_GetStatus`, `BluetoothLink_IsConnected`, `BluetoothLink_SendCommand`, `BluetoothLink_TakeCommand` | Run the 100 ms PING/ACK handshake and transfer framed printable-character commands from master to the slave FIFO. |
| StartupServo | `StartupServo_Init`, `StartupServo_Task`, `StartupServo_IsLocked`, `StartupServo_GetAngle`, `StartupServo_GetState` | Nonblocking startup homing, sweep, and hold behavior for the 270-degree servo. |
| Attitude | `Attitude_Init`, `Attitude_Task` | Initialize the MPU6050 DMP and perform its nonblocking 10 ms poll. |
| Attitude | `Attitude_IsReady`, `Attitude_GetLatest`, `Attitude_GetErrorCount` | Read readiness, latest timestamped Euler sample, and read error count. |
| MPU6050Mahony | `MPU6050Mahony_Init`, `MPU6050Mahony_Task` | Independently configure the MPU6050 for 100 Hz raw six-axis sampling, perform stationary gyro calibration, and advance the Mahony filter. Do not run it with the DMP path. |
| MPU6050Mahony | `MPU6050Mahony_IsReady`, `MPU6050Mahony_GetLatest`, `MPU6050Mahony_GetErrorCount` | Read the latest timestamped quaternion/Euler sample and runtime error count. |
| OpenLoopLineTracker | `OpenLoopLineTracker_Init`, `OpenLoopLineTracker_Update` | Pure legacy-weight P/D conversion from eight `1=black` samples to left/right permille commands, including bounded lost-line search. |
| BasicLineFollower | `BasicLineFollower_Init`, `BasicLineFollower_SetRunning`, `BasicLineFollower_Update`, `BasicLineFollower_GetStatus` | Reusable basic-line application state machine with explicit arm, lost-line stop, reacquisition, and drive-fault handling; not called by the active RaceController entry. |
| DifferentialDrive | `DifferentialDrive_Init`, `DifferentialDrive_SetArmed`, `DifferentialDrive_SetOpenLoopPermille`, `DifferentialDrive_Stop`, `DifferentialDrive_GetStatus` | Driver-independent logical left/right interface; current adapter maps permille commands to L520 A/B PWM. |
| ChassisDrive | `ChassisDrive_Init`, `ChassisDrive_SetArmed`, `ChassisDrive_SetMotion`, `ChassisDrive_Stop`, `ChassisDrive_GetStatus` | Portable forward/turn facade preserving the legacy differential mix while using the active open-loop DifferentialDrive backend, explicit arming, and latched drive faults. |
| LineTracker | `LineWalking` | Grayscale PID path that reports command success and sends its unchanged forward/turn output through ChassisDrive; the active RaceController uses it in arc mode and on square straight segments. |
| LineTracker | `g_line_speed`, `g_debug_err`, `g_debug_pid_out` | Fixed speed and diagnostics retained for CarCore and RaceController. |
| SquareLineTracker | `SquareLineTracker_Init`, `SquareLineTracker_Update` | Detect wide black corners, command a captured-speed 150 ms approach, and use timestamped yaw input to generate a PID pivot command with completion and timeout events. |
| SquareLineTracker | `SquareLineTracker_GetState`, `SquareLineTracker_GetTargetYaw`, `SquareLineTracker_GetYawError` | Read state and yaw-turn diagnostics without changing tracker behavior. |
| HeadingHold | `HeadingHold_Init`, `HeadingHold_Start`, `HeadingHold_Update`, `HeadingHold_Reset` | Obtain the latest attitude sample internally and generate fixed-speed yaw PID commands. |
| HeadingHold | `HeadingHold_GetCurrentYaw`, `HeadingHold_GetTargetYaw`, `HeadingHold_GetError` | Read heading-hold diagnostics without changing controller state. |
| OpenMV simple RX | `OpenMV_RxByte`, `OpenMV_ResetStartupStopEvent`, `OpenMV_StartupStopEventPending` | Feed one UART byte into the distance parser and expose the latched startup-stop event. |
| OpenMV simple RX | `openmv_distance`, `openmv_new_data` | Latest parsed distance and its new-data flag; independent of motor-speed control. |
| OpenMV protocol | `Pto_Init`, `Pto_Data_Receive`, `Pto_Loop` | Initialize, feed, and process the full OpenMV protocol. |
| PID | `PID_Init`, `PID_Update`, `PID_Reset` | Generic portable PID lifecycle. |
| Scheduler | `sched_init`, `sched_add_task`, `sched_run`, `sched_tick` | Cooperative periodic task scheduler. |
| LapSelector | `LapSelector_SelectByKey1` | Legacy blocking K1 lap selector; RaceController does not use it. |
| CarCore | `car_system_init`, `car_system_loop`, `car_system_get_target_laps` | Retained integrated application using ChassisDrive open-loop PWM with latched command-fault handling; not called by the active entry. |

## Device drivers

| Module | Public API | Purpose |
| --- | --- | --- |
| Buzzer | `Buzzer_Init`, `Buzzer_On`, `Buzzer_Off`, `Buzzer_Toggle`, `Buzzer_SetCompare`, `Buzzer_IsOn` | Initialize and control the PWM buzzer. |
| Buzzer | `PWM_Buzzer_Init`, `Buzzer_ON`, `Buzzer_OFF` | Compatibility aliases for the buzzer API. |
| Key | `Key_Init`, `Key_EnableIrq`, `Key_IsPressed`, `Key_ReadMask`, `Key_TakeEventMask` | Initialize keys and read levels or latched events. |
| GrayscaleSensor | `Grayscale_Sensor_Init`, `Grayscale_Sensor_Read_All`, `Grayscale_Sensor_Read_Single` | Initialize and read the eight-channel line sensor. |
| Bluetooth | `Bluetooth_Init`, `Bluetooth_Task`, `Bluetooth_SendBytes`, `Bluetooth_SetRxConsumer`, `Bluetooth_GetStats` | Nonblocking UART2 RX/TX queues with optional private-frame consumption before WHEELTEC command parsing. |
| L520Motor | `L520_Motor_Init`, `L520_Motor_EnablePair`, `L520_Motor_SetPairSignedPwm`, `L520_Motor_StopAll`, `L520_Motor_GetStatus` | Safe paired signed-PWM driver with shared-enable handling, clamp, status, and one-update reversal guard; legacy single-channel APIs remain available. |
| MotorBoard configuration | `Set_Motor` | Configure the existing motor-board type and mechanical parameters. |
| MotorBoard motion | `Motion_Car_Control` | Existing chassis velocity-to-four-wheel control. Use `(0,0,0)` to stop. |
| MotorBoard application actions | `Visual_Line_Track`, `Color_Trace`, `QRCode_Action`, `Human_Face_Track`, `AprilTag_Track`, `Licence_Track`, `Autonomous_Avoid`, `RoadSign_Rec`, `GazeDire_Track`, `Hand_Track`, `Target_Track`, `HumanBody_Track`, `OCRrec_Actions` | Existing high-level motor behaviors. |
| MotorBoard protocol | `send_motor_type`, `send_motor_deadzone`, `send_pulse_line`, `send_pulse_phase`, `send_wheel_diameter`, `send_motor_PID`, `send_upload_data` | Send configuration and telemetry-selection commands. |
| MotorBoard direct output | `Contrl_Speed`, `Contrl_Pwm` | Send raw four-wheel targets; RaceController does not call these directly. |
| MotorBoard RX | `Deal_Control_Rxtemp`, `Deal_data_real` | Assemble one feedback frame and parse it into exported values. |
| MotorBoard telemetry | `Encoder_Offset`, `Encoder_Now`, `g_Speed`, `g_recv_flag` | Latest decoded encoder and speed values plus the single-frame ready flag. |
| OLED | `OLED_Init`, `OLED_CLS`, `OLED_ON`, `OLED_OFF`, `OLED_Fill`, `OLED_SetPos`, `OLED_ShowStr`, `OLED_ShowCN`, `OLED_ShowBMP`, `WriteCmd`, `WriteData` | SSD1306 initialization, display control, and drawing. |
| OLED checked I/O | `OLED_InitChecked`, `OLED_ClearChecked`, `OLED_ShowStrChecked` | Error-reporting SSD1306 calls for real-time paths; callers can disable display traffic after an I2C failure. |
| Servo | `Servo_Init`, `Servo_SetAngle`, `Servo_GetAngle`, `Servo270_SetAngle`, `Servo270_GetAngle` | Initialize and control the 180-degree and 270-degree servos. |
| TM1650 | `TM1650_Init`, `IIC_Init`, `TM1650_Write`, `TM1650_SetDisplay`, `TM1650_SetNumber`, `TM1650_SetRawSegments`, `TM1650_IsInitialized` | Checked four-digit display API on the user-confirmed PA9/PA8 software bus; no automatic application integration. |
| MPU6050 wrapper | `MPU6050_Init`, `MPU6050_Write_Byte`, `MPU6050_Read_Byte`, `MPU6050_Write_Len`, `MPU6050_Read_Len` | Low-level MPU6050 access; application code should prefer Attitude. |
| YbImu raw access | `IMU_ReadBytes`, `IMU_WriteBytes`, `IMU_I2C_SendCommand` | Blocking register access for the external YbImu at address `0x23`; raw calls retain phase-specific bus errors. |
| YbImu measurements | `IMU_I2C_ReadAccelerometer`, `IMU_I2C_ReadGyroscope`, `IMU_I2C_ReadMagnetometer`, `IMU_I2C_ReadQuaternion`, `IMU_I2C_ReadEuler`, `IMU_I2C_ReadBarometer`, `IMU_I2C_ReadVersion`, `IMU_I2C_ReadAll` | Read module-produced measurements through six source-compatible transactions; no automatic polling or application integration. |
| YbImu calibration | `IMU_I2C_CalibrationImu`, `IMU_I2C_CalibrationMag`, `IMU_I2C_CalibrationTemp` | Source-compatible blocking calibration helpers; magnetometer calibration has no timeout. |

## MSPM0 port layer

| Module | Public API | Purpose |
| --- | --- | --- |
| Time | `bsp_port_time_init`, `bsp_port_time_ms`, `bsp_port_time_systick_irq_handler` | Configure and read the wrap-safe millisecond timebase. |
| Delay | `bsp_port_delay_us`, `bsp_port_delay_ms`, `delay_us`, `delay_ms` | Busy-wait delays. |
| Motor UART | `bsp_port_motor_uart_init`, `bsp_port_motor_uart_write`, `bsp_port_motor_uart_rx_feed`, `bsp_port_motor_uart_enable_irq` | Legacy motor-board UART/DMA backend; default-disabled stubs never touch UART/DMA hardware. |
| OpenMV UART | `bsp_port_openmv_uart_init`, `bsp_port_openmv_uart_rx_feed` | OpenMV UART setup and RX dispatch. |
| Debug USART | `USART_Init`, `USART_SendData` | Initialize SysConfig hardware/debug UART and send a byte. |
| Key port | `bsp_port_key_init`, `bsp_port_key_enable_irq`, `bsp_port_key_read`, `bsp_port_key_read_mask` | MSPM0 key GPIO adapter. |
| Buzzer port | `bsp_port_buzzer_init`, `bsp_port_buzzer_set_compare` | MSPM0 buzzer PWM adapter. |
| MPU6050 port | `bsp_port_mpu6050_init`, `bsp_port_mpu6050_write`, `bsp_port_mpu6050_read` | MSPM0 software-I2C adapter for the MPU6050. |
| YbImu port | `bsp_port_ybimu_write`, `bsp_port_ybimu_read`, `bsp_port_ybimu_delay_ms` | Independent open-drain software-I2C adapter sharing MPU6050 PA0/PA1 mappings while preserving YbImu phase error codes. |
| I2C/GPIO | `bsp_port_i2c_*`, `bsp_port_gpio_*` | Portable software-I2C and GPIO operations used by drivers. |
| Servo port | `bsp_port_servo_init`, `bsp_port_servo_set_pulse` | MSPM0 PWM adapter used by the servo driver. |
| TM1650 port | `bsp_port_tm1650_init`, `bsp_port_tm1650_write` | PA9/PA8 open-drain-by-direction software bus with ACK checks, stuck-bus recovery, and busy detection. |
| L520 motor port | `bsp_port_l520_motor_*` | TIMA1 CC0/CC1, four direction GPIOs, and shared PB18 enable adapter. |

## Interface notes

- RaceController owns race state, lap selection, MPU6050-only signed-yaw lap
  detection, display scheduling, and fault policy. It arms ChassisDrive only
  for RUNNING, disarms it in terminal states, and does not use encoder telemetry.
- Both track modes use `RaceLapTracker` for lap completion. Square mode uses
  grayscale `LineWalking()` on straights and timestamped MPU yaw for corner
  pivots; a latched lap is committed only after the pivot completes.
- `RaceLapTracker` and `RaceSelection` are portable state objects with no direct
  hardware access. Other application logic can reuse them without calling the
  RaceController state machine.
- The legacy MotorBoard receive implementation has one shared completed-frame
  buffer. Remaining legacy users that enable multiple feedback frame types must
  still account for possible single-buffer overwrite; RaceController and
  CarCore no longer initialize or consume this UART path.
- `*.syscfg`, `ti_msp_dl_config.h`, and `ti_msp_dl_config.c` remain generated,
  read-only configuration artifacts.
- The generated motor symbols retain their former `TB6612_*` names, but the
  handwritten runtime is the L520 stack. The physical power stage must be a
  12 V, 3.3 V-logic-compatible high-current driver; the symbol name is not a
  power-rating claim.
- `BSP_USE_LEGACY_MOTOR_UART=0` isolates the old external motor board. Its
  compatibility APIs remain available only for that separate UART device.
- `MPU6050Mahony` and the existing DMP `Attitude` module configure the same
  sensor and are mutually exclusive at runtime. The Mahony yaw is relative and
  is not a magnetic or absolute heading.
- YbImu and MPU6050 share the PA0/PA1 physical bus without a mutex. YbImu is
  manual-call only; callers must serialize complete transactions outside ISRs.
