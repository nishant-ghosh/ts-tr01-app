/**
 * @file pairing_key.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Tools supporting pairing key storage.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "pairing_key.h"
#include "api.h"
#include "otp.h"
#include "layout_otp_app.h"
#include "ts_l3_defs.h"
#include "util.h"

enum {
    _PAIRING_KEY_STATE_EMPTY  = 0xFF,
    _PAIRING_KEY_STATE_VALID  = 0xAA
};

enum {
    _PAIRING_KEY_OTP_VALUE_VALID = 0xF0F0F0F0 // == bitfield 0xAA == _PAIRING_KEY_STATE_VALID
};

#define _PAIRING_KEY_STATE_ADDR(slot) (LAYOUT_OTP_ADDR_S_H_PUB_STATE + ((slot) << 2))

static TS_CHECK_RETVAL u32 _pairing_key_addr(pairing_key_slot_t slot)
{
    OS_ASSERT(slot < LAYOUT_OTP_S_H_PUB_SLOTS);
    return (LAYOUT_OTP_ADDR_S_H_PUB + (slot * LAYOUT_OTP_KEY_SIZE));
}

u8 pairing_key_state(pairing_key_slot_t slot)
{
    if (slot >= LAYOUT_OTP_S_H_PUB_SLOTS)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }

    u32 state = otp_read_bit_field(_PAIRING_KEY_STATE_ADDR(slot));
    if (state == _PAIRING_KEY_STATE_EMPTY)
    {
        return TS_L3_RESULT_SLOT_EMPTY;
    }
    if (state == _PAIRING_KEY_STATE_VALID)
    {
        return TS_L3_RESULT_OK;
    }
    return TS_L3_RESULT_SLOT_INVALID;
}

void pairing_key_read(u8 *dest, pairing_key_slot_t slot)
{
    u32 addr = _pairing_key_addr(slot);

    OS_SANITY_NULL(dest);

    u32 tmp = 0;
    for (int i=0; i<LAYOUT_OTP_KEY_SIZE; i+=sizeof(u32))
    {
        tmp =  otp_read_word(addr + i);
        memcpy(dest + i, &tmp, sizeof(u32));
    }
    memerase_safe(&tmp, sizeof(tmp)); // clear the key from stack
}

ts_bool pairing_key_write(pairing_key_slot_t slot, u8 *key)
{
    u32 addr = _pairing_key_addr(slot);

    OS_SANITY_NULL(key);

    // check address is withing bounds
    OS_ASSERT(addr + LAYOUT_OTP_KEY_SIZE - sizeof(u32) < (LAYOUT_OTP_ADDR_S_H_PUB + LAYOUT_OTP_SIZE_S_H_PUB));

    u32 tmp = 0;
    for (int i=0; i<LAYOUT_OTP_KEY_SIZE; i+=sizeof(u32))
    {
        memcpy((u8 *)&tmp, key + i, sizeof(u32));
        if (otp_write_word_verify(addr + i,tmp) != TS_TRUE)
        {
            // This is OTP HW error, invalidate key, it is unusable
            // Try to invalidate and ignore retval - if it fails,
            // the slot won't be usable anyway, because it can't be written.
            TS_IGNORE_RESULT(pairing_key_invalidate(slot));
            memerase_safe(&tmp, sizeof(tmp)); // clear the key from stack
            return (TS_FALSE);
        }
    }
    memerase_safe(&tmp, sizeof(tmp)); // clear the key from stack

    // mark as valid key
    otp_write_word(_PAIRING_KEY_STATE_ADDR(slot), _PAIRING_KEY_OTP_VALUE_VALID);
    return (pairing_key_state(slot) == TS_L3_RESULT_OK) ?  TS_TRUE : TS_FALSE;
}

ts_bool pairing_key_invalidate(pairing_key_slot_t slot)
{
    OS_ASSERT(slot < LAYOUT_OTP_S_H_PUB_SLOTS);

    // mark as invalid key
    otp_write_word(_PAIRING_KEY_STATE_ADDR(slot), 0);
        
    // destroy key data
    u32 addr = _pairing_key_addr(slot);

    for (int i=0; i<LAYOUT_OTP_KEY_SIZE; i+=sizeof(u32))
    {
        otp_write_word(addr + i, 0);
    }

    // verify invalidation was successful  
    return (pairing_key_state(slot) == TS_L3_RESULT_SLOT_INVALID) ?  TS_TRUE : TS_FALSE;
}

