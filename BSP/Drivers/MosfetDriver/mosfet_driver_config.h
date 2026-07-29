/**
 * @file mosfet_driver_config.h
 * @brief Central behavior configuration for the MOSFET driver module.
 */

#ifndef MOSFET_DRIVER_CONFIG_H
#define MOSFET_DRIVER_CONFIG_H

/*
 * The STM32 source comments use high = on and low = off. The module manual does
 * not independently confirm that polarity, so bench verification is required.
 * Active-low operation is deliberately rejected because the current SysConfig
 * startup level is low and would otherwise energize the load during startup.
 */
#define MOSFET_DRIVER_ACTIVE_HIGH 1

#if MOSFET_DRIVER_ACTIVE_HIGH != 1
#error "Active-low control requires a new safe-start SysConfig and bench review."
#endif

#endif /* MOSFET_DRIVER_CONFIG_H */
