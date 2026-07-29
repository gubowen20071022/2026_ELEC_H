#include "lap_selector.h"

#include "../../Drivers/Key/key.h"
#include "../../Port/MSPM0/delay.h"

#define LAP_SELECTOR_DEFAULT_LAPS  1U
#define LAP_SELECTOR_MAX_LAPS      9U
#define LAP_SELECTOR_POLL_MS       10U
#define LAP_SELECTOR_DEBOUNCE_MS   200U

uint8_t LapSelector_SelectByKey1(uint32_t window_ms)
{
    uint8_t laps = 0U;
    uint32_t elapsed_ms = 0U;
    uint32_t debounce_until_ms = 0U;

    (void)Key_TakeEventMask();

    while (elapsed_ms < window_ms) {
        uint8_t events = Key_TakeEventMask();

        if (((events & (uint8_t)(1U << KEY_ID_K1)) != 0U) &&
            (elapsed_ms >= debounce_until_ms)) {
            if (laps < LAP_SELECTOR_MAX_LAPS) {
                laps++;
            }
            debounce_until_ms = elapsed_ms + LAP_SELECTOR_DEBOUNCE_MS;
        }

        delay_ms(LAP_SELECTOR_POLL_MS);
        elapsed_ms += LAP_SELECTOR_POLL_MS;
    }

    if (laps == 0U) {
        laps = LAP_SELECTOR_DEFAULT_LAPS;
    }

    return laps;
}
