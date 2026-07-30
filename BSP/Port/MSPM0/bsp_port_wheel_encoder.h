#ifndef BSP_PORT_WHEEL_ENCODER_H
#define BSP_PORT_WHEEL_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

bool bsp_port_wheel_encoder_init(void);
void bsp_port_wheel_encoder_read_levels(uint8_t *left_ab, uint8_t *right_ab);
uint8_t bsp_port_wheel_encoder_take_irq_sources(void);
uint32_t bsp_port_wheel_encoder_enter_critical(void);
void bsp_port_wheel_encoder_exit_critical(uint32_t key);

#endif
