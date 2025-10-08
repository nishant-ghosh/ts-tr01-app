/**
 * @file mcounter.h
 * @author Tropic Square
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
#define MCOUNTER_MIN  0
#define MCOUNTER_MAX 15
///@}

typedef enum {
    MCOUNTER_FAILED          = 0,
    MCOUNTER_OK              = 1,
    /** @brief The counter detects an attack and is locked. Must be reinitialized. */
    MCOUNTER_COUNTER_INVALID = 2,
    /** @brief Failure to update the specified Counter. The Counter is already at 0. */
    MCOUNTER_UPDATE_ERR      = 3,

} mcounter_result_e;

typedef u8 mcounter_id_t;

/**
 * @brief Main init function for all counters.
 * To be called once during boot.
 *
 * @returns TS_FALSE if some error detected
 */
ts_bool mcounter_main_init(void);

/**
 * @brief Counter init to specified value.
 * Set value of selected counter. May be any value except of 0xFFFFFFFF.
 *
 * @param[in] id Counter id (0..15)
 * @param[in] value The 32 bit value.
 * @returns mcounter_result_e code.
 */
mcounter_result_e mcounter_init(mcounter_id_t id, u32 value);

/**
 * @brief Update selected counter value.
 * Does decrement if possible.
 *
 * @param[in] id Counter id (0..15)
 * @returns mcounter_result_e code.
 */
mcounter_result_e mcounter_update(mcounter_id_t id);

/**
 * @brief Get counter value.
 *
 * @param[in] id Counter id (0..15)
 * @param[out] dest Destination where to put counter value as u32.
 * @returns mcounter_result_e code.
 */
mcounter_result_e mcounter_get(void *dest, mcounter_id_t id);

#endif // ! MCOUNTER_H

