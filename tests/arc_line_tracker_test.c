#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "BSP/Portable/LineTracker/arc_line_tracker.h"

static void sensors_from_black_mask(
    uint8_t black_mask, uint16_t sensors[ARC_LINE_SENSOR_COUNT])
{
    uint8_t index;

    for (index = 0U; index < ARC_LINE_SENSOR_COUNT; index++) {
        sensors[index] =
            ((black_mask & (uint8_t)(1U << index)) != 0U) ? 0U : 1U;
    }
}

static void test_only_the_nine_start_finish_patterns_match(void)
{
    static const uint8_t expected_masks[] = {
        0x0FU, 0x1EU, 0x3CU, 0x78U, 0xF0U,
        0x1FU, 0x3EU, 0x7CU, 0xF8U
    };
    static const uint8_t rejected_masks[] = {
        0x00U, 0x18U, 0x2DU, 0x3FU, 0x7EU, 0xFFU
    };
    uint16_t sensors[ARC_LINE_SENSOR_COUNT];
    size_t index;

    for (index = 0U;
         index < (sizeof(expected_masks) / sizeof(expected_masks[0]));
         index++) {
        sensors_from_black_mask(expected_masks[index], sensors);
        if (!ArcLineTracker_IsStartFinishLine(sensors)) {
            fprintf(stderr,
                    "logical 0 start/finish mask rejected: 0x%02X\n",
                    expected_masks[index]);
            exit(1);
        }
    }

    for (index = 0U;
         index < (sizeof(rejected_masks) / sizeof(rejected_masks[0]));
         index++) {
        sensors_from_black_mask(rejected_masks[index], sensors);
        assert(!ArcLineTracker_IsStartFinishLine(sensors));
    }
    assert(!ArcLineTracker_IsStartFinishLine(NULL));
}

static void test_initial_line_is_ignored_until_car_leaves_and_returns(void)
{
    ArcLineTracker tracker;
    uint16_t start_line[ARC_LINE_SENSOR_COUNT];
    uint16_t normal_track[ARC_LINE_SENSOR_COUNT];

    sensors_from_black_mask(0x3CU, start_line);
    sensors_from_black_mask(0x18U, normal_track);
    ArcLineTracker_Init(&tracker);

    /* A frame captured just before the sensors reach A is not "leaving A". */
    assert(!ArcLineTracker_Update(&tracker, normal_track));
    assert(!ArcLineTracker_Update(&tracker, start_line));
    assert(!ArcLineTracker_Update(&tracker, start_line));
    assert(!ArcLineTracker_Update(&tracker, normal_track));
    assert(ArcLineTracker_Update(&tracker, start_line));

    /* Remaining over the same 5 cm line must not count more laps. */
    assert(!ArcLineTracker_Update(&tracker, start_line));

    /* A later leave-and-return transition may report the next lap. */
    assert(!ArcLineTracker_Update(&tracker, normal_track));
    assert(ArcLineTracker_Update(&tracker, start_line));
    assert(!ArcLineTracker_Update(NULL, start_line));
    assert(!ArcLineTracker_Update(&tracker, NULL));
}

int main(void)
{
    test_only_the_nine_start_finish_patterns_match();
    test_initial_line_is_ignored_until_car_leaves_and_returns();
    return 0;
}
