# BSP API 索引

## 主流程

- `RaceController_Init`
- `RaceController_Loop`
- `RaceController_GetState`
- `RaceController_GetElapsedMs`
- `RaceController_GetDistanceM`
- `RaceController_GetSpeedMps`

## ARC 循迹

- `ArcLineTracker_Init`
- `ArcLineTracker_IsStartFinishLine`
- `ArcLineTracker_Update`
- `LineWalking_Reset`
- `LineWalkingAtSpeed`

## 车辆运动

- `WheelEncoder_Init`
- `WheelEncoder_Reset`
- `WheelEncoder_GetCounts`
- `VehicleOdometry_Init`
- `VehicleOdometry_Update`
- `VehicleOdometry_GetSample`
- `RaceMotionProfile_Init`
- `RaceMotionProfile_TargetSpeed`
- `VehicleSpeedController_Init`
- `VehicleSpeedController_Update`
- `BallBalanceFeedforward_Init`
- `BallBalanceFeedforward_Task`
- `BallBalanceFeedforward_BeginMotion`
- `BallBalanceFeedforward_GetOutput`

## 底盘与电机

- `ChassisDrive_Init`
- `ChassisDrive_SetArmed`
- `ChassisDrive_SetMotion`
- `ChassisDrive_Stop`
- `ChassisDrive_Brake`
- `DifferentialDrive_*`
- `L520_Motor_*`

## 设计方案模块

- 灰度：`Grayscale_Sensor_*`
- 按键：`Key_Init`、`Key_IsPressed`
- OLED：`OLED_*`
- 姿态：`Attitude_*`
- 步进脉冲：`Stepper42_*`
- 步进编码器：`StepperEncoder_Init`、`StepperEncoder_Tick`、`StepperEncoder_GetCount`、
  `StepperEncoder_GetPwmAngleDeg`、`StepperEncoder_GetZCount`
- 步进闭环：`StepperClosedLoop_Init`、`StepperClosedLoop_Process`、
  `StepperClosedLoop_SetTargetAngle`、`StepperClosedLoop_GetSnapshot`
- 视觉 UART：`OpenMV_RxByte`
