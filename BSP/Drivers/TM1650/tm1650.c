/**
 * @file tm1650.c
 * @brief Platform-independent TM1650 command and segment encoding.
 */

#include "tm1650.h"

#include "bsp_port_tm1650.h"

static const uint8_t g_tm1650_7_segment_digits[10] = {
    0x3FU, 0x06U, 0x5BU, 0x4FU, 0x66U,
    0x6DU, 0x7DU, 0x07U, 0x7FU, 0x6FU
};

static const uint8_t g_tm1650_8_segment_digits[10] = {
    0xBFU, 0x86U, 0xDBU, 0xCFU, 0xE6U,
    0xEDU, 0xFDU, 0x87U, 0xFFU, 0xEFU
};

static bool g_tm1650_initialized;

static Tm1650Status tm1650_map_port_status(BspTm1650PortStatus status)
{
    switch (status) {
        case BSP_TM1650_PORT_STATUS_OK:
            return TM1650_STATUS_OK;
        case BSP_TM1650_PORT_STATUS_NOT_CONFIGURED:
            return TM1650_STATUS_PORT_NOT_CONFIGURED;
        case BSP_TM1650_PORT_STATUS_BUS_STUCK:
            return TM1650_STATUS_BUS_STUCK;
        case BSP_TM1650_PORT_STATUS_ADDRESS_NACK:
            return TM1650_STATUS_ADDRESS_NACK;
        case BSP_TM1650_PORT_STATUS_DATA_NACK:
            return TM1650_STATUS_DATA_NACK;
        case BSP_TM1650_PORT_STATUS_BUSY:
            return TM1650_STATUS_BUSY;
        case BSP_TM1650_PORT_STATUS_ERROR:
        default:
            return TM1650_STATUS_PORT_ERROR;
    }
}

static bool tm1650_mode_is_valid(uint8_t mode)
{
    return (mode == TM1650_MODE_7_SEGMENT) ||
           (mode == TM1650_MODE_8_SEGMENT);
}

static uint8_t tm1650_digit_address(uint8_t index)
{
    return (uint8_t)(0x68U + ((index - 1U) * 2U));
}

Tm1650Status TM1650_Init(void)
{
    Tm1650Status status =
        tm1650_map_port_status(bsp_port_tm1650_init());

    g_tm1650_initialized = (status == TM1650_STATUS_OK);
    return status;
}

Tm1650Status IIC_Init(void)
{
    return TM1650_Init();
}

Tm1650Status TM1650_Write(uint8_t address_byte, uint8_t data)
{
    if ((address_byte == 0U) || ((address_byte & 0x01U) != 0U)) {
        return TM1650_STATUS_INVALID_ARGUMENT;
    }
    if (!g_tm1650_initialized) {
        return TM1650_STATUS_NOT_INITIALIZED;
    }

    return tm1650_map_port_status(
        bsp_port_tm1650_write(address_byte, data));
}

Tm1650Status TM1650_SetDisplay(uint8_t brightness,
                              uint8_t mode,
                              bool enabled)
{
    uint8_t control;

    if ((brightness < TM1650_MIN_BRIGHTNESS) ||
        (brightness > TM1650_MAX_BRIGHTNESS) ||
        !tm1650_mode_is_valid(mode)) {
        return TM1650_STATUS_INVALID_ARGUMENT;
    }

    if (!enabled) {
        control = 0U;
    } else {
        control = (uint8_t)(brightness << 4U);
        control |= (mode == TM1650_MODE_7_SEGMENT) ? 0x05U : 0x01U;
    }

    return TM1650_Write(TM1650_CONTROL_ADDRESS_BYTE, control);
}

Tm1650Status TM1650_SetNumber(uint8_t index,
                             uint8_t mode,
                             uint8_t number)
{
    const uint8_t *table;

    if ((index == 0U) || (index > TM1650_DIGIT_COUNT) ||
        !tm1650_mode_is_valid(mode) || (number > 9U)) {
        return TM1650_STATUS_INVALID_ARGUMENT;
    }

    table = (mode == TM1650_MODE_7_SEGMENT) ?
        g_tm1650_7_segment_digits : g_tm1650_8_segment_digits;

    return TM1650_Write(tm1650_digit_address(index), table[number]);
}

Tm1650Status TM1650_SetRawSegments(uint8_t index, uint8_t segments)
{
    if ((index == 0U) || (index > TM1650_DIGIT_COUNT)) {
        return TM1650_STATUS_INVALID_ARGUMENT;
    }

    return TM1650_Write(tm1650_digit_address(index), segments);
}

bool TM1650_IsInitialized(void)
{
    return g_tm1650_initialized;
}
