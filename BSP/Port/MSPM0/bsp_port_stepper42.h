#ifndef BSP_PORT_STEPPER42_H
#define BSP_PORT_STEPPER42_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BSP_STEPPER42_PORT_STATUS_OK = 0,
    BSP_STEPPER42_PORT_STATUS_NOT_CONFIGURED,
    BSP_STEPPER42_PORT_STATUS_ERROR
} BspStepper42PortStatus;

BspStepper42PortStatus bsp_port_stepper42_init_safe(void);
BspStepper42PortStatus bsp_port_stepper42_set_enabled(bool enabled);
BspStepper42PortStatus bsp_port_stepper42_set_direction(bool reverse);
BspStepper42PortStatus bsp_port_stepper42_start_pulses(uint32_t period_us);
BspStepper42PortStatus bsp_port_stepper42_update_period(uint32_t period_us);
BspStepper42PortStatus bsp_port_stepper42_stop_pulses(void);
bool bsp_port_stepper42_take_pulse_irq(void);
void bsp_port_stepper42_delay_us(uint32_t delay_us);

#endif /* BSP_PORT_STEPPER42_H */
