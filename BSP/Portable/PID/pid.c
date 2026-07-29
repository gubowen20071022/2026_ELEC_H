#include "pid.h"

/* 限幅函数：防止输出过大 */
static float clamp(float x, float min, float max)
{
    if (x > max) return max;
    if (x < min) return min;
    return x;
}

/* PID初始化
 * 设置kp ki kd，并清空内部状态
 */
void PID_Init(PID_t *pid, float kp, float ki, float kd)
{
    if (pid == 0) {
        return;
    }

    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;

    pid->integral = 0;       // 清积分
    pid->prev_error = 0;     // 清历史误差
    pid->has_prev_error = false;

    pid->out_min = -1000;    // 默认输出范围
    pid->out_max = 1000;
    pid->integral_min = -1000;
    pid->integral_max = 1000;
}

void PID_SetOutputLimits(PID_t *pid, float minimum, float maximum)
{
    if ((pid == 0) || (minimum > maximum)) {
        return;
    }
    pid->out_min = minimum;
    pid->out_max = maximum;
}

void PID_SetIntegralLimits(PID_t *pid, float minimum, float maximum)
{
    if ((pid == 0) || (minimum > maximum)) {
        return;
    }
    pid->integral_min = minimum;
    pid->integral_max = maximum;
    pid->integral = clamp(pid->integral, minimum, maximum);
}

/* PID复位
 * 用于重新开始控制时调用
 */
void PID_Reset(PID_t *pid)
{
    if (pid == 0) {
        return;
    }
    pid->integral = 0;
    pid->prev_error = 0;
    pid->has_prev_error = false;
}

/* PID计算核心
 * 输入误差 -> 输出控制量
 */
float PID_Update(PID_t *pid, float error)
{
    return PID_UpdateDt(pid, error, 1.0f);
}

float PID_UpdateDt(PID_t *pid, float error, float dt_seconds)
{
    float derivative = 0.0f;
    float output;

    if (pid == 0) {
        return 0.0f;
    }
    if (dt_seconds > 0.0f) {
        pid->integral = clamp(pid->integral + error * dt_seconds,
                              pid->integral_min, pid->integral_max);
        if (pid->has_prev_error) {
            derivative = (error - pid->prev_error) / dt_seconds;
        }
    }

    output = pid->kp * error +
             pid->ki * pid->integral +
             pid->kd * derivative;
    pid->prev_error = error;
    pid->has_prev_error = true;

    return clamp(output, pid->out_min, pid->out_max);
}
