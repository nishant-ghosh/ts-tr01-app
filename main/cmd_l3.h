/**
 * @file cmd_l3.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief L3 command processing module header file
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef CMD_L3_H
#define CMD_L3_H

#include "type.h"
#include "api.h"

/**
 * @brief Initializes the L3 command processing module.
 *
 * @return TS_TRUE if initialization is successful, otherwise TS_FALSE.
 */
ts_bool cmd_l3_init(void) TS_CHECK_RETVAL;

/**
 * @brief Reset L3 message receiving (cancel partially received).
 */
void cmd_l3_reset(void);

/**
 * @brief Erase the L3 result buffer, holding the
 * plaintext result of the L3 command being executed.
 * 
 * @note The erasure is done using memerase_safe().
 */
void cmd_l3_erase(void);

/**
 * @brief Receive part of L3 message.
 *
 * @returns TS_TRUE if processed correctly.
 */
ts_l2_result_t cmd_l3_rx(u8 *data, size_t len) TS_CHECK_RETVAL;

ts_bool cmd_l3_idle(void) TS_CHECK_RETVAL;

ts_bool cmd_l3_rx_done(void) TS_CHECK_RETVAL;

void cmd_l3_task(void);

#endif // ! CMD_L3_H

