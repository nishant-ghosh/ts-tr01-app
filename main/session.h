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

/**
 * @brief Program the User Access Privileges of the given pairing key slot into the CPB
 * descriptor memory.
 *
 * The whole descriptor memory is cleared first and only the leading descriptors are then
 * filled from the internal table, so the remaining ones are left all zero - the privilege
 * check authorizes on the first descriptor whose DID matches the command ID, and DID 0 is
 * not a valid command ID, so a zero descriptor never grants anything.
 *
 * @param[in] session_id Pairing key slot the session was established with.
 */
void session_update_privileges(u8 session_id);

void session_open(u8 session_id);

void session_wakeup(void);

void session_suspend(void);

/**
 * @brief Destroy the sensitive data left behind by a finished operation, keeping the
 * secure session alive.
 *
 * MBIST-clears the peripheral memories which hold command data, results and
 * intermediate values: the SPECT DRAM OUT and both register files, and the CPB
 * command and result mailboxes. The CPB descriptor memory is not cleared - it holds
 * the User Access Privileges and has to stay for the whole session lifetime.
 *
 * The FSS RAM buffer is cleared as well, but through the FLUSH_RAM FSS command rather
 * than by MBIST - an MBIST erase of it is not visible to the FSS, which then serves the
 * wiped buffer when the same MAC-and-Destroy slot is read again.
 *
 * @warning This function needs an initialized FSS. Issuing the FLUSH_RAM command to
 * uninitialized FSS could result in entering alarm due to timeout.
 *
 * @note A failed MBIST erase is only reported through LOG_ERROR_NUM().
 */
void session_clear(void);

/**
 * @brief End the secure session and destroy everything belonging to it.
 *
 * Everything session_clear() does, plus the state which only makes sense while a
 * session exists. In order:
 *
 * 1. The session is marked invalid, so session_ready() refuses further L3 commands.
 * 2. `secchnl_reset()` destroys the secure channel context.
 * 3. `cmd_l3_reset()` drops the L3 receiving and sending state.
 * 4. `session_suspend()` gates the clocks of the blocks the session used.
 * 5. The peripheral memories are cleared the same way as in session_clear(), plus the
 *    CPB descriptor memory - the session ends here, so the User Access Privileges go
 *    with it. The descriptors are cleared via cpb_clear_descriptors(), not by MBIST:
 *    the privilege check authorizes on the first descriptor whose DID matches the
 *    command ID, and only an all zero descriptor is guaranteed never to match, which
 *    an MBIST fill does not have to be.
 *
 * The plaintext buffers in CPU DRAM are not erased here. If CPU DRAM erase is needed,
 * refer to session_erase().
 *
 * @warning This function needs an initialized FSS. Issuing the FLUSH_RAM command to
 * uninitialized FSS could result in entering alarm due to timeout.
 *
 * @note A failed MBIST erase is only reported through LOG_ERROR_NUM().
 *
 * @note Takes roughly 1.4 ms at 70 MHz due to the secchnl_reset(). The MBIST erase
 * takes roughly 5 us (given by the 128 word SPECT DRAM OUT).
 *
 * @note Called wherever a session must not survive: an incoming Handshake_Req and
 * Encrypted_Session_Abt_Req, any L2 or L3 error which invalidates the session, and the
 * sleep and reboot requests.
 */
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
 *    cleared: the SPECT data memories and register files, the CPB mailboxes and the FSS
 *    RAM buffer by MBIST, and the CPB descriptor memory through cpb_clear_descriptors():
 *    the privilege check authorizes on the first descriptor whose DID matches the command
 *    ID, and only an all zero descriptor is guaranteed never to match, which an MBIST fill
 *    does not have to be when rubbish is used.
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

