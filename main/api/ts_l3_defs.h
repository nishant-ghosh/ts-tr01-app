/**
 * @file ts_l3_defs.h
 * @brief Level 3 (L3) command result and type definitions.
 *
 * @details This header defines result codes, types, and constants used by
 * Tropic Square's Level 3 protocol layer.  
 * L3 is responsible for secure messaging, validation, and command execution.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef TS_L3_DEFS_H
#define TS_L3_DEFS_H

/**
 * @typedef ts_l3_result_t
 * @brief Internal result type for L3 command processing.
 */
typedef s32 ts_l3_result_t;
typedef size_t ts_l3_len_t;


/**
 * @name L3 Command Result Codes
 * @brief Standard result values returned by L3 command handlers.
 * @{
 */
/** @brief Command executed successfully. */
#define TS_L3_RESULT_OK                  0xC3
/** @brief Generic command failure. */
#define TS_L3_RESULT_FAILED              0x3C
/** @brief Unauthorized access. */
#define TS_L3_RESULT_UNAUTHORIZED           1
/** @brief Invalid or unsupported command identifier. */
#define TS_L3_RESULT_INVALID_CMD            2
/** @brief Invalid or malformed command parameter. */
#define TS_L3_RESULT_INVALID_PARAMETER   TS_L3_RESULT_FAILED

/** @brief The target slot is not empty when expected to be. */
#define TS_L3_RESULT_SLOT_NOT_EMPTY      0x10
/** @brief The target FLASH slot has expired. */
#define TS_L3_RESULT_SLOT_EXPIRED        0x11
/** @brief The key in selected slot is invalid or corrupted. */
#define TS_L3_RESULT_INVALID_KEY         0x12
/** @brief Update operation failed (i.e. mcounter done). */
#define TS_L3_RESULT_UPDATE_ERR          0x13
/** @brief The counter disabled or failed. */
#define TS_L3_RESULT_COUNTER_INVALID     0x14
/** @brief The requested slot is empty and contains no valid data. */
#define TS_L3_RESULT_SLOT_EMPTY          0x15
/** @brief The slot content is invalidated. */
#define TS_L3_RESULT_SLOT_INVALID        0x16
/** @brief A hardware error occurred during a write operation. */
#define TS_L3_RESULT_HARDWARE_FAIL       0x17
/** @} */

// we need some additional internal results, lets use 0x8X
#define TS_L3_RESULT_INVALID_LENGTH      0x80 // internal result only


#endif // ! TS_L3_DEFS_H
