#ifndef BSP_PORT_KEY_H
#define BSP_PORT_KEY_H

#include <stdbool.h>
#include <stdint.h>

void bsp_port_key_init(void);
void bsp_port_key_enable_irq(void);
void bsp_port_key_group1_irq_handler(uint32_t group_iidx);
bool bsp_port_key_is_pressed(uint8_t key_index);
uint8_t bsp_port_key_read_mask(void);
uint8_t bsp_port_key_take_event_mask(void);

#endif // BSP_PORT_KEY_H
