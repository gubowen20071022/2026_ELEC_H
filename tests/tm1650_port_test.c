#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BSP/Port/MSPM0/bsp_port_tm1650.h"
#include "ti_msp_dl_config.h"

GPIO_Regs g_tm1650_test_gpio_b;

static uint32_t g_output_enabled;
static uint32_t g_output_latch;
static bool g_external_scl_high;
static bool g_sda_reads[16];
static unsigned int g_sda_read_count;
static unsigned int g_sda_read_index;
static unsigned int g_scl_low_count;
static bool g_try_reentrant_write;
static BspTm1650PortStatus g_reentrant_status;

static void fake_set_sda_reads(const bool *values, unsigned int count)
{
    assert(count <= (sizeof(g_sda_reads) / sizeof(g_sda_reads[0])));
    memcpy(g_sda_reads, values, count * sizeof(values[0]));
    g_sda_read_count = count;
    g_sda_read_index = 0U;
}

static void fake_reset(void)
{
    static const bool idle_high[] = {true};

    g_output_enabled = DL_GPIO_PIN_0 | DL_GPIO_PIN_1;
    g_output_latch = DL_GPIO_PIN_0 | DL_GPIO_PIN_1;
    g_external_scl_high = true;
    memset(g_sda_reads, 0, sizeof(g_sda_reads));
    fake_set_sda_reads(idle_high, 1U);
    g_scl_low_count = 0U;
    g_try_reentrant_write = false;
    g_reentrant_status = BSP_TM1650_PORT_STATUS_ERROR;
}

void DL_GPIO_initDigitalOutput(uint32_t pincm_index)
{
    (void)pincm_index;
}

void DL_GPIO_initDigitalInput(uint32_t pincm_index)
{
    (void)pincm_index;
}

void DL_GPIO_clearPins(GPIO_Regs *gpio, uint32_t pins)
{
    assert(gpio == GPIOB);
    g_output_latch &= ~pins;
}

void DL_GPIO_enableOutput(GPIO_Regs *gpio, uint32_t pins)
{
    assert(gpio == GPIOB);
    g_output_enabled |= pins;
    if ((pins & DL_GPIO_PIN_1) != 0U) {
        g_scl_low_count++;
    }
}

void DL_GPIO_disableOutput(GPIO_Regs *gpio, uint32_t pins)
{
    assert(gpio == GPIOB);
    g_output_enabled &= ~pins;
}

uint32_t DL_GPIO_readPins(GPIO_Regs *gpio, uint32_t pins)
{
    assert(gpio == GPIOB);
    if ((pins & DL_GPIO_PIN_1) != 0U) {
        return g_external_scl_high ? DL_GPIO_PIN_1 : 0U;
    }
    assert((pins & DL_GPIO_PIN_0) != 0U);
    assert(g_sda_read_index < g_sda_read_count);
    return g_sda_reads[g_sda_read_index++] ? DL_GPIO_PIN_0 : 0U;
}

void bsp_port_delay_us(uint32_t us)
{
    assert(us == 5U);
    if (g_try_reentrant_write) {
        g_try_reentrant_write = false;
        g_reentrant_status = bsp_port_tm1650_write(0x48U, 0U);
    }
}

static void test_init_releases_generated_outputs(void)
{
    fake_reset();
    assert(bsp_port_tm1650_init() == BSP_TM1650_PORT_STATUS_OK);
    assert((g_output_enabled & (DL_GPIO_PIN_0 | DL_GPIO_PIN_1)) == 0U);
    assert((g_output_latch & (DL_GPIO_PIN_0 | DL_GPIO_PIN_1)) == 0U);
}

static void test_write_ack_and_nack_status(void)
{
    static const bool write_ok[] = {true, false, false};
    static const bool address_nack[] = {true, true};
    static const bool data_nack[] = {true, false, true};

    fake_reset();
    assert(bsp_port_tm1650_init() == BSP_TM1650_PORT_STATUS_OK);
    fake_set_sda_reads(write_ok, 3U);
    assert(bsp_port_tm1650_write(0x48U, 0x31U) ==
           BSP_TM1650_PORT_STATUS_OK);

    fake_set_sda_reads(address_nack, 2U);
    assert(bsp_port_tm1650_write(0x48U, 0x31U) ==
           BSP_TM1650_PORT_STATUS_ADDRESS_NACK);

    fake_set_sda_reads(data_nack, 3U);
    assert(bsp_port_tm1650_write(0x48U, 0x31U) ==
           BSP_TM1650_PORT_STATUS_DATA_NACK);
}

static void test_recovery_stuck_clock_and_busy(void)
{
    static const bool recover_sda[] = {false, true};
    static const bool write_ok[] = {true, false, false};

    fake_reset();
    fake_set_sda_reads(recover_sda, 2U);
    assert(bsp_port_tm1650_init() == BSP_TM1650_PORT_STATUS_OK);
    assert(g_scl_low_count >= 9U);

    g_external_scl_high = false;
    assert(bsp_port_tm1650_write(0x48U, 0x31U) ==
           BSP_TM1650_PORT_STATUS_BUS_STUCK);

    g_external_scl_high = true;
    fake_set_sda_reads(write_ok, 3U);
    g_try_reentrant_write = true;
    assert(bsp_port_tm1650_write(0x48U, 0x31U) ==
           BSP_TM1650_PORT_STATUS_OK);
    assert(g_reentrant_status == BSP_TM1650_PORT_STATUS_BUSY);
}

int main(void)
{
    test_init_releases_generated_outputs();
    test_write_ack_and_nack_status();
    test_recovery_stuck_clock_and_busy();
    puts("tm1650_port_test: PASS");
    return 0;
}
