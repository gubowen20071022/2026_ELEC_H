#include "bsp_openmv_usart.h"

volatile int openmv_distance;
volatile uint8_t openmv_new_data;

static uint32_t g_pending_value;
static bool g_has_digit;
static bool g_invalid_line;

static void reset_line(void)
{
    g_pending_value = 0U;
    g_has_digit = false;
    g_invalid_line = false;
}

void OpenMV_RxByte(uint8_t byte)
{
    if ((byte == '\n') || (byte == '\r')) {
        if (g_has_digit && !g_invalid_line) {
            openmv_distance = (int)g_pending_value;
            openmv_new_data = 1U;
        }
        reset_line();
        return;
    }

    if ((byte >= (uint8_t)'0') && (byte <= (uint8_t)'9')) {
        uint32_t digit = (uint32_t)(byte - (uint8_t)'0');

        if (!g_invalid_line &&
            (g_pending_value <= (2147483647U - digit) / 10U)) {
            g_pending_value = g_pending_value * 10U + digit;
            g_has_digit = true;
        } else {
            g_invalid_line = true;
        }
        return;
    }

    if ((byte == (uint8_t)' ') || (byte == (uint8_t)'\t') ||
        (byte == (uint8_t)':') || (byte == (uint8_t)'=') ||
        ((byte >= (uint8_t)'A') && (byte <= (uint8_t)'Z')) ||
        ((byte >= (uint8_t)'a') && (byte <= (uint8_t)'z'))) {
        return;
    }

    if (byte == (uint8_t)'#') {
        reset_line();
    } else {
        g_invalid_line = true;
    }
}
