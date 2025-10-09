/**
 * @file ts_l3_defs.h
 * @brief Level 3 (L3) command result and type definitions.
 *
 * @details This header defines result codes, types, and constants used by
 * Tropic Square's Level 3 protocol layer.  
 * L3 is responsible for secure messaging, validation, and command execution.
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
 * @brief L3 commands result codes
 */
#define TS_L3_RESULT_OK                  0xC3
#define TS_L3_RESULT_FAILED              0x3C
#define TS_L3_RESULT_UNAUTHORIZED           1
#define TS_L3_RESULT_INVALID_CMD            2
#define TS_L3_RESULT_INVALID_PARAMETER   TS_L3_RESULT_FAILED

#define TS_L3_RESULT_WRITE_FAIL          0x10
#define TS_L3_RESULT_SLOT_EXPIRED        0x11
#define TS_L3_RESULT_INVALID_KEY         0x12
#define TS_L3_RESULT_UPDATE_ERR          0x13
#define TS_L3_RESULT_COUNTER_INVALID     0x14
#define TS_L3_RESULT_PAIRING_KEY_EMPTY   0x15
#define TS_L3_RESULT_PAIRING_KEY_INVALID 0x16

// we need some additional internal results, lets use 0x8X
#define TS_L3_RESULT_INVALID_LENGTH      0x80 // internal result only


#endif // ! TS_L3_DEFS_H
