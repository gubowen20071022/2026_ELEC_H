/**
 * @file tm1650.h
 * @brief Checked TM1650 four-digit display driver API.
 */

#ifndef TM1650_H
#define TM1650_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TM1650_DIGIT_COUNT          4U
#define TM1650_MIN_BRIGHTNESS       1U
#define TM1650_MAX_BRIGHTNESS       8U
#define TM1650_MODE_7_SEGMENT       7U
#define TM1650_MODE_8_SEGMENT       8U
#define TM1650_CONTROL_ADDRESS_BYTE 0x48U

typedef enum {
    TM1650_STATUS_OK = 0,
    TM1650_STATUS_INVALID_ARGUMENT,
    TM1650_STATUS_NOT_INITIALIZED,
    TM1650_STATUS_PORT_NOT_CONFIGURED,
    TM1650_STATUS_BUS_STUCK,
    TM1650_STATUS_ADDRESS_NACK,
    TM1650_STATUS_DATA_NACK,
    TM1650_STATUS_BUSY,
    TM1650_STATUS_PORT_ERROR
} Tm1650Status;

/** Initialize the software bus and recover it when the port supports recovery. */
Tm1650Status TM1650_Init(void);

/** Compatibility initialization name retained from the STM32 source. */
Tm1650Status IIC_Init(void);

/**
 * Write one byte using the STM32 source's 8-bit write-address convention.
 * The address must be non-zero and have its read/write bit cleared.
 */
Tm1650Status TM1650_Write(uint8_t address_byte, uint8_t data);

/** Configure brightness, 7/8-segment mode, and display on/off state. */
Tm1650Status TM1650_SetDisplay(uint8_t brightness,
                              uint8_t mode,
                              bool enabled);

/** Display one decimal digit at a one-based position (1..4). */
Tm1650Status TM1650_SetNumber(uint8_t index, uint8_t mode, uint8_t number);

/** Write a caller-supplied segment bitmap at a one-based position (1..4). */
Tm1650Status TM1650_SetRawSegments(uint8_t index, uint8_t segments);

bool TM1650_IsInitialized(void);

#ifdef __cplusplus
}
#endif

#endif /* TM1650_H */
