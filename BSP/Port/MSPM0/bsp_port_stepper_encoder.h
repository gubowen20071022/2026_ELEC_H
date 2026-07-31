#ifndef BSP_PORT_STEPPER_ENCODER_H
#define BSP_PORT_STEPPER_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BSP_STEPPER_ENCODER_PWM_EVENT_NONE = 0,
    BSP_STEPPER_ENCODER_PWM_EVENT_RISING,
    BSP_STEPPER_ENCODER_PWM_EVENT_FALLING
} BspStepperEncoderPwmEvent;

bool bsp_port_stepper_encoder_init(uint16_t *initial_count);
uint16_t bsp_port_stepper_encoder_read_count(void);
int8_t bsp_port_stepper_encoder_read_direction_sign(void);
bool bsp_port_stepper_encoder_take_pwm_event(
    BspStepperEncoderPwmEvent *event, uint32_t *capture_count);
uint32_t bsp_port_stepper_encoder_read_pwm_high_capture(void);
void bsp_port_stepper_encoder_reload_pwm_counter(void);
uint32_t bsp_port_stepper_encoder_get_pwm_load(void);
bool bsp_port_stepper_encoder_take_z_irq(void);
uint32_t bsp_port_stepper_encoder_enter_critical(void);
void bsp_port_stepper_encoder_exit_critical(uint32_t key);

#endif /* BSP_PORT_STEPPER_ENCODER_H */
