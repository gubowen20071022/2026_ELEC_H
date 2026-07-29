/*
 * Standalone SSD1306 OLED hardware test for EightWayTrack.
 *
 * This file deliberately owns main(). The project excludes tests/ by default,
 * so it does not conflict with empty.c during a normal build. Follow
 * tests/OLED_HARDWARE_TEST.md to select this entry point in CCS.
 *
 * Hardware assumed by the current generated configuration:
 *   I2C1 SDA = PA16
 *   I2C1 SCL = PA15
 *   UART0 TX = PA10, 115200 8N1 (optional diagnostics)
 *
 * The motor driver is never armed by this test.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ti_msp_dl_config.h"

#include "BSP/Port/MSPM0/bsp_port_i2c.h"
#include "BSP/Port/MSPM0/bsp_port_time.h"

/* Change to 0x3D only when the module datasheet, solder bridge, or an I2C
 * capture proves that address. This is a 7-bit address; the write byte seen on
 * a logic analyzer is 0x78 for address 0x3C. */
#define OLED_TEST_I2C_ADDRESS       0x3CU

/* Supported geometries for this diagnostic: 128x64 and 128x32. */
#define OLED_TEST_WIDTH             128U
#define OLED_TEST_HEIGHT             64U

/* SSD1306 normally uses zero. Many SH1106 modules need a two-column offset;
 * a wrong offset shifts the image but does not explain a completely dead bus. */
#define OLED_TEST_COLUMN_OFFSET       0U

#define OLED_TEST_COMMAND_CONTROL   0x00U
#define OLED_TEST_DATA_CONTROL      0x40U
#define OLED_TEST_POWER_DELAY_MS     500U
#define OLED_TEST_PATTERN_DELAY_MS  1500U

#if OLED_TEST_HEIGHT == 64U
#define OLED_TEST_PAGE_COUNT           8U
#define OLED_TEST_MUX_RATIO          0x3FU
#define OLED_TEST_COM_PINS           0x12U
#elif OLED_TEST_HEIGHT == 32U
#define OLED_TEST_PAGE_COUNT           4U
#define OLED_TEST_MUX_RATIO          0x1FU
#define OLED_TEST_COM_PINS           0x02U
#else
#error "OLED_TEST_HEIGHT must be 64 or 32"
#endif

#if (OLED_TEST_COLUMN_OFFSET + OLED_TEST_WIDTH) > 256U
#error "OLED test column range is invalid"
#endif

typedef enum {
    OLED_TEST_STATE_BOOT = 0,
    OLED_TEST_STATE_ADDRESS_PROBE,
    OLED_TEST_STATE_NO_ACK,
    OLED_TEST_STATE_INITIALIZING,
    OLED_TEST_STATE_INIT_ERROR,
    OLED_TEST_STATE_FULL_ON,
    OLED_TEST_STATE_CLEAR,
    OLED_TEST_STATE_CHECKERBOARD,
    OLED_TEST_STATE_DATA_ERROR,
    OLED_TEST_STATE_PASS
} OledHardwareTestState;

/* Watch these symbols in the CCS Expressions view when the screen is dark. */
volatile OledHardwareTestState g_oled_test_state = OLED_TEST_STATE_BOOT;
volatile int32_t g_oled_test_last_i2c_result = 0;
volatile uint32_t g_oled_test_failed_transfer = 0U;
volatile uint32_t g_oled_test_transfer_count = 0U;
volatile uint32_t g_oled_test_pattern_cycles = 0U;

static void wait_ms(uint32_t duration_ms)
{
    uint32_t start_ms = bsp_port_time_ms();

    while ((uint32_t)(bsp_port_time_ms() - start_ms) < duration_ms) {
        __WFI();
    }
}

static void debug_uart_write(const char *text)
{
    if (text == NULL) {
        return;
    }

    while (*text != '\0') {
        while (!DL_UART_Main_transmitDataCheck(UART_0_INST,
                                               (uint8_t)*text)) {
            /* Wait until the UART TX FIFO accepts the next byte. */
        }
        text++;
    }
}

static bool oled_write(uint8_t control, uint8_t value)
{
    int result = bsp_port_i2c_write_byte(OLED_TEST_I2C_ADDRESS,
                                         control, value);

    g_oled_test_last_i2c_result = result;
    if (result != 0) {
        g_oled_test_failed_transfer = g_oled_test_transfer_count + 1U;
        return false;
    }

    g_oled_test_transfer_count++;
    return true;
}

static bool oled_command(uint8_t command)
{
    return oled_write(OLED_TEST_COMMAND_CONTROL, command);
}

static bool oled_data(uint8_t data)
{
    return oled_write(OLED_TEST_DATA_CONTROL, data);
}

static bool oled_initialize(void)
{
    static const uint8_t init_commands[] = {
        0xAEU,                         /* Display off. */
        0xD5U, 0x80U,                  /* Display clock. */
        0xA8U, OLED_TEST_MUX_RATIO,    /* Multiplex ratio. */
        0xD3U, 0x00U,                  /* Display offset. */
        0x40U,                         /* Start line 0. */
        0x8DU, 0x14U,                  /* Charge pump on. */
        0x20U, 0x02U,                  /* Page addressing mode. */
        0xA1U,                         /* Segment remap. */
        0xC8U,                         /* COM scan direction. */
        0xDAU, OLED_TEST_COM_PINS,     /* COM pin geometry. */
        0x81U, 0xCFU,                  /* Contrast. */
        0xD9U, 0xF1U,                  /* Pre-charge period. */
        0xDBU, 0x40U,                  /* VCOMH deselect level. */
        0xA4U,                         /* Display follows RAM. */
        0xA6U,                         /* Normal, not inverted. */
        0xAFU                          /* Display on. */
    };
    uint32_t index;

    for (index = 0U;
         index < (uint32_t)(sizeof(init_commands) / sizeof(init_commands[0]));
         index++) {
        if (!oled_command(init_commands[index])) {
            return false;
        }
    }
    return true;
}

static bool oled_set_page(uint8_t page)
{
    uint16_t column = OLED_TEST_COLUMN_OFFSET;

    return oled_command((uint8_t)(0xB0U | page)) &&
           oled_command((uint8_t)(column & 0x0FU)) &&
           oled_command((uint8_t)(0x10U | ((column >> 4U) & 0x0FU)));
}

static bool oled_fill_pattern(uint8_t even_column, uint8_t odd_column)
{
    uint8_t page;
    uint16_t column;

    for (page = 0U; page < OLED_TEST_PAGE_COUNT; page++) {
        if (!oled_set_page(page)) {
            return false;
        }

        for (column = 0U; column < OLED_TEST_WIDTH; column++) {
            uint8_t data = ((column & 1U) == 0U) ? even_column : odd_column;

            if (!oled_data(data)) {
                return false;
            }
        }
    }
    return true;
}

static void halt_on_failure(OledHardwareTestState failure_state,
                            const char *message)
{
    g_oled_test_state = failure_state;
    debug_uart_write(message);

    for (;;) {
        __WFI();
    }
}

int main(void)
{
    SYSCFG_DL_init();
    bsp_port_time_init();

    debug_uart_write("\r\n=== OLED HARDWARE TEST ===\r\n");
#if OLED_TEST_I2C_ADDRESS == 0x3CU
    debug_uart_write("I2C1: SDA=PA16 SCL=PA15, configured address=0x3C\r\n");
#elif OLED_TEST_I2C_ADDRESS == 0x3DU
    debug_uart_write("I2C1: SDA=PA16 SCL=PA15, configured address=0x3D\r\n");
#else
    debug_uart_write("I2C1: SDA=PA16 SCL=PA15, configured custom address\r\n");
#endif
    wait_ms(OLED_TEST_POWER_DELAY_MS);

    g_oled_test_state = OLED_TEST_STATE_ADDRESS_PROBE;
    if (!oled_command(0xAEU)) {
        halt_on_failure(
            OLED_TEST_STATE_NO_ACK,
            "FAIL: no OLED ACK or I2C timeout. Check 0x3C/0x3D and pull-ups.\r\n");
    }
    debug_uart_write("PASS: OLED acknowledged the first command.\r\n");

    g_oled_test_state = OLED_TEST_STATE_INITIALIZING;
    if (!oled_initialize()) {
        halt_on_failure(OLED_TEST_STATE_INIT_ERROR,
                        "FAIL: OLED initialization transfer failed.\r\n");
    }

    g_oled_test_state = OLED_TEST_STATE_FULL_ON;
    debug_uart_write("PATTERN 1: all pixels on.\r\n");
    if (!oled_fill_pattern(0xFFU, 0xFFU)) {
        halt_on_failure(OLED_TEST_STATE_DATA_ERROR,
                        "FAIL: I2C error while filling all pixels.\r\n");
    }
    wait_ms(OLED_TEST_PATTERN_DELAY_MS);

    g_oled_test_state = OLED_TEST_STATE_CLEAR;
    debug_uart_write("PATTERN 2: clear screen.\r\n");
    if (!oled_fill_pattern(0x00U, 0x00U)) {
        halt_on_failure(OLED_TEST_STATE_DATA_ERROR,
                        "FAIL: I2C error while clearing the display.\r\n");
    }
    wait_ms(OLED_TEST_PATTERN_DELAY_MS);

    g_oled_test_state = OLED_TEST_STATE_CHECKERBOARD;
    debug_uart_write("PATTERN 3: checkerboard.\r\n");
    if (!oled_fill_pattern(0xAAU, 0x55U)) {
        halt_on_failure(OLED_TEST_STATE_DATA_ERROR,
                        "FAIL: I2C error while drawing checkerboard.\r\n");
    }
    wait_ms(OLED_TEST_PATTERN_DELAY_MS);

    g_oled_test_state = OLED_TEST_STATE_PASS;
    debug_uart_write("PASS: OLED I2C initialization and RAM writes completed.\r\n");

    for (;;) {
        if (!oled_fill_pattern(0xAAU, 0x55U)) {
            halt_on_failure(OLED_TEST_STATE_DATA_ERROR,
                            "FAIL: I2C error during the stability loop.\r\n");
        }
        wait_ms(OLED_TEST_PATTERN_DELAY_MS);

        if (!oled_fill_pattern(0x55U, 0xAAU)) {
            halt_on_failure(OLED_TEST_STATE_DATA_ERROR,
                            "FAIL: I2C error during the stability loop.\r\n");
        }
        wait_ms(OLED_TEST_PATTERN_DELAY_MS);
        g_oled_test_pattern_cycles++;
    }
}
