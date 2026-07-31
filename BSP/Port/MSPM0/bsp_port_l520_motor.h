#ifndef BSP_PORT_L520_MOTOR_H
#define BSP_PORT_L520_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

void bsp_port_l520_motor_init_safe(void);
void bsp_port_l520_motor_set_driver_enabled(bool enabled);
void bsp_port_l520_motor_set_direction(uint8_t motor_id, bool positive);
void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id);
void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id);
void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts);

#endif
