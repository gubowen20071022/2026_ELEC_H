/**
 * @file bsp_port_buzzer.h
 * @brief MSPM0 PWM buzzer hardware adaptation layer.
 */

#ifndef BSP_PORT_BUZZER_H
#define BSP_PORT_BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "bsp_port_config.h"

void bsp_port_buzzer_init(void);
void bsp_port_buzzer_start(void);
void bsp_port_buzzer_stop(void);
void bsp_port_buzzer_set_compare(uint16_t compare);

#ifdef __cplusplus
}
#endif

#endif /* BSP_PORT_BUZZER_H */
