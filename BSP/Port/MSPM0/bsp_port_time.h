#ifndef BSP_PORT_TIME_H
#define BSP_PORT_TIME_H

#include <stdint.h>

void bsp_port_time_init(void);
uint32_t bsp_port_time_ms(void);
void bsp_port_time_systick_irq_handler(void);

#endif
