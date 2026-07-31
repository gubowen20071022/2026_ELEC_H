#ifndef BSP_PORT_ENCODER_SAMPLE_TIMER_H
#define BSP_PORT_ENCODER_SAMPLE_TIMER_H

#include <stdbool.h>
#include <stdint.h>

bool bsp_port_encoder_sample_timer_init(void);
void bsp_port_encoder_sample_timer_reset(void);
uint32_t bsp_port_encoder_sample_timer_take_ticks(void);
void bsp_port_encoder_sample_timer_irq_handler(void);

#endif
