#include "race_controller_ui.h"

#include <stdio.h>
#include <string.h>

#include "../../Drivers/OLED_SSD1306/OLED.h"

#define RACE_UI_LINE_COUNT       4U
#define RACE_UI_LINE_CHARS       21U
#define RACE_UI_RENDER_PERIOD_MS 5U

static const uint8_t g_line_rows[RACE_UI_LINE_COUNT] = {0U, 2U, 4U, 6U};
static char g_desired[RACE_UI_LINE_COUNT][RACE_UI_LINE_CHARS + 1U];
static char g_rendered[RACE_UI_LINE_COUNT][RACE_UI_LINE_CHARS + 1U];
static uint32_t g_last_render_ms;
static uint8_t g_render_line;
static uint8_t g_render_column;
static BallBalanceFeedforwardOutput g_balance;

static uint32_t rounded_hundredths(float value)
{
    if (value <= 0.0f) {
        return 0U;
    }
    return (uint32_t)(value * 100.0f + 0.5f);
}

static uint32_t rounded_signed_hundredths_magnitude(float value)
{
    if (value < 0.0f) {
        value = -value;
    }
    return (uint32_t)(value * 100.0f + 0.5f);
}

static void stage_line(uint8_t line, const char *text)
{
    if ((line >= RACE_UI_LINE_COUNT) || (text == NULL)) {
        return;
    }
    snprintf(g_desired[line], sizeof(g_desired[line]), "%-21.21s", text);
}

void RaceControllerUI_Init(void)
{
    memset(g_desired, ' ', sizeof(g_desired));
    memset(g_rendered, '\0', sizeof(g_rendered));
    for (uint8_t line = 0U; line < RACE_UI_LINE_COUNT; line++) {
        g_desired[line][RACE_UI_LINE_CHARS] = '\0';
        g_rendered[line][RACE_UI_LINE_CHARS] = '\0';
    }
    g_last_render_ms = 0U;
    g_render_line = 0U;
    g_render_column = 0U;
    memset(&g_balance, 0, sizeof(g_balance));
    OLED_Init();
    OLED_CLS();
    RaceControllerUI_ShowTelemetry("WAIT K1", 0U, 0.0f, 0.0f);
}

void RaceControllerUI_Task(uint32_t now_ms)
{
    uint16_t scanned;

    if ((uint32_t)(now_ms - g_last_render_ms) <
        RACE_UI_RENDER_PERIOD_MS) {
        return;
    }
    g_last_render_ms = now_ms;

    for (scanned = 0U;
         scanned < (RACE_UI_LINE_COUNT * RACE_UI_LINE_CHARS);
         scanned++) {
        uint8_t line = g_render_line;
        uint8_t column = g_render_column;

        g_render_column++;
        if (g_render_column >= RACE_UI_LINE_CHARS) {
            g_render_column = 0U;
            g_render_line++;
            if (g_render_line >= RACE_UI_LINE_COUNT) {
                g_render_line = 0U;
            }
        }

        if (g_desired[line][column] != g_rendered[line][column]) {
            unsigned char glyph[2] = {
                (unsigned char)g_desired[line][column], '\0'
            };
            OLED_ShowStr((unsigned char)(column * 6U), g_line_rows[line],
                         glyph, 1U);
            g_rendered[line][column] = g_desired[line][column];
            return;
        }
    }
}

void RaceControllerUI_SetBalanceTelemetry(
    const BallBalanceFeedforwardOutput *balance)
{
    if (balance != NULL) {
        g_balance = *balance;
    }
}

void RaceControllerUI_ShowTelemetry(const char *status,
                                    uint32_t elapsed_ms,
                                    float distance_m,
                                    float speed_mps)
{
    char text[RACE_UI_LINE_CHARS + 1U];
    uint32_t elapsed_tenths = elapsed_ms / 100U;
    uint32_t distance_hundredths = rounded_hundredths(distance_m);
    uint32_t speed_hundredths = rounded_hundredths(speed_mps);
    uint32_t acceleration_hundredths;
    uint32_t target_steps;
    char acceleration_sign;

    snprintf(text, sizeof(text), "%.12s T:%lu.%lu",
             (status != NULL) ? status : "",
             (unsigned long)(elapsed_tenths / 10U),
             (unsigned long)(elapsed_tenths % 10U));
    stage_line(0U, text);

    snprintf(text, sizeof(text), "D:%lu.%02lu V:%lu.%02lu",
             (unsigned long)(distance_hundredths / 100U),
             (unsigned long)(distance_hundredths % 100U),
             (unsigned long)(speed_hundredths / 100U),
             (unsigned long)(speed_hundredths % 100U));
    stage_line(1U, text);

    if (!g_balance.sensor_available) {
        stage_line(2U, "AX:MPU ERROR");
        stage_line(3U, "STP:TGT ---");
        return;
    }
    if (!g_balance.calibrated) {
        stage_line(2U, "AX:CALIBRATING");
        stage_line(3U, "STP:TGT HOLD");
        return;
    }

    acceleration_hundredths = rounded_signed_hundredths_magnitude(
        g_balance.acceleration_mps2);
    acceleration_sign =
        (g_balance.acceleration_mps2 < 0.0f) ? '-' : '+';
    snprintf(text, sizeof(text), "AX:%c%lu.%02lum/s2",
             acceleration_sign,
             (unsigned long)(acceleration_hundredths / 100U),
             (unsigned long)(acceleration_hundredths % 100U));
    stage_line(2U, text);

    target_steps = g_balance.target_steps;
    if (target_steps > 9999U) {
        target_steps = 9999U;
    }
    if (g_balance.action == BALL_BALANCE_ACTION_RAISE_RIGHT) {
        snprintf(text, sizeof(text), "STP:TGT UP %04lu",
                 (unsigned long)target_steps);
    } else if (g_balance.action ==
               BALL_BALANCE_ACTION_LOWER_RIGHT) {
        snprintf(text, sizeof(text), "STP:TGT DN %04lu",
                 (unsigned long)target_steps);
    } else {
        snprintf(text, sizeof(text), "STP:TGT HOLD");
    }
    stage_line(3U, text);
}
