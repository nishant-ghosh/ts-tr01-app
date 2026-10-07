
/**
 * @file iconfig.h
 * @brief I-config OTP access module header file.
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef ICONFIG_H
#define ICONFIG_H

#include "type.h"
/**
 * @brief Check OTP heath state.
 * @return `TS_TRUE` if OTP is usable, `TS_FALSE` otherwise.
 */
ts_bool iconfig_ready(void) TS_CHECK_RETVAL;

/**
 * @brief Reads single word of I-Config from OTP.
 *
 * @param offset Word (not byte!) offset from start of I-Config in OTP.
 * @returns I-Config word.
 */
u32 iconfig_read_word(u32 offset) TS_CHECK_RETVAL;

/**
 * @brief Write one bit to I-Config object.
 *
 * @param[in] offset CO address
 * @param[in] bit to change from 1 to 0
 * @return `TS_TRUE` if write succeeds, `TS_FALSE` otherwise.
 */
ts_bool iconfig_write_bit(u32 offset, u32 bit) TS_CHECK_RETVAL;


#endif // ! ICONFIG_H

