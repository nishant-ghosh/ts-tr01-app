/**
 * @file mcounter.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Monotonic counters header file.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef MCOUNTER_H
#define MCOUNTER_H

#include "common.h"

/**
 * @name Counter indexes
 * @brief Indexing counters 0..15.
 */
///@{
#define MCOUNTER_ID_MIN  0
#define MCOUNTER_ID_MAX 15
///@}
typedef u8 mcounter_id_t;

/**
 * @name Counter exceptions
 * @brief Value which mean "empty". 
 * This is the only u32 value, which cant be set as counter value.
 */
#define MCOUNTER_EMPTY_VALUE  (UINT32_MAX)

/**
 * @name Result codes
 */
typedef enum {
    MCOUNTER_FAILED          = 0,
    MCOUNTER_OK              = 1,
    /** @brief The counter detects an attack and is locked. Must be reinitialized. */
    MCOUNTER_COUNTER_INVALID = 2,
    /** @brief Failure to update the specified Counter. The Counter is already at 0. */
    MCOUNTER_UPDATE_ERR      = 3,

} mcounter_result_e;


/**
 * @brief Main init function for all counters.
 * To be called once during boot.
 *
 * @returns TS_FALSE if some error detected
 */
ts_bool mcounter_main_init(void) TS_CHECK_RETVAL;

/**
 * @brief Counter init to specified value.
 * Set value of selected counter. May be any value except of 0xFFFFFFFF.
 *
 * @param[in] id Counter id (0..15)
 * @param[in] value The 32 bit value.
 * @returns mcounter_result_e code.
 */
mcounter_result_e mcounter_init(mcounter_id_t id, u32 value) TS_CHECK_RETVAL;

/**
 * @brief Update selected counter value.
 * Does decrement if possible.
 *
 * @param[in] id Counter id (0..15)
 * @returns mcounter_result_e code.
 */
mcounter_result_e mcounter_update(mcounter_id_t id) TS_CHECK_RETVAL;

/**
 * @brief Retrieve the value of a specified counter.
 *
 * @param[out] dest Pointer to the destination buffer where the counter value
 *                  will be stored as a 32-bit unsigned integer (`u32`).
 *                  Declared as `u8*` to allow writing to potentially unaligned
 *                  memory addresses.
 * @param[in]  id   Counter identifier in the range 0–15.
 *
 * @return Result code of type ::mcounter_result_e indicating success or the
 *         type of error encountered.
 *
 * @note This function writes the counter value in little-endian format unless
 *       otherwise specified in the implementation.
 */
mcounter_result_e mcounter_get(u8 *dest, mcounter_id_t id) TS_CHECK_RETVAL;

#endif // ! MCOUNTER_H

