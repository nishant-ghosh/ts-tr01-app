/**
 * @file sleep.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Sleep modes of the application.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef SLEEP_H
#define SLEEP_H

#include "common.h"

/**
 * @brief Enter the sleep mode requested over L2.
 *
 * Suspends all modules and stops the oscillator. Returns after the wake-up
 * interrupt from the Serial Subsystem.
 */
void sleep_normal(void);

/**
 * @brief Enter the sleep mode used between L2 commands.
 *
 * Same oscillator stand-by as sleep_normal(), but only the modules which can be
 * resumed quickly are suspended.
 */
void sleep_soft(void);

/**
 * @brief Enter the deep sleep mode.
 *
 * Stops all clocks and minimizes the power consumption.
 *
 * @note Wake-up is possible only by a system reset, there is no memory retention,
 *       so this normally never returns.
 */
void sleep_deep(void);

#endif // ! SLEEP_H
