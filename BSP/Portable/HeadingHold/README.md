# HeadingHold 定航向直行

HeadingHold 使用 MPU6050 DMP 的 yaw 数据生成固定前进速度和转向修正量。模块内部
调用 `Attitude_GetLatest()` 获取最新姿态样本，RaceController 只负责执行输出命令。

## 数据流

```text
Attitude_Task() -> DMP FIFO -> AttitudeSample
HeadingHold_Update() -> Attitude_GetLatest() -> PID
HeadingHoldCommand -> Motion_Car_Control(forward, 0, turn)
```

`Attitude_Task()` 仍由系统主循环调用。HeadingHold 会检查姿态时间戳，重复样本不会
再次计算 PID，超过配置的新鲜度限制则返回 MPU 故障并输出停车命令。

## 参数

所有定航向参数都在 `heading_hold_config.h`：

- `HEADING_HOLD_TARGET_OFFSET_DEG`：相对进入模式时车头方向的目标偏移角。
- `HEADING_HOLD_FORWARD_SPEED`：固定前进速度。
- `HEADING_HOLD_KP/KI/KD`：航向 PID 参数。
- `HEADING_HOLD_DEADBAND_DEG`：小误差死区。
- `HEADING_HOLD_TURN_LIMIT`：转向命令限幅。
- `HEADING_HOLD_CONTROL_PERIOD_MS`：控制周期。
- `HEADING_HOLD_OUTPUT_SIGN`：底盘转向方向系数。
- `HEADING_HOLD_MPU_STALE_MS`：姿态数据超时门限。

目标航向按下式计算，并统一包装到 `[-180, 180]`：

```text
target_yaw = wrap(start_yaw + target_offset)
error      = wrap(current_yaw - target_yaw)
```

实车首次调试应先使用 `0` 度偏移和低速。如果偏航修正方向相反，只修改
`HEADING_HOLD_OUTPUT_SIGN`，再依次调节 `Kp`、`Kd` 和 `Ki`。
