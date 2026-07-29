#ifndef __PID_H__
#define __PID_H__

#include <stdbool.h>
#include <stdint.h>

/* PID控制器结构体
 * 用于封装比例/积分/微分及其状态量
 */
typedef struct
{
    float kp;              // 比例系数
    float ki;              // 积分系数
    float kd;              // 微分系数

    float integral;        // 积分累计值
    float prev_error;      // 上一次误差
    bool has_prev_error;   // 是否已有可用于微分的历史误差

    float out_min;         // 输出下限
    float out_max;         // 输出上限
    float integral_min;    // 积分累计下限
    float integral_max;    // 积分累计上限
} PID_t;

/* 初始化PID参数 */
void PID_Init(PID_t *pid, float kp, float ki, float kd);

/* PID计算函数 */
float PID_Update(PID_t *pid, float error);

/* 按实际控制周期计算PID，dt单位为秒 */
float PID_UpdateDt(PID_t *pid, float error, float dt_seconds);

/* 设置输出和积分累计限幅 */
void PID_SetOutputLimits(PID_t *pid, float minimum, float maximum);
void PID_SetIntegralLimits(PID_t *pid, float minimum, float maximum);

/* 清空PID状态 */
void PID_Reset(PID_t *pid);

#endif
