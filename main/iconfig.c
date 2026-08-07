/**
 * @file iconfig.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief I-Config
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "iconfig.h"
#include "otp.h"
#include "layout_otp_app.h"
#include "layout_flash_app.h"

#if (LAYOUT_FLASH_SIZE_R_CONFIG != (LAYOUT_OTP_SIZE_I_CONFIG / 4))
  #error "I-config / R-config size mismatch"
#endif

#define _ICONFIG_OK_VALUE (OTP_EMPTY_VALUE)
#define _ICONFIG_FAIL_VALUE (0)

ts_bool iconfig_ready(void)
{
    return (otp_read_word(LAYOUT_OTP_ADDR_ICONFIG_FAIL) == _ICONFIG_OK_VALUE ? TS_TRUE : TS_FALSE);
}

u32 iconfig_read_word(u32 offset)
{
    // Merge 4x u32 words to one u32
    u32 addr = LAYOUT_OTP_ADDR_I_CONFIG + (offset << 2);

    union {
        u32 w;
        u8 b[4];
    } u;

    OS_ASSERT(offset < (LAYOUT_OTP_SIZE_I_CONFIG / 4));

    for (int i = 0; i < 4; i++)
    {
        u.b[i] = otp_read_bit_field(addr + (i << 2));
    }
    return u.w;
}

ts_bool iconfig_write_bit(u32 offset, u32 bit)
{   // in OTP we have 4x u32 for one u32 value (split to 8 config bits per word)
    OS_ASSERT(bit < 32);
    OS_ASSERT(offset < (LAYOUT_OTP_SIZE_I_CONFIG / 4));

    u32 word_index = (bit >> 3);
    u32 nibble_index = (bit & 0x7);
    u32 otp_word_addr = LAYOUT_OTP_ADDR_I_CONFIG + ((offset + word_index) << 2);
    u32 nibble_mask = (0xF << (nibble_index << 2)); // select corresponding nibble as 0b1111

    // NOTE: we have to avoid OTP re-programming it may affect neighbor cells 
    // Read current value
    u32 prev_value = otp_read_bit_field(otp_word_addr);
    if ((prev_value & (1 << nibble_index)) == 0)
    {   // Current config bit is already cleared
        return TS_TRUE; // return ok, the state is what we want
    }

    otp_write_word(otp_word_addr, ~nibble_mask);

    // NOTE: due to ECC and potential OTP error it may happen that other 
    //       i-config bit flips, so we have to check state of whole word
    u32 read_value = otp_read_bit_field(otp_word_addr);

    if ((prev_value & ~(1 << nibble_index)) == read_value)
    {   // we have correct value, only the requested bit was cleared
        return TS_TRUE;
    }

    // this is fatal HW error, the chip cant be configured
    // we have to permanently switch to alarm and chip is unusable 
    otp_write_word(LAYOUT_OTP_ADDR_ICONFIG_FAIL, _ICONFIG_FAIL_VALUE);
    return TS_FALSE;
}
