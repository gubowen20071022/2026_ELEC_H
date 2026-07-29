#include "race_controller_ui.h"

#include <stdio.h>
#include <string.h>

#include "../../Drivers/OLED_SSD1306/OLED.h"

#define RACE_UI_STATE_CHARS      8U
#define RACE_UI_STATE_ROW        3U
#define RACE_UI_STATE_X          40U
#define RACE_UI_RENDER_PERIOD_MS 10U
#define RACE_UI_BT_CHARS         8U
#define RACE_UI_BT_ROW           7U
#define RACE_UI_BT_X             80U

static char g_running_desired[RACE_UI_STATE_CHARS + 1U];
static char g_running_rendered[RACE_UI_STATE_CHARS + 1U];
static bool g_running_render_enabled;
static uint32_t g_last_render_ms;
static uint8_t g_render_column;
static char g_bluetooth_desired[RACE_UI_BT_CHARS + 1U];
static char g_bluetooth_rendered[RACE_UI_BT_CHARS + 1U];
static uint8_t g_bluetooth_render_column;

static void race_ui_invalidate_rendered(void)
{
    memset(g_running_rendered, '\0', RACE_UI_STATE_CHARS);
    memset(g_bluetooth_rendered, '\0', RACE_UI_BT_CHARS);
}

static void race_ui_reset_running_buffers(void)
{
    memset(g_running_desired, ' ', RACE_UI_STATE_CHARS);
    g_running_desired[RACE_UI_STATE_CHARS] = '\0';
    memcpy(g_running_rendered, g_running_desired,
           sizeof(g_running_rendered));
    g_render_column = 0U;
}

static const char *race_ui_mode_name(RaceTrackMode track_mode)
{
    switch (track_mode) {
        case RACE_TRACK_MODE_SQUARE:
            return "SQUARE";
        case RACE_TRACK_MODE_HEADING_HOLD:
            return "HEADING";
        default:
            return "ARC";
    }
}

static void race_ui_stage_running_state(RaceTrackMode track_mode,
                                        bool turning)
{
    const char *state = "TRACKING";

    if (track_mode == RACE_TRACK_MODE_HEADING_HOLD) {
        state = "HEADING";
    } else if ((track_mode == RACE_TRACK_MODE_SQUARE) && turning) {
        state = "TURNING";
    }
    snprintf(g_running_desired, sizeof(g_running_desired), "%-8.8s",
             state);
}

static void race_ui_show_status(const char *line0, const char *line2)
{
    g_running_render_enabled = false;
    OLED_CLS();
    race_ui_invalidate_rendered();
    OLED_ShowStr(0U, 0U, (unsigned char *)line0, 2U);
    OLED_ShowStr(0U, 3U, (unsigned char *)line2, 2U);
}

void RaceControllerUI_Init(void)
{
    race_ui_reset_running_buffers();
    snprintf(g_bluetooth_desired, sizeof(g_bluetooth_desired), "%-8.8s",
             "BT:OFF");
    g_running_render_enabled = false;
    g_last_render_ms = 0U;
    OLED_Init();
    OLED_CLS();
    race_ui_invalidate_rendered();
}

void RaceControllerUI_Task(uint32_t now_ms)
{
    uint16_t scanned;

    if ((uint32_t)(now_ms - g_last_render_ms) < RACE_UI_RENDER_PERIOD_MS) {
        return;
    }
    g_last_render_ms = now_ms;

    for (scanned = 0U; g_running_render_enabled &&
         (scanned < RACE_UI_STATE_CHARS); scanned++) {
        uint8_t column = g_render_column;

        g_render_column++;
        if (g_render_column >= RACE_UI_STATE_CHARS) {
            g_render_column = 0U;
        }

        if (g_running_desired[column] != g_running_rendered[column]) {
            unsigned char glyph[2];

            glyph[0] = (unsigned char)g_running_desired[column];
            glyph[1] = '\0';
            OLED_ShowStr((unsigned char)(RACE_UI_STATE_X + column * 6U),
                         RACE_UI_STATE_ROW, glyph, 1U);
            g_running_rendered[column] = g_running_desired[column];
            return;
        }
    }

    for (scanned = 0U; scanned < RACE_UI_BT_CHARS; scanned++) {
        uint8_t column = g_bluetooth_render_column;

        g_bluetooth_render_column++;
        if (g_bluetooth_render_column >= RACE_UI_BT_CHARS) {
            g_bluetooth_render_column = 0U;
        }
        if (g_bluetooth_desired[column] != g_bluetooth_rendered[column]) {
            unsigned char glyph[2];

            glyph[0] = (unsigned char)g_bluetooth_desired[column];
            glyph[1] = '\0';
            OLED_ShowStr((unsigned char)(RACE_UI_BT_X + column * 6U),
                         RACE_UI_BT_ROW, glyph, 1U);
            g_bluetooth_rendered[column] = g_bluetooth_desired[column];
            return;
        }
    }
}

void RaceControllerUI_ShowServoSearch(uint16_t angle)
{
    char line[20];

    g_running_render_enabled = false;
    race_ui_invalidate_rendered();
    OLED_ShowStr(0U, 0U, (unsigned char *)"WAIT OPENMV", 2U);
    sprintf(line, "SERVO:%3u", (unsigned int)angle);
    OLED_ShowStr(0U, 3U, (unsigned char *)line, 2U);
}

void RaceControllerUI_ShowSelection(uint32_t remaining_ms,
                                    uint8_t target_laps,
                                    RaceTrackMode track_mode)
{
    char line[20];
    char detail[20];

    g_running_render_enabled = false;
    race_ui_invalidate_rendered();
    OLED_ShowStr(0U, 0U, (unsigned char *)"SELECT MODE", 2U);
    sprintf(line, "TIME:%lu.%lus", (unsigned long)(remaining_ms / 1000U),
            (unsigned long)((remaining_ms % 1000U) / 100U));
    OLED_ShowStr(0U, 3U, (unsigned char *)line, 1U);
    if (track_mode == RACE_TRACK_MODE_HEADING_HOLD) {
        snprintf(detail, sizeof(detail), "K1:- K2:%s",
                 race_ui_mode_name(track_mode));
    } else {
        snprintf(detail, sizeof(detail), "K1:%u K2:%s",
                 (unsigned int)target_laps, race_ui_mode_name(track_mode));
    }
    snprintf(line, sizeof(line), "%-19.19s", detail);
    OLED_ShowStr(0U, 5U, (unsigned char *)line, 1U);
}

void RaceControllerUI_StartRunning(void)
{
    race_ui_reset_running_buffers();
    g_running_render_enabled = true;
    g_last_render_ms = 0U;
    OLED_CLS();
    race_ui_invalidate_rendered();
}

void RaceControllerUI_ShowRunning(RaceTrackMode track_mode, bool turning)
{
    race_ui_stage_running_state(track_mode, turning);
}

void RaceControllerUI_SetBluetoothStatus(bool initialized, bool connected)
{
    const char *status = "BT:ERROR";

    if (initialized) {
        status = connected ? "BT:LINK" : "BT:WAIT";
    }
    snprintf(g_bluetooth_desired, sizeof(g_bluetooth_desired), "%-8.8s",
             status);
}

void RaceControllerUI_ShowFault(const char *message)
{
    race_ui_show_status("FAULT", message);
}

void RaceControllerUI_ShowNoLaps(void)
{
    race_ui_show_status("NO LAPS", "RESET REQUIRED");
}

void RaceControllerUI_ShowFinished(void)
{
    race_ui_show_status("FINISHED", "RACE COMPLETE");
}
