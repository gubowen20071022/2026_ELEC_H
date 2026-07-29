#include "open_loop_line_tracker.h"

#include <stddef.h>

#include "open_loop_line_tracker_config.h"

#if (OPEN_LOOP_LINE_SENSOR_0_IS_LEFT != 0) && \
    (OPEN_LOOP_LINE_SENSOR_0_IS_LEFT != 1)
#error "OPEN_LOOP_LINE_SENSOR_0_IS_LEFT must be 0 or 1."
#endif

static int8_t g_last_line_error;
static int8_t g_previous_pid_error;
static uint16_t g_lost_updates;

static int16_t clamp_forward_command(int32_t command_permille)
{
    if (command_permille < OPEN_LOOP_LINE_MIN_FORWARD_PERMILLE) {
        return OPEN_LOOP_LINE_MIN_FORWARD_PERMILLE;
    }
    if (command_permille > OPEN_LOOP_LINE_MAX_FORWARD_PERMILLE) {
        return OPEN_LOOP_LINE_MAX_FORWARD_PERMILLE;
    }
    return (int16_t)command_permille;
}

static void clear_output(OpenLoopLineOutput *output)
{
    output->left_command_permille = 0;
    output->right_command_permille = 0;
    output->line_error = g_last_line_error;
    output->black_count = 0U;
    output->sensor_mask = 0U;
    output->state = OPEN_LOOP_LINE_STOPPED;
}

static void update_lost_line(OpenLoopLineOutput *output)
{
    if ((g_last_line_error == 0) ||
        (g_lost_updates >= OPEN_LOOP_LINE_LOST_SEARCH_UPDATES)) {
        output->left_command_permille = 0;
        output->right_command_permille = 0;
        output->state = OPEN_LOOP_LINE_STOPPED;
        return;
    }

    g_lost_updates++;
    if (g_last_line_error < 0) {
        output->left_command_permille = OPEN_LOOP_LINE_LOST_INNER_PERMILLE;
        output->right_command_permille = OPEN_LOOP_LINE_LOST_OUTER_PERMILLE;
    } else {
        output->left_command_permille = OPEN_LOOP_LINE_LOST_OUTER_PERMILLE;
        output->right_command_permille = OPEN_LOOP_LINE_LOST_INNER_PERMILLE;
    }
    output->state = OPEN_LOOP_LINE_SEARCHING;
}

void OpenLoopLineTracker_Init(void)
{
    g_last_line_error = 0;
    g_previous_pid_error = 0;
    g_lost_updates = 0U;
}

void OpenLoopLineTracker_Update(
    const uint16_t sensors[OPEN_LOOP_LINE_SENSOR_COUNT],
    OpenLoopLineOutput *output)
{
    static const int8_t weights[OPEN_LOOP_LINE_SENSOR_COUNT] = {
        -10, -8, -5, -1, 1, 5, 8, 10
    };
    int16_t weighted_sum = 0;
    int32_t correction;
    uint8_t index;

    if (output == NULL) {
        return;
    }
    clear_output(output);
    if (sensors == NULL) {
        return;
    }

    for (index = 0U; index < OPEN_LOOP_LINE_SENSOR_COUNT; index++) {
        if (sensors[index] != 0U) {
            uint8_t weight_index = OPEN_LOOP_LINE_SENSOR_0_IS_LEFT ?
                                   index :
                                   (uint8_t)(OPEN_LOOP_LINE_SENSOR_COUNT -
                                             1U - index);

            weighted_sum += weights[weight_index];
            output->black_count++;
            output->sensor_mask |= (uint8_t)(1U << index);
        }
    }

    if (output->black_count == 0U) {
        update_lost_line(output);
        return;
    }

    g_lost_updates = 0U;
    if (output->black_count == OPEN_LOOP_LINE_SENSOR_COUNT) {
        g_last_line_error = 0;
        g_previous_pid_error = 0;
        output->line_error = 0;
        output->left_command_permille =
            OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE;
        output->right_command_permille =
            OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE;
        output->state = OPEN_LOOP_LINE_INTERSECTION;
        return;
    }

    g_last_line_error = (int8_t)(weighted_sum / output->black_count);
    output->line_error = g_last_line_error;
    correction = (int32_t)g_last_line_error * OPEN_LOOP_LINE_KP_PERMILLE +
                 ((int32_t)g_last_line_error - g_previous_pid_error) *
                 OPEN_LOOP_LINE_KD_PERMILLE;
    g_previous_pid_error = g_last_line_error;
    output->left_command_permille = clamp_forward_command(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE + correction);
    output->right_command_permille = clamp_forward_command(
        OPEN_LOOP_LINE_BASE_COMMAND_PERMILLE - correction);
    output->state = OPEN_LOOP_LINE_TRACKING;
}
