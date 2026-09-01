/**
 * @file session.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Session control header file 
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef SESSION_H
#define SESSION_H

#include "type.h"

void session_init(void);

void session_update_privileges(u8 session_id);

void session_open(u8 session_id);

void session_wakeup(void);

void session_suspend(void);

void session_close(void);

/**
 * @brief Resets secure channel related blocks via SoC Controller UTRESET register
 * and erases memories using MBIST.
 * @note It is recommended to call this function as part of alarm cleanup. In other
 * scenarios, the reset blocks have to be re-initialized.
 */
void session_erase(void);

ts_bool session_ready(void) TS_CHECK_RETVAL;

/**
 * @brief Check if L3 command goes through CPB buffer internally.
 *
 * @param[in] cmd L3 command to check memory access
 * @returns TS_TRUE if if CPB data buffer accessible only by HW access
 *          TS_FALSE  if data accessible to CPU 
 */
ts_bool session_mode_cpb(u8 cmd) TS_CHECK_RETVAL;

#endif // !SESSION_H

