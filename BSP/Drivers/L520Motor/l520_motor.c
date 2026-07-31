#include "l520_motor.h"

#include <stddef.h>

#include "../../Port/MSPM0/bsp_port_config.h"
#include "../../Port/MSPM0/bsp_port_l520_motor.h"

static bool g_enabled[L520_MOTOR_COUNT];
static int32_t g_applied_pwm[L520_MOTOR_COUNT];
static bool g_initialized;
static bool g_reversal_guard[L520_MOTOR_COUNT];

static bool valid_id(L520_MotorId id)
{
    return ((uint32_t)id < (uint32_t)L520_MOTOR_COUNT);
}

static int32_t clamp_command(int32_t command)
{
    int32_t limit = (int32_t)BSP_L520_PWM_RUN_LIMIT_COUNTS;

    if (command > limit) {
        return limit;
    }
    if (command < -limit) {
        return -limit;
    }
    return command;
}

static void update_shared_enable(void)
{
    bsp_port_l520_motor_set_driver_enabled(g_enabled[L520_MOTOR_A] ||
                                           g_enabled[L520_MOTOR_B]);
}

static bool changes_direction(int32_t applied, int32_t command)
{
    return (((applied > 0) && (command < 0)) ||
            ((applied < 0) && (command > 0)));
}

static void apply_command(L520_MotorId id, int32_t command)
{
    uint16_t magnitude;

    if (command == 0) {
        L520_Motor_Stop(id);
        return;
    }

    magnitude = (uint16_t)((command < 0) ? -command : command);
    bsp_port_l520_motor_set_direction((uint8_t)id, command > 0);
    bsp_port_l520_motor_set_pwm((uint8_t)id, magnitude);
    g_applied_pwm[id] = command;
    g_reversal_guard[id] = false;
}

void L520_Motor_Init(void)
{
    g_initialized = false;
    g_enabled[L520_MOTOR_A] = false;
    g_enabled[L520_MOTOR_B] = false;
    g_applied_pwm[L520_MOTOR_A] = 0;
    g_applied_pwm[L520_MOTOR_B] = 0;
    g_reversal_guard[L520_MOTOR_A] = false;
    g_reversal_guard[L520_MOTOR_B] = false;
    bsp_port_l520_motor_init_safe();
    g_initialized = true;
}

bool L520_Motor_Enable(L520_MotorId id, bool enable)
{
    if (!g_initialized || !valid_id(id)) {
        return false;
    }
    if (!enable) {
        L520_Motor_Stop(id);
    }
    g_enabled[id] = enable;
    update_shared_enable();
    return true;
}

bool L520_Motor_EnablePair(bool enable)
{
    if (!g_initialized) {
        return false;
    }

    L520_Motor_StopAll();
    g_enabled[L520_MOTOR_A] = enable;
    g_enabled[L520_MOTOR_B] = enable;
    update_shared_enable();
    return true;
}

int32_t L520_Motor_SetSignedPwm(L520_MotorId id, int32_t pwm_counts)
{
    int32_t command;
    if (!g_initialized || !valid_id(id) || !g_enabled[id]) {
        return 0;
    }

    command = clamp_command(pwm_counts);
    if (command == 0) {
        L520_Motor_Stop(id);
        return 0;
    }

    if (changes_direction(g_applied_pwm[id], command)) {
        L520_Motor_Stop(id);
        g_reversal_guard[id] = true;
        return 0;
    }

    apply_command(id, command);
    return command;
}

bool L520_Motor_SetPairSignedPwm(int32_t motor_a_pwm_counts,
                                 int32_t motor_b_pwm_counts)
{
    int32_t commands[L520_MOTOR_COUNT];

    if (!g_initialized || !g_enabled[L520_MOTOR_A] ||
        !g_enabled[L520_MOTOR_B]) {
        if (g_initialized) {
            (void)L520_Motor_EnablePair(false);
        }
        return false;
    }

    commands[L520_MOTOR_A] = clamp_command(motor_a_pwm_counts);
    commands[L520_MOTOR_B] = clamp_command(motor_b_pwm_counts);

    if (changes_direction(g_applied_pwm[L520_MOTOR_A],
                          commands[L520_MOTOR_A]) ||
        changes_direction(g_applied_pwm[L520_MOTOR_B],
                          commands[L520_MOTOR_B])) {
        L520_Motor_StopAll();
        g_reversal_guard[L520_MOTOR_A] = true;
        g_reversal_guard[L520_MOTOR_B] = true;
        return true;
    }

    apply_command(L520_MOTOR_A, commands[L520_MOTOR_A]);
    apply_command(L520_MOTOR_B, commands[L520_MOTOR_B]);
    return true;
}

void L520_Motor_Stop(L520_MotorId id)
{
    if (!g_initialized || !valid_id(id)) {
        return;
    }
    bsp_port_l520_motor_set_pwm((uint8_t)id, 0U);
    bsp_port_l520_motor_set_safe_stop((uint8_t)id);
    g_applied_pwm[id] = 0;
    g_reversal_guard[id] = false;
}

void L520_Motor_StopAll(void)
{
    L520_Motor_Stop(L520_MOTOR_A);
    L520_Motor_Stop(L520_MOTOR_B);
}

void L520_Motor_BrakeAll(void)
{
    if (!g_initialized) {
        return;
    }

    for (uint8_t id = 0U; id < (uint8_t)L520_MOTOR_COUNT; id++) {
        bsp_port_l520_motor_set_pwm(id, 0U);
        bsp_port_l520_motor_set_fast_brake(id);
        bsp_port_l520_motor_set_pwm(id, BSP_L520_PWM_PERIOD_COUNTS);
        g_applied_pwm[id] = 0;
        g_reversal_guard[id] = false;
    }
}

bool L520_Motor_IsEnabled(L520_MotorId id)
{
    return (g_initialized && valid_id(id)) ? g_enabled[id] : false;
}

int32_t L520_Motor_GetAppliedPwm(L520_MotorId id)
{
    return (g_initialized && valid_id(id)) ? g_applied_pwm[id] : 0;
}

bool L520_Motor_GetStatus(L520_MotorStatus *status)
{
    if (status == NULL) {
        return false;
    }

    status->initialized = g_initialized;
    status->driver_enabled = g_enabled[L520_MOTOR_A] ||
                             g_enabled[L520_MOTOR_B];
    status->channel_enabled[L520_MOTOR_A] = g_enabled[L520_MOTOR_A];
    status->channel_enabled[L520_MOTOR_B] = g_enabled[L520_MOTOR_B];
    status->reversal_guard_active =
        g_reversal_guard[L520_MOTOR_A] ||
        g_reversal_guard[L520_MOTOR_B];
    status->applied_pwm[L520_MOTOR_A] = g_applied_pwm[L520_MOTOR_A];
    status->applied_pwm[L520_MOTOR_B] = g_applied_pwm[L520_MOTOR_B];
    return true;
}
