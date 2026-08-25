/**
 * @file ts_l3.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Communication Layer L3 request / response processing header file.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef TS_L3_H
#define TS_L3_H

#include "type.h"
#include "ts_l3_defs.h"
#include "api.h"

#define TS_L3_TAG_SIZE      SCB_TAG_SIZE
#define TS_L3_PADDING_SIZE  SECCHNL_PADDING_SIZE
#define TS_L3_CHUNK_SIZE    (128)

/** @brief Computes length including padding. */
#define TS_L3_PAD_LEN(l) (((l) + (TS_L3_PADDING_SIZE - 1)) & ~(TS_L3_PADDING_SIZE - 1))

/** 
 * @note Function prototypes of this module are auto-generated in "api.h" content. 
 */

/**  
 * @brief The exception here is EdDSA sing, which must be hadled different way due to memory limitation.
 */
ts_l3_result_t ts_l3_eddsa_sign_raw(u8 *ciphertext, ts_l3_len_t ciphertext_len) TS_CHECK_RETVAL;

#endif // ! TS_L3_H

