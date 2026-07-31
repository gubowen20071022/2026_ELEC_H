#include <assert.h>
#include <stdio.h>

#include "../BSP/Portable/VehicleMotion/vehicle_speed_controller.h"

int main(void)
{
    VehicleSpeedController controller;
    int16_t command;

    VehicleSpeedController_Init(&controller);
    command = VehicleSpeedController_Update(&controller, 0.001f, 0.0f, 0.01f);
    if (command < 300) {
        fprintf(stderr, "startup command too small: %d\n", command);
        return 1;
    }

    VehicleSpeedController_Reset(&controller);
    command = VehicleSpeedController_Update(&controller, 0.001f, 0.20f, 0.05f);
    if (command != 200) {
        fprintf(stderr,
                "moving low-speed command did not use stable run floor: %d\n",
                command);
        return 1;
    }

    VehicleSpeedController_Reset(&controller);
    command = VehicleSpeedController_Update(&controller, 0.50f, 0.50f, 0.02f);
    if ((command < 390) || (command > 405)) {
        fprintf(stderr,
                "370 rpm feedforward command is incorrect: %d\n",
                command);
        return 1;
    }

    command = VehicleSpeedController_Update(&controller, 0.68f, 0.0f, 0.02f);
    assert(command > 650);
    assert(command <= VEHICLE_SPEED_COMMAND_MAX);

    for (unsigned int i = 0U; i < 200U; i++) {
        command =
            VehicleSpeedController_Update(&controller, 2.0f, 0.0f, 0.02f);
    }
    assert(command == VEHICLE_SPEED_COMMAND_MAX);

    VehicleSpeedController_Reset(&controller);
    command = VehicleSpeedController_Update(&controller, 0.0f, 0.3f, 0.02f);
    assert(command == 0);

    puts("vehicle_speed_controller_test: PASS");
    return 0;
}
