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

void cmd_l3_init(void);

/**
 * @brief Reset L3 message receiving (cancel partially received).
 */
void cmd_l3_reset(void);

/**
 * @brief Receive part of L3 message.
 *
 * @returns TS_TRUE if processed correctly.
 */
ts_l2_result_t cmd_l3_rx(u8 *data, size_t len);

ts_bool cmd_l3_idle(void);

ts_bool cmd_l3_rx_done(void);

void cmd_l3_task(void);

#endif // ! CMD_L3_H

