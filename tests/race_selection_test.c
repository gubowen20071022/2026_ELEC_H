#include <assert.h>

#include "BSP/Portable/RaceController/race_selection.h"

int main(void)
{
    RaceSelection selection;
    const RaceSelectionConfig config = {5000U, 10U, 50U, 9U};

    assert(RaceSelection_Init(&selection, &config, 0U, false, false));
    assert(RaceSelection_GetTrackMode(&selection) == RACE_TRACK_MODE_ARC);

    RaceSelection_ProcessKeys(&selection, 10U, false, true);
    assert(RaceSelection_GetTrackMode(&selection) == RACE_TRACK_MODE_SQUARE);
    RaceSelection_ProcessKeys(&selection, 20U, false, false);
    RaceSelection_ProcessKeys(&selection, 60U, false, true);
    assert(RaceSelection_GetTrackMode(&selection) ==
           RACE_TRACK_MODE_HEADING_HOLD);
    RaceSelection_ProcessKeys(&selection, 70U, false, false);
    RaceSelection_ProcessKeys(&selection, 110U, false, true);
    assert(RaceSelection_GetTrackMode(&selection) == RACE_TRACK_MODE_ARC);

    RaceSelection_ProcessKeys(&selection, 120U, true, false);
    assert(RaceSelection_GetTargetLaps(&selection) == 1U);
    assert(RaceSelection_GetModePressCount(&selection) == 0U);
    return 0;
}
