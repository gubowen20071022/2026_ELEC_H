#ifndef BSP_PORT_YBIMU_H
#define BSP_PORT_YBIMU_H

#include <stdint.h>

int bsp_port_ybimu_write(uint8_t address, uint8_t reg,
                         uint8_t length, const uint8_t *data);
int bsp_port_ybimu_read(uint8_t address, uint8_t reg,
                        uint8_t length, uint8_t *data);
void bsp_port_ybimu_delay_ms(uint32_t delay_ms);

#endif
