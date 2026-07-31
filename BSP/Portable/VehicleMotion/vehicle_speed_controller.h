#ifndef VEHICLE_SPEED_CONTROLLER_H
#define VEHICLE_SPEED_CONTROLLER_H

#include <stdint.h>

#define VEHICLE_SPEED_COMMAND_MAX 800

typedef struct {
    float integral_error;
} VehicleSpeedController;

void VehicleSpeedController_Init(VehicleSpeedController *controller);
void VehicleSpeedController_Reset(VehicleSpeedController *controller);
int16_t VehicleSpeedController_Update(VehicleSpeedController *controller,
                                      float target_speed_mps,
                                      float measured_speed_mps,
                                      float dt_s);

#endif
