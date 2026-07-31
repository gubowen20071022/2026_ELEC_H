#ifndef BSP_PORT_KEY_H
#define BSP_PORT_KEY_H

#include <stdbool.h>

void bsp_port_key_init(void);
bool bsp_port_key_is_pressed(unsigned int key_index);

#endif
