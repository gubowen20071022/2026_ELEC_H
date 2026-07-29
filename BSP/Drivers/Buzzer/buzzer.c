/**
 * @file buzzer.c
 * @brief PWM buzzer driver implementation.
 */

#include "buzzer.h"
#include "bsp_port_buzzer.h"
#include "bsp_port_config.h"

static bool g_buzzer_on = false;

void Buzzer_Init(void)
{
    bsp_port_buzzer_init();
    Buzzer_Off();
    bsp_port_buzzer_start();
}

void Buzzer_On(void)
{
    bsp_port_buzzer_set_compare(BSP_BUZZER_ON_COMPARE);
    g_buzzer_on = true;
}

void Buzzer_Off(void)
{
    bsp_port_buzzer_set_compare(BSP_BUZZER_OFF_COMPARE);
    g_buzzer_on = false;
}

void Buzzer_Toggle(void)
{
    if (g_buzzer_on) {
        Buzzer_Off();
    } else {
        Buzzer_On();
    }
}

void Buzzer_SetCompare(uint16_t compare)
{
    if (compare > BSP_BUZZER_PWM_PERIOD_COUNTS) {
        compare = BSP_BUZZER_PWM_PERIOD_COUNTS;
    }

    bsp_port_buzzer_set_compare(compare);
    g_buzzer_on = (compare != BSP_BUZZER_OFF_COMPARE);
}

bool Buzzer_IsOn(void)
{
    return g_buzzer_on;
}

void PWM_Buzzer_Init(void)
{
    Buzzer_Init();
}

void Buzzer_ON(void)
{
    Buzzer_On();
}

void Buzzer_OFF(void)
{
    Buzzer_Off();
}
