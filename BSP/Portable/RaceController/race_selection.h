#ifndef RACE_SELECTION_H
#define RACE_SELECTION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    RACE_TRACK_MODE_ARC = 0,
    RACE_TRACK_MODE_SQUARE,
    RACE_TRACK_MODE_HEADING_HOLD,
    RACE_TRACK_MODE_COUNT
} RaceTrackMode;

typedef struct {
    uint32_t window_ms;
    uint32_t poll_ms;
    uint32_t debounce_ms;
    uint8_t maximum_count;
} RaceSelectionConfig;

typedef struct {
    RaceSelectionConfig config;
    uint32_t started_ms;
    uint32_t last_poll_ms;
    uint32_t debounce_until_ms[2];
    bool previous_pressed[2];
    uint8_t target_laps;
    uint8_t mode_press_count;
} RaceSelection;

bool RaceSelection_Init(RaceSelection *selection,
                        const RaceSelectionConfig *config,
                        uint32_t now_ms, bool k1_pressed, bool k2_pressed);
bool RaceSelection_IsExpired(const RaceSelection *selection, uint32_t now_ms);
bool RaceSelection_IsPollDue(const RaceSelection *selection, uint32_t now_ms);
void RaceSelection_ProcessKeys(RaceSelection *selection, uint32_t now_ms,
                               bool k1_pressed, bool k2_pressed);

uint32_t RaceSelection_GetRemainingMs(const RaceSelection *selection,
                                      uint32_t now_ms);
uint8_t RaceSelection_GetTargetLaps(const RaceSelection *selection);
RaceTrackMode RaceSelection_GetTrackMode(const RaceSelection *selection);
uint8_t RaceSelection_GetModePressCount(const RaceSelection *selection);

#endif
