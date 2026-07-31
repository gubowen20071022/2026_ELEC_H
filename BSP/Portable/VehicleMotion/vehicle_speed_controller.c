#include "vehicle_speed_controller.h"

#include <stddef.h>

#define VEHICLE_NO_LOAD_WHEEL_SPEED_MPS 1.25925504f
#define VEHICLE_SPEED_KP              260.0f
#define VEHICLE_SPEED_KI               80.0f
#define VEHICLE_SPEED_INTEGRAL_LIMIT    1.0f
#define VEHICLE_SPEED_START_COMMAND   300
#define VEHICLE_SPEED_RUN_COMMAND_MIN 200
#define VEHICLE_MOVING_SPEED_MPS        0.05f

static float clamp_float(float value, float minimum, float maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

void VehicleSpeedController_Init(VehicleSpeedController *controller)
{
    VehicleSpeedController_Reset(controller);
}

void VehicleSpeedController_Reset(VehicleSpeedController *controller)
{
    if (controller != NULL) {
        controller->integral_error = 0.0f;
    }
}

int16_t VehicleSpeedController_Update(VehicleSpeedController *controller,
                                      float target_speed_mps,
                                      float measured_speed_mps,
                                      float dt_s)
{
    float error;
    float command;

    if ((controller == NULL) || (target_speed_mps <= 0.0f) ||
        (dt_s <= 0.0f)) {
        VehicleSpeedController_Reset(controller);
        return 0;
    }

    error = target_speed_mps - measured_speed_mps;
    controller->integral_error += error * dt_s;
    controller->integral_error =
        clamp_float(controller->integral_error,
                    -VEHICLE_SPEED_INTEGRAL_LIMIT,
                    VEHICLE_SPEED_INTEGRAL_LIMIT);

    command =
              (target_speed_mps / VEHICLE_NO_LOAD_WHEEL_SPEED_MPS) * 1000.0f +
              VEHICLE_SPEED_KP * error +
              VEHICLE_SPEED_KI * controller->integral_error;
    command = clamp_float(command, 0.0f, (float)VEHICLE_SPEED_COMMAND_MAX);
    if ((measured_speed_mps < VEHICLE_MOVING_SPEED_MPS) &&
        (command < (float)VEHICLE_SPEED_START_COMMAND)) {
        command = (float)VEHICLE_SPEED_START_COMMAND;
    } else if (command < (float)VEHICLE_SPEED_RUN_COMMAND_MIN) {
        command = (float)VEHICLE_SPEED_RUN_COMMAND_MIN;
    }

    return (int16_t)(command + 0.5f);
}
