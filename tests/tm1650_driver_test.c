#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "BSP/Drivers/TM1650/tm1650.h"
#include "BSP/Port/MSPM0/bsp_port_tm1650.h"

typedef struct {
    uint8_t address;
    uint8_t data;
} TestWrite;

static BspTm1650PortStatus g_init_status;
static BspTm1650PortStatus g_write_status;
static TestWrite g_writes[128];
static unsigned int g_write_count;

BspTm1650PortStatus bsp_port_tm1650_init(void)
{
    return g_init_status;
}

BspTm1650PortStatus bsp_port_tm1650_write(uint8_t address_byte,
                                         uint8_t data)
{
    assert(g_write_count < (sizeof(g_writes) / sizeof(g_writes[0])));
    g_writes[g_write_count].address = address_byte;
    g_writes[g_write_count].data = data;
    g_write_count++;
    return g_write_status;
}

static void reset_fake_port(void)
{
    g_init_status = BSP_TM1650_PORT_STATUS_OK;
    g_write_status = BSP_TM1650_PORT_STATUS_OK;
    g_write_count = 0U;
}

static void test_init_and_display_control(void)
{
    reset_fake_port();
    assert(IIC_Init() == TM1650_STATUS_OK);
    assert(TM1650_IsInitialized());

    assert(TM1650_SetDisplay(3U, TM1650_MODE_8_SEGMENT, true) ==
           TM1650_STATUS_OK);
    assert(g_writes[0].address == 0x48U);
    assert(g_writes[0].data == 0x31U);

    assert(TM1650_SetDisplay(8U, TM1650_MODE_7_SEGMENT, true) ==
           TM1650_STATUS_OK);
    assert(g_writes[1].data == 0x85U);

    assert(TM1650_SetDisplay(1U, TM1650_MODE_7_SEGMENT, false) ==
           TM1650_STATUS_OK);
    assert(g_writes[2].data == 0x00U);
}

static void test_all_digit_encodings_and_addresses(void)
{
    static const uint8_t expected_7[10] = {
        0x3FU, 0x06U, 0x5BU, 0x4FU, 0x66U,
        0x6DU, 0x7DU, 0x07U, 0x7FU, 0x6FU
    };
    static const uint8_t expected_8[10] = {
        0xBFU, 0x86U, 0xDBU, 0xCFU, 0xE6U,
        0xEDU, 0xFDU, 0x87U, 0xFFU, 0xEFU
    };
    uint8_t index;
    uint8_t number;

    reset_fake_port();
    assert(TM1650_Init() == TM1650_STATUS_OK);

    for (index = 1U; index <= TM1650_DIGIT_COUNT; index++) {
        for (number = 0U; number <= 9U; number++) {
            assert(TM1650_SetNumber(index, TM1650_MODE_7_SEGMENT, number) ==
                   TM1650_STATUS_OK);
            assert(g_writes[g_write_count - 1U].address ==
                   (uint8_t)(0x68U + ((index - 1U) * 2U)));
            assert(g_writes[g_write_count - 1U].data == expected_7[number]);

            assert(TM1650_SetNumber(index, TM1650_MODE_8_SEGMENT, number) ==
                   TM1650_STATUS_OK);
            assert(g_writes[g_write_count - 1U].data == expected_8[number]);
        }
    }
}

static void test_validation_and_raw_write(void)
{
    unsigned int before;

    reset_fake_port();
    assert(TM1650_Init() == TM1650_STATUS_OK);
    before = g_write_count;

    assert(TM1650_Write(0U, 0U) == TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_Write(0x49U, 0U) == TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetDisplay(0U, 8U, true) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetDisplay(9U, 8U, true) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetDisplay(1U, 6U, true) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetDisplay(1U, 9U, true) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetNumber(0U, 7U, 0U) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetNumber(5U, 7U, 0U) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetNumber(1U, 7U, 10U) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetNumber(1U, 6U, 0U) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(TM1650_SetRawSegments(0U, 0xAAU) ==
           TM1650_STATUS_INVALID_ARGUMENT);
    assert(g_write_count == before);

    assert(TM1650_SetRawSegments(4U, 0xAAU) == TM1650_STATUS_OK);
    assert(g_writes[g_write_count - 1U].address == 0x6EU);
    assert(g_writes[g_write_count - 1U].data == 0xAAU);
}

static void test_port_status_mapping(void)
{
    reset_fake_port();
    g_init_status = BSP_TM1650_PORT_STATUS_NOT_CONFIGURED;
    assert(TM1650_Init() == TM1650_STATUS_PORT_NOT_CONFIGURED);
    assert(!TM1650_IsInitialized());
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_NOT_INITIALIZED);

    g_init_status = BSP_TM1650_PORT_STATUS_OK;
    assert(TM1650_Init() == TM1650_STATUS_OK);

    g_write_status = BSP_TM1650_PORT_STATUS_ADDRESS_NACK;
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_ADDRESS_NACK);
    g_write_status = BSP_TM1650_PORT_STATUS_DATA_NACK;
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_DATA_NACK);
    g_write_status = BSP_TM1650_PORT_STATUS_BUS_STUCK;
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_BUS_STUCK);
    g_write_status = BSP_TM1650_PORT_STATUS_BUSY;
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_BUSY);
    g_write_status = BSP_TM1650_PORT_STATUS_ERROR;
    assert(TM1650_Write(0x48U, 0U) == TM1650_STATUS_PORT_ERROR);
}

int main(void)
{
    test_init_and_display_control();
    test_all_digit_encodings_and_addresses();
    test_validation_and_raw_write();
    test_port_status_mapping();
    puts("tm1650_driver_test: PASS");
    return 0;
}
