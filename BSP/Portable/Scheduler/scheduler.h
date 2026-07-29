#ifndef __SCHEDULER_H
#define __SCHEDULER_H

#include <stdint.h>

/* ===== 任务状态 ===== */
typedef enum {
    TASK_READY,
    TASK_RUNNING,
    TASK_IDLE
} task_state_t;

/* ===== 任务描述符 ===== */
typedef struct {
    const char *name;
    void (*func)(void);
    uint16_t period_ms;
    uint16_t next_run_ms;
    task_state_t state;
    uint16_t last_duration_ms;
    uint16_t run_count;
} task_t;

/* 最大任务数 */
#define MAX_TASKS 10

/* ===== API ===== */

/* 初始化调度器：配置 SysTick 1ms 中断 */
void sched_init(void);

/* 注册任务，返回任务 ID（-1=失败） */
int sched_add_task(const char *name, void (*func)(void), uint16_t period_ms);

/* 主调度循环：检查所有任务，执行到时的 */
void sched_run(void);

/* 获取全局 tick（自 sched_init 以来的毫秒数） */
uint32_t sched_tick(void);

#endif
