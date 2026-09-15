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

/**
 * @brief Destroy the sensitive data left behind by a finished operation, keeping the
 * secure session alive.
 *
 * MBIST-clears the peripheral memories which hold command data, results and
 * intermediate values: the SPECT data RAM out and both register files, the CPB command
 * and result mailboxes, and the FSS RAM buffer. The CPB descriptor memory is not
 * cleared - has to stay for the whole session lifetime.
 *
 * @note A failed MBIST erase is only reported through LOG_ERROR_NUM().
 */
void session_clear(void);

void session_close(void);

/**
 * @brief Invalidate the session and destroy the sensitive data reachable from here.
 *
 * The one-way counterpart of session_close(): meant for the alarm cleanup, where the
 * chip is not expected to serve anything else. In three steps:
 *
 * 1. The plaintext buffers in CPU DRAM are overwritten (`secchnl_erase()`,
 *    `cmd_l3_erase()`, `flash_clear_sector_cache()`). Each of these buffers
 *    is already erased by the code owning it when its operation ends, so what is
 *    covered here is an alarm entered in the middle of one (for example on OS_ASSERT).
 * 2. The peripheral memories holding command data, results and intermediate values are
 *    cleared by MBIST: the SPECT data memories and register files, the CPB descriptor
 *    memory and mailboxes, and the FSS RAM buffer.
 * 3. The peripherals are reset through the SoC Controller UTRESET register, which
 *    clears their flip-flops - the nonce and key registers of SCB, the MAC-and-Destroy
 *    keys, the PUF, the TRNGs and the rest. The UTRESET bits are self-clearing: a write
 *    produces a one-cycle reset pulse and the SoC Controller clears the register on the
 *    following cycle, so no follow-up write is needed and the blocks are not held in
 *    reset afterwards. The reset is asynchronous inside the blocks, and the SoC Controller
 *    gates the peripheral clock off while it is asserted, so it takes effect with the clock
 *    suspended.
 *
 * @note The stack is NOT erased here. It has to stay usable for the rest of the alarm
 * path, so the caller is expected to erase it as its last action (see `os_alarm()`).
 * Registers are not erased either.
 *
 * @note Only `LOG_ERROR_NUM()` is used to report a failed MBIST erase - `os_alarm()`
 * must not be called from here, because it calls this function itself.
 *
 * @warning One-way. The peripherals are left reset and uninitialized, so any use after
 * this call needs a full re-initialization. Use session_close() wherever the chip has to
 * keep working.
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

