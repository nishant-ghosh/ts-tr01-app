/**
 * @file main.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Main application header file
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef MAIN_H
#define MAIN_H

#include "type.h"

/**
 * @brief Request the system to enter sleep mode.
 *
 * This function signals the system to transition into a light sleep state
 * to save power while maintaining minimal functionality.
 */
void main_sleep_rq(void);

/**
 * @brief Request the system to enter deep sleep mode.
 *
 * This function signals the system to enter a deep sleep state,
 * which may result in longer wake-up time but significantly reduces power usage.
 * Wake-up from deep sleep means HW reset and no RAM retention.
 */
void main_deep_sleep_rq(void);

/**
 * @brief Request a system reboot with a specific command.
 *
 * @param cmd Command code that defines the type or reason for the reboot.
 *            The meaning of each command code is defined as `SHM_STATE_COMMAND_*` in `shm.h`
 */
void main_reboot_rq(u32 cmd);

#endif // ! MAIN_H

