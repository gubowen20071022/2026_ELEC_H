#ifndef APP_IRTRACKING_H
#define APP_IRTRACKING_H

#include <stdbool.h>
#include <stdint.h>

extern int g_debug_err;
extern int g_debug_pid_out;

void LineWalking_Reset(void);
bool LineWalkingAtSpeed(const uint16_t sensor_data[8],
                        int16_t forward_command);

#endif
