#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "BSP/Port/MSPM0/bsp_port_ybimu.h"
#include "ti_msp_dl_config.h"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

GPIO_Regs g_stub_gpio_port;

static bool g_sda_low;
static bool g_scl_low;
static uint32_t g_pending_low_pins;
static uint8_t g_read_bits[256];
static size_t g_read_bit_count;
static size_t g_read_bit_index;
static bool g_clock_sda_low[512];
static size_t g_clock_count;
static unsigned int g_start_count;
static unsigned int g_stop_count;
static unsigned int g_set_pin_count;
static uint32_t g_delay_us_total;
static uint32_t g_delay_ms_total;

static void reset_gpio(void)
{
    g_sda_low = false;
    g_scl_low = false;
    g_pending_low_pins = 0U;
    memset(g_read_bits, 0, sizeof(g_read_bits));
    g_read_bit_count = 0U;
    g_read_bit_index = 0U;
    memset(g_clock_sda_low, 0, sizeof(g_clock_sda_low));
    g_clock_count = 0U;
    g_start_count = 0U;
    g_stop_count = 0U;
    g_set_pin_count = 0U;
    g_delay_us_total = 0U;
    g_delay_ms_total = 0U;
}

static void queue_bit(bool high)
{
    assert(g_read_bit_count < ARRAY_SIZE(g_read_bits));
    g_read_bits[g_read_bit_count++] = high ? 1U : 0U;
}

static void queue_ack(void)
{
    queue_bit(false);
}

static void queue_nack(void)
{
    unsigned int poll;

    for (poll = 0U; poll < 10U; poll++) {
        queue_bit(true);
    }
}

static void queue_byte(uint8_t value)
{
    uint8_t mask;

    for (mask = 0x80U; mask != 0U; mask >>= 1U) {
        queue_bit((value & mask) != 0U);
    }
}

void DL_GPIO_initDigitalOutput(uint32_t iomux)
{
    assert((iomux == I2C_SDA_IOMUX) || (iomux == I2C_SCL_IOMUX));
}

void DL_GPIO_initDigitalInput(uint32_t iomux)
{
    assert((iomux == I2C_SDA_IOMUX) || (iomux == I2C_SCL_IOMUX));
}

void DL_GPIO_clearPins(GPIO_Regs *port, uint32_t pins)
{
    assert(port == I2C_PORT);
    g_pending_low_pins |= pins;
}

void DL_GPIO_setPins(GPIO_Regs *port, uint32_t pins)
{
    assert(port == I2C_PORT);
    (void)pins;
    g_set_pin_count++;
}

void DL_GPIO_enableOutput(GPIO_Regs *port, uint32_t pins)
{
    assert(port == I2C_PORT);
    assert((g_pending_low_pins & pins) == pins);
    if ((pins & I2C_SDA_PIN) != 0U) {
        if (!g_sda_low && !g_scl_low) {
            g_start_count++;
        }
        g_sda_low = true;
    }
    if ((pins & I2C_SCL_PIN) != 0U) {
        g_scl_low = true;
    }
    g_pending_low_pins &= ~pins;
}

void DL_GPIO_disableOutput(GPIO_Regs *port, uint32_t pins)
{
    assert(port == I2C_PORT);
    if ((pins & I2C_SCL_PIN) != 0U) {
        if (g_scl_low) {
            assert(g_clock_count < ARRAY_SIZE(g_clock_sda_low));
            g_clock_sda_low[g_clock_count++] = g_sda_low;
        }
        g_scl_low = false;
    }
    if ((pins & I2C_SDA_PIN) != 0U) {
        if (g_sda_low && !g_scl_low) {
            g_stop_count++;
        }
        g_sda_low = false;
    }
}

uint32_t DL_GPIO_readPins(GPIO_Regs *port, uint32_t pins)
{
    assert(port == I2C_PORT);
    assert(pins == I2C_SDA_PIN);
    if (g_read_bit_index >= g_read_bit_count) {
        return I2C_SDA_PIN;
    }
    return (g_read_bits[g_read_bit_index++] != 0U) ? I2C_SDA_PIN : 0U;
}

void bsp_port_delay_us(uint32_t delay_us)
{
    g_delay_us_total += delay_us;
}

void bsp_port_delay_ms(uint32_t delay_ms)
{
    g_delay_ms_total += delay_ms;
}

static void test_write_error_codes(void)
{
    uint8_t data[2] = {0x11U, 0x22U};

    reset_gpio();
    queue_nack();
    assert(bsp_port_ybimu_write(0x23U, 0x70U, 2U, data) == 1);

    reset_gpio();
    queue_ack();
    queue_nack();
    assert(bsp_port_ybimu_write(0x23U, 0x70U, 2U, data) == 2);

    reset_gpio();
    queue_ack();
    queue_ack();
    queue_nack();
    assert(bsp_port_ybimu_write(0x23U, 0x70U, 2U, data) == 3);

    reset_gpio();
    queue_ack();
    queue_ack();
    queue_ack();
    queue_nack();
    assert(bsp_port_ybimu_write(0x23U, 0x70U, 2U, data) == 4);
}

static void test_read_error_codes(void)
{
    uint8_t data[2];

    reset_gpio();
    queue_nack();
    assert(bsp_port_ybimu_read(0x23U, 0x01U, 2U, data) == 1);

    reset_gpio();
    queue_ack();
    queue_nack();
    assert(bsp_port_ybimu_read(0x23U, 0x01U, 2U, data) == 2);

    reset_gpio();
    queue_ack();
    queue_ack();
    queue_nack();
    assert(bsp_port_ybimu_read(0x23U, 0x01U, 2U, data) == 3);
}

static void test_successful_write_uses_open_drain(void)
{
    uint8_t data[2] = {0xA5U, 0x5AU};

    reset_gpio();
    queue_ack();
    queue_ack();
    queue_ack();
    queue_ack();
    assert(bsp_port_ybimu_write(0x23U, 0x80U, 2U, data) == 0);
    assert(g_start_count == 1U);
    assert(g_stop_count == 1U);
    assert(g_set_pin_count == 0U);
    assert(g_read_bit_index == g_read_bit_count);
    assert(g_delay_us_total > 0U);
}

static void test_successful_read_repeated_start_and_last_nack(void)
{
    uint8_t data[2] = {0U, 0U};

    reset_gpio();
    queue_ack();
    queue_ack();
    queue_ack();
    queue_byte(0xA5U);
    queue_byte(0x5AU);
    assert(bsp_port_ybimu_read(0x23U, 0x01U, 2U, data) == 0);
    assert(data[0] == 0xA5U);
    assert(data[1] == 0x5AU);
    assert(g_start_count == 2U);
    assert(g_stop_count == 1U);
    assert(g_set_pin_count == 0U);
    assert(g_read_bit_index == g_read_bit_count);
    assert(g_clock_count >= 11U);
    assert(g_clock_sda_low[g_clock_count - 11U]);
    assert(!g_clock_sda_low[g_clock_count - 2U]);
    assert(g_clock_sda_low[g_clock_count - 1U]);
}

static void test_millisecond_delay_adapter(void)
{
    reset_gpio();
    bsp_port_ybimu_delay_ms(123U);
    assert(g_delay_ms_total == 123U);
}

int main(void)
{
    test_write_error_codes();
    test_read_error_codes();
    test_successful_write_uses_open_drain();
    test_successful_read_repeated_start_and_last_nack();
    test_millisecond_delay_adapter();
    return 0;
}
