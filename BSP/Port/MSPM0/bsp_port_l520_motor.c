#include "bsp_port_l520_motor.h"

#include "bsp_port_config.h"

#if BSP_USE_L520_MOTOR

#if !defined(TB6612_PWM_INST) || !defined(GPIO_TB6612_PWM_C0_IDX) || \
    !defined(GPIO_TB6612_PWM_C1_IDX) || !defined(TB6612_DIR_PORT) || \
    !defined(TB6612_DIR_AIN1_PIN) || !defined(TB6612_DIR_AIN2_PIN) || \
    !defined(TB6612_DIR_BIN1_PIN) || !defined(TB6612_DIR_BIN2_PIN)
#error "BSP_USE_L520_MOTOR requires the generated dual-PWM and direction resources."
#endif

static uint32_t direction_pin_1(uint8_t motor_id)
{
    return (motor_id == 0U) ? BSP_L520_AIN1_PIN : BSP_L520_BIN1_PIN;
}

static uint32_t direction_pin_2(uint8_t motor_id)
{
    return (motor_id == 0U) ? BSP_L520_AIN2_PIN : BSP_L520_BIN2_PIN;
}

void bsp_port_l520_motor_init_safe(void)
{
#if BSP_L520_HAS_ENABLE_PIN
    DL_GPIO_initDigitalOutput(BSP_L520_ENABLE_IOMUX);
    DL_GPIO_clearPins(BSP_L520_ENABLE_PORT, BSP_L520_ENABLE_PIN);
    DL_GPIO_enableOutput(BSP_L520_ENABLE_PORT, BSP_L520_ENABLE_PIN);
#endif
    bsp_port_l520_motor_set_driver_enabled(false);
    bsp_port_l520_motor_set_pwm(0U, 0U);
    bsp_port_l520_motor_set_pwm(1U, 0U);
    bsp_port_l520_motor_set_safe_stop(0U);
    bsp_port_l520_motor_set_safe_stop(1U);
    DL_TimerA_startCounter(BSP_L520_PWM_TIMER_INST);
}

void bsp_port_l520_motor_set_driver_enabled(bool enabled)
{
#if BSP_L520_HAS_ENABLE_PIN
    if (enabled) {
        DL_GPIO_setPins(BSP_L520_ENABLE_PORT, BSP_L520_ENABLE_PIN);
    } else {
        DL_GPIO_clearPins(BSP_L520_ENABLE_PORT, BSP_L520_ENABLE_PIN);
    }
#else
    (void)enabled;
#endif
}

void bsp_port_l520_motor_set_direction(uint8_t motor_id, bool positive)
{
    uint32_t pin_1 = direction_pin_1(motor_id);
    uint32_t pin_2 = direction_pin_2(motor_id);

    if (positive) {
        DL_GPIO_clearPins(BSP_L520_DIRECTION_PORT, pin_1);
        DL_GPIO_setPins(BSP_L520_DIRECTION_PORT, pin_2);
    } else {
        DL_GPIO_setPins(BSP_L520_DIRECTION_PORT, pin_1);
        DL_GPIO_clearPins(BSP_L520_DIRECTION_PORT, pin_2);
    }
}

void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id)
{
    DL_GPIO_clearPins(BSP_L520_DIRECTION_PORT,
                      direction_pin_1(motor_id) | direction_pin_2(motor_id));
}

void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id)
{
    DL_GPIO_setPins(BSP_L520_DIRECTION_PORT,
                    direction_pin_1(motor_id) | direction_pin_2(motor_id));
}

void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    uint32_t channel = (motor_id == 0U) ? BSP_L520_PWM_CHANNEL_A
                                        : BSP_L520_PWM_CHANNEL_B;

    if (compare_counts > BSP_L520_PWM_PERIOD_COUNTS) {
        compare_counts = BSP_L520_PWM_PERIOD_COUNTS;
    }
    DL_TimerA_setCaptureCompareValue(BSP_L520_PWM_TIMER_INST,
                                     compare_counts, channel);
}

#else

void bsp_port_l520_motor_init_safe(void) {}
void bsp_port_l520_motor_set_driver_enabled(bool enabled) { (void)enabled; }
void bsp_port_l520_motor_set_direction(uint8_t motor_id, bool positive)
{
    (void)motor_id;
    (void)positive;
}
void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id) { (void)motor_id; }
void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id) { (void)motor_id; }
void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    (void)motor_id;
    (void)compare_counts;
}

#endif
