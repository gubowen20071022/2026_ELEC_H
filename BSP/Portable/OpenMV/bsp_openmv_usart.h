#ifndef BSP_OPENMV_USART_H
#define BSP_OPENMV_USART_H

#include <stdbool.h>
#include <stdint.h>

extern volatile int openmv_distance;
extern volatile uint8_t openmv_new_data;

void OpenMV_RxByte(uint8_t byte);

#endif
