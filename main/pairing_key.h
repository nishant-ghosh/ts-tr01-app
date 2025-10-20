/**
 * @file pairing_key.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Tools supporting pairing key storage.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef PAIRING_KEY_H
#define PAIRING_KEY_H

#include "type.h"

typedef size_t pairing_key_slot_t;

u8 pairing_key_state(pairing_key_slot_t slot);
void pairing_key_read(u8 *dest, pairing_key_slot_t slot);
void pairing_key_write(pairing_key_slot_t slot, u8 *key);
void pairing_key_invalidate(pairing_key_slot_t slot);


#endif // ! PAIRING_KEY_H
