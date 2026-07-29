/**
 * @file buzzer.h
 * @brief PWM buzzer driver interface.
 */

#ifndef BUZZER_H
#define BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

void Buzzer_Init(void);
void Buzzer_On(void);
void Buzzer_Off(void);
void Buzzer_Toggle(void);
void Buzzer_SetCompare(uint16_t compare);
bool Buzzer_IsOn(void);

/* Compatibility names from the extracted source project. */
void PWM_Buzzer_Init(void);
void Buzzer_ON(void);
void Buzzer_OFF(void);

#ifdef __cplusplus
}
#endif

#endif /* BUZZER_H */
