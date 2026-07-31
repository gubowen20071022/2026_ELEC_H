#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Drivers/Key/key.h"
#include "BSP/Drivers/Stepper42/stepper42.h"
#include "BSP/Drivers/StepperEncoder/stepper_encoder.h"
#include "BSP/Portable/RaceController/race_controller.h"
#include "BSP/Portable/StepperClosedLoop/stepper_closed_loop.h"
#include "BSP/Portable/VehicleMotion/ball_balance_feedforward.h"

static uint32_t g_now_ms;
static bool g_k1_pressed;
static bool g_driver_enabled;
static bool g_direction[2];
static uint16_t g_pwm[2];
static uint16_t g_sensor_values[8];

void bsp_port_time_init(void) {}
uint32_t bsp_port_time_ms(void) { return g_now_ms; }
void USART_Init(void) {}
void bsp_port_openmv_uart_init(void) {}
void Grayscale_Sensor_Init(void) {}
void Grayscale_Sensor_Read_All(uint16_t *values)
{
    memcpy(values, g_sensor_values, sizeof(g_sensor_values));
}
void Key_Init(void) {}
bool Key_IsPressed(KeyId_t key)
{
    return (key == KEY_ID_K1) && g_k1_pressed;
}
bool WheelEncoder_Init(void) { return true; }
void WheelEncoder_Reset(void) {}
void WheelEncoder_GetCounts(int32_t *left_count, int32_t *right_count)
{
    *left_count = 0;
    *right_count = 0;
}
bool bsp_port_encoder_sample_timer_init(void) { return true; }
void bsp_port_encoder_sample_timer_reset(void) {}
uint32_t bsp_port_encoder_sample_timer_take_ticks(void) { return 0U; }
Stepper42Status Stepper42_Init(void) { return STEPPER42_STATUS_OK; }
bool StepperEncoder_Init(void) { return true; }
void StepperEncoder_Tick(uint32_t elapsed_ms) { (void)elapsed_ms; }
bool StepperClosedLoop_Init(void) { return true; }
void StepperClosedLoop_Process(void) {}
int Attitude_Init(void) { return 0; }
void Attitude_Task(void) {}
void BallBalanceFeedforward_Init(uint32_t now_ms, bool sensor_available)
{
    (void)now_ms;
    (void)sensor_available;
}
void BallBalanceFeedforward_Task(uint32_t now_ms, bool car_stationary)
{
    (void)now_ms;
    (void)car_stationary;
}
void BallBalanceFeedforward_BeginMotion(void) {}
bool BallBalanceFeedforward_GetOutput(
    BallBalanceFeedforwardOutput *output)
{
    memset(output, 0, sizeof(*output));
    return true;
}
void RaceControllerUI_Init(void) {}
void RaceControllerUI_Task(uint32_t now_ms) { (void)now_ms; }
void RaceControllerUI_SetBalanceTelemetry(
    const BallBalanceFeedforwardOutput *balance)
{
    (void)balance;
}
void RaceControllerUI_ShowTelemetry(const char *status,
                                    uint32_t elapsed_ms,
                                    float distance_m,
                                    float speed_mps)
{
    (void)status;
    (void)elapsed_ms;
    (void)distance_m;
    (void)speed_mps;
}

void bsp_port_l520_motor_init_safe(void)
{
    g_driver_enabled = false;
    g_pwm[0] = 0U;
    g_pwm[1] = 0U;
}
void bsp_port_l520_motor_set_driver_enabled(bool enabled)
{
    g_driver_enabled = enabled;
}
void bsp_port_l520_motor_set_direction(uint8_t motor_id, bool positive)
{
    g_direction[motor_id] = positive;
}
void bsp_port_l520_motor_set_safe_stop(uint8_t motor_id)
{
    (void)motor_id;
}
void bsp_port_l520_motor_set_fast_brake(uint8_t motor_id)
{
    (void)motor_id;
}
void bsp_port_l520_motor_set_pwm(uint8_t motor_id, uint16_t compare_counts)
{
    g_pwm[motor_id] = compare_counts;
}

static void set_black_mask(uint8_t black_mask)
{
    for (uint8_t index = 0U; index < 8U; index++) {
        g_sensor_values[index] =
            ((black_mask & (uint8_t)(1U << index)) != 0U) ? 0U : 1U;
    }
}

static bool mask_produces_motor_output(uint8_t black_mask)
{
    g_now_ms = 0U;
    g_k1_pressed = false;
    g_driver_enabled = false;
    g_pwm[0] = 0U;
    g_pwm[1] = 0U;
    set_black_mask(black_mask);
    RaceController_Init();

    g_now_ms = 1U;
    RaceController_Loop();
    g_k1_pressed = true;
    g_now_ms = 10U;
    RaceController_Loop();
    g_now_ms = 510U;
    RaceController_Loop();
    g_now_ms = 520U;
    RaceController_Loop();

    return (RaceController_GetState() == RACE_STATE_RUNNING) &&
           g_driver_enabled && (g_pwm[0] > 0U) && (g_pwm[1] > 0U);
}

int main(void)
{
    static const uint8_t start_masks[] = {
        0x0FU, 0x1EU, 0x3CU, 0x78U, 0xF0U,
        0x1FU, 0x3EU, 0x7CU, 0xF8U
    };

    for (uint8_t index = 0U;
         index < (uint8_t)(sizeof(start_masks) / sizeof(start_masks[0]));
         index++) {
        if (!mask_produces_motor_output(start_masks[index])) {
            fprintf(stderr, "no motor output for start mask 0x%02X\n",
                    start_masks[index]);
            return 1;
        }
    }

    puts("race_motor_output_test: PASS");
    return 0;
}
