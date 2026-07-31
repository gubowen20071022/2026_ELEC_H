#include "app_irtracking.h"

#include "../ChassisDrive/chassis_drive.h"

#define IRTRACK_TURN_KP 150
#define IRTRACK_TURN_KI   0
#define IRTRACK_TURN_KD  10

int g_debug_err;
int g_debug_pid_out;

static int8_t g_pid_error_last;
static float g_pid_integral;
static int8_t g_line_last_error;

static float PID_IR_Calc(int8_t actual_value)
{
    float turn;
    int8_t error = actual_value;

    g_pid_integral += error;
    turn = error * IRTRACK_TURN_KP +
           g_pid_integral * IRTRACK_TURN_KI +
           (error - g_pid_error_last) * IRTRACK_TURN_KD;
    g_pid_error_last = error;
    return turn;
}

void LineWalking_Reset(void)
{
    g_pid_error_last = 0;
    g_pid_integral = 0.0f;
    g_line_last_error = 0;
    g_debug_err = 0;
    g_debug_pid_out = 0;
}

bool LineWalkingAtSpeed(const uint16_t sensor_data[8],
                        int16_t forward_command)
{
    static const int8_t weight[8] = {
        -10, -8, -5, -1, 1, 5, 8, 10
    };
    int16_t weighted_sum = 0;
    uint8_t black_count = 0U;

    if (sensor_data == 0) {
        return false;
    }

    for (uint8_t index = 0U; index < 8U; index++) {
        if (sensor_data[index] == 0) {
            weighted_sum += weight[index];
            black_count++;
        }
    }

    if (black_count == 0U) {
        if (g_line_last_error > 0) {
            g_line_last_error = 10;
        } else if (g_line_last_error < 0) {
            g_line_last_error = -10;
        } else {
            g_line_last_error = 0;
        }
    } else if (black_count == 8U) {
        g_line_last_error = 0;
    } else {
        g_line_last_error =
            (int8_t)(weighted_sum / (int16_t)black_count);
    }

    g_debug_pid_out = (int)PID_IR_Calc(g_line_last_error);
    g_debug_err = g_line_last_error;

    return ChassisDrive_SetMotion(forward_command,
                                  (int16_t)g_debug_pid_out);
}
