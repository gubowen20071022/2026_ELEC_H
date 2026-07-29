#include "bsp_port_delay.h"
#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_delay.c
 * @brief MSPM0 延时接口实现（SysTick）
 *
 * 基于SysTick定时器的精确延时实现。
 * 32MHz系统时钟，1us = 32个时钟周期。
 */

/**
 * @brief 微秒延时（精确实现）
 * @param us 延时时间（微秒）
 *
 * 原理：通过监测SysTick->VAL寄存器的变化来计算经过的时间。
 * 支持任意微秒精度延时，不需要中断。
 */
void bsp_port_delay_us(uint32_t us)
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 38;

    // 计算需要的时钟数 = 延迟微秒数 * 每微秒的时钟数 (32MHz)
    // Calculate the number of clocks required = delay microseconds * number of clocks per microsecond
    ticks = us * (32000000 / 1000000);

    // 获取当前的SysTick值
    // Get the current SysTick value
    told = SysTick->VAL;

    while (1)
    {
        // 重复刷新获取当前的SysTick值
        // Repeatedly refresh to get the current SysTick value
        tnow = SysTick->VAL;

        if (tnow != told)
        {
            if (tnow < told)
                tcnt += told - tnow;
            else
                tcnt += SysTick->LOAD - tnow + told;

            told = tnow;

            // 如果达到了需要的时钟数，就退出循环
            // If the required number of clocks is reached, exit the loop
            if (tcnt >= ticks)
                break;
        }
    }
}

/**
 * @brief 毫秒延时
 * @param ms 延时时间（毫秒）
 *
 * 通过调用微秒延时函数实现。
 */
void bsp_port_delay_ms(uint32_t ms)
{
    bsp_port_delay_us(ms * 1000);
}
