#include "arc_line_tracker.h"

#include <stddef.h>

static uint8_t arc_line_black_mask(
    const uint16_t sensors[ARC_LINE_SENSOR_COUNT])
{
    uint8_t index;
    uint8_t mask = 0U;

    for (index = 0U; index < ARC_LINE_SENSOR_COUNT; index++) {
        if (sensors[index] == 0U) {
            mask |= (uint8_t)(1U << index);
        }
    }
    return mask;
}

void ArcLineTracker_Init(ArcLineTracker *tracker)
{
    if (tracker != NULL) {
        tracker->start_line_seen = false;
        tracker->finish_line_armed = false;
    }
}

bool ArcLineTracker_IsStartFinishLine(
    const uint16_t sensors[ARC_LINE_SENSOR_COUNT])
{
    uint8_t mask;

    if (sensors == NULL) {
        return false;
    }

    mask = arc_line_black_mask(sensors);
    /* Bit 0..7 map to X1..X8; only the specified contiguous 4/5-black
     * patterns qualify, so six or more black sensors are deliberately
     * rejected. */
    switch (mask) {
        case 0x0FU:
        case 0x1EU:
        case 0x3CU:
        case 0x78U:
        case 0xF0U:
        case 0x1FU:
        case 0x3EU:
        case 0x7CU:
        case 0xF8U:
            return true;
        default:
            return false;
    }
}

bool ArcLineTracker_Update(
    ArcLineTracker *tracker,
    const uint16_t sensors[ARC_LINE_SENSOR_COUNT])
{
    bool on_start_finish_line;

    if ((tracker == NULL) || (sensors == NULL)) {
        return false;
    }

    on_start_finish_line = ArcLineTracker_IsStartFinishLine(sensors);
    if (!tracker->start_line_seen) {
        tracker->start_line_seen = on_start_finish_line;
        return false;
    }
    if (!on_start_finish_line) {
        tracker->finish_line_armed = true;
        return false;
    }
    if (!tracker->finish_line_armed) {
        return false;
    }

    tracker->finish_line_armed = false;
    return true;
}
