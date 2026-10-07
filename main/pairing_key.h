/**
 * @file pairing_key.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Pairing key management interface.
 *
 * This module provides tools for storing, retrieving, and managing pairing keys
 * in secure storage on the TROPIC01 chip. Each key is stored in a dedicated slot,
 * which can be individually read, written, or invalidated.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef PAIRING_KEY_H
#define PAIRING_KEY_H

#include "type.h"

typedef size_t pairing_key_slot_t;

/**
 * @brief Get the current state of a pairing key slot.
 *
 * Checks whether a given slot is empty, holds a valid key, or was invalidated. An out of
 * range @p slot is reported through the return value, no OTP access is performed for it.
 *
 * @param[in] slot Slot index to check.
 * @retval TS_L3_RESULT_OK The slot holds a valid pairing key.
 * @retval TS_L3_RESULT_SLOT_EMPTY The slot has not been written yet.
 * @retval TS_L3_RESULT_SLOT_INVALID The slot content is invalidated or unrecognized.
 * @retval TS_L3_RESULT_INVALID_PARAMETER @p slot is out of range.
 */
u8 pairing_key_state(pairing_key_slot_t slot) TS_CHECK_RETVAL;


/**
 * @brief Read a pairing key from secure storage.
 *
 * Retrieves the pairing key stored in the specified slot.
 *
 * @param[out] dest Pointer to the buffer where the key will be stored.
 * @param[in]  slot Slot index from which to read the key.
 *
 * @note The destination buffer must be large enough to hold the full key.
 */
void pairing_key_read(u8 *dest, pairing_key_slot_t slot);


/**
 * @brief Write a new pairing key to secure storage.
 *
 * Stores a new key into the specified slot. 
 * The slot must be empty, or it will be damaged.
 *
 * @param[in] slot Slot index to write the key into.
 * @param[in] key Pointer to the key data to be written.
 * @return `TS_TRUE` if the write verification succeeds, `TS_FALSE` otherwise.
 */
ts_bool pairing_key_write(pairing_key_slot_t slot, u8 *key) TS_CHECK_RETVAL;

/**
 * @brief Invalidate a pairing key slot.
 *
 * Marks the specified slot as invalid, effectively revoking the stored key.
 * Once invalidated, the key should be considered permanently unusable.
 *
 * @param[in] slot Slot index to invalidate.
 * @return `TS_TRUE` if the invalidation succeeds, `TS_FALSE` otherwise.
 */
ts_bool pairing_key_invalidate(pairing_key_slot_t slot) TS_CHECK_RETVAL;


#endif // ! PAIRING_KEY_H
