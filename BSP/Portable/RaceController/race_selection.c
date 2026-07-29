#include "race_selection.h"

#include <stddef.h>
#include <string.h>

bool RaceSelection_Init(RaceSelection *selection,
                        const RaceSelectionConfig *config,
                        uint32_t now_ms, bool k1_pressed, bool k2_pressed)
{
    if ((selection == NULL) || (config == NULL) ||
        (config->window_ms == 0U) || (config->poll_ms == 0U)) {
        return false;
    }

    memset(selection, 0, sizeof(*selection));
    selection->config = *config;
    selection->started_ms = now_ms;
    selection->last_poll_ms = now_ms;
    selection->debounce_until_ms[0] = now_ms;
    selection->debounce_until_ms[1] = now_ms;
    selection->previous_pressed[0] = k1_pressed;
    selection->previous_pressed[1] = k2_pressed;
    return true;
}

bool RaceSelection_IsExpired(const RaceSelection *selection, uint32_t now_ms)
{
    return (selection != NULL) &&
           ((uint32_t)(now_ms - selection->started_ms) >=
            selection->config.window_ms);
}

bool RaceSelection_IsPollDue(const RaceSelection *selection, uint32_t now_ms)
{
    return (selection != NULL) &&
           ((uint32_t)(now_ms - selection->last_poll_ms) >=
            selection->config.poll_ms);
}

void RaceSelection_ProcessKeys(RaceSelection *selection, uint32_t now_ms,
                               bool k1_pressed, bool k2_pressed)
{
    bool pressed[2];
    uint8_t index;

    if ((selection == NULL) ||
        RaceSelection_IsExpired(selection, now_ms)) {
        return;
    }

    pressed[0] = k1_pressed;
    pressed[1] = k2_pressed;
    selection->last_poll_ms = now_ms;
    for (index = 0U; index < 2U; index++) {
        if (pressed[index] && !selection->previous_pressed[index] &&
            ((int32_t)(now_ms - selection->debounce_until_ms[index]) >= 0)) {
            if (index == 0U) {
                if (selection->target_laps < selection->config.maximum_count) {
                    selection->target_laps++;
                }
            } else {
                selection->mode_press_count++;
                if (selection->mode_press_count >= RACE_TRACK_MODE_COUNT) {
                    selection->mode_press_count = RACE_TRACK_MODE_ARC;
                }
            }
            selection->debounce_until_ms[index] =
                now_ms + selection->config.debounce_ms;
        }
        selection->previous_pressed[index] = pressed[index];
    }
}

uint32_t RaceSelection_GetRemainingMs(const RaceSelection *selection,
                                      uint32_t now_ms)
{
    uint32_t elapsed;

    if (selection == NULL) {
        return 0U;
    }

    elapsed = (uint32_t)(now_ms - selection->started_ms);
    return (elapsed < selection->config.window_ms) ?
           (selection->config.window_ms - elapsed) : 0U;
}

uint8_t RaceSelection_GetTargetLaps(const RaceSelection *selection)
{
    return (selection != NULL) ? selection->target_laps : 0U;
}

RaceTrackMode RaceSelection_GetTrackMode(const RaceSelection *selection)
{
    if ((selection == NULL) ||
        (selection->mode_press_count >= RACE_TRACK_MODE_COUNT)) {
        return RACE_TRACK_MODE_ARC;
    }
    return (RaceTrackMode)selection->mode_press_count;
}

uint8_t RaceSelection_GetModePressCount(const RaceSelection *selection)
{
    return (uint8_t)RaceSelection_GetTrackMode(selection);
}
