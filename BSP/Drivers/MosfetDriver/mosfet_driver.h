/**
 * @file mosfet_driver.h
 * @brief Safe on/off API for a high-power MOSFET driver module.
 */

#ifndef MOSFET_DRIVER_H
#define MOSFET_DRIVER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Initialize the GPIO-facing driver and force the load command off. */
bool MosfetDriver_Init(void);

/** Set the requested load state. Enabling before initialization is rejected. */
bool MosfetDriver_SetEnabled(bool enabled);

/** Request the load on. Returns false until initialization has completed. */
bool MosfetDriver_On(void);

/** Force the load command off. This operation is allowed before initialization. */
bool MosfetDriver_Off(void);

/** Toggle the requested state. Returns false until initialization has completed. */
bool MosfetDriver_Toggle(void);

/** Return the last requested logical state; this is not electrical feedback. */
bool MosfetDriver_IsOn(void);

/** Return whether MosfetDriver_Init has completed. */
bool MosfetDriver_IsInitialized(void);

#ifdef __cplusplus
}
#endif

#endif /* MOSFET_DRIVER_H */
