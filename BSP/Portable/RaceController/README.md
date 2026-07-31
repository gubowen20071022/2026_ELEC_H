# RaceController

单一 ARC 非阻塞状态机：

`WAIT_START -> START_DELAY -> RUNNING -> BRAKING -> FINISHED`

电机或编码器初始化失败以及运动命令失败会进入 `FAULT`；步进电机或 MPU6050
初始化失败只输出警告，不再锁死小车的 ARC 任务。上电等待期间计时保持 0，
检测到 K1 按下后立即开始计时。500 ms 延时、10 ms
循迹/速度控制、100 ms 遥测更新和 250 ms 短刹保持均由 1 ms
时间基准驱动，不在主循环中使用阻塞延时。

`empty.c` 只负责 SysConfig 初始化和调用 `RaceController`。

主循环还负责调度 `BallBalanceFeedforward`：在 `WAIT_START` 和
`START_DELAY` 内校准 MPU6050 纵向零偏，进入 `RUNNING` 时冻结零偏并计算
25 cm 杆右端应升降的前馈目标。OLED 显示加速度和假设步进目标，但当前不会向
步进电机发出运动命令，也不会改变 ARC 循迹或车速。
