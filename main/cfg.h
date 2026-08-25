/**
 * @file cfg.h
 * @brief CONFIGURATION_OBJECTS access module header file.
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef CFG_H
#define CFG_H

#include "type.h"

/**
 * @brief Read configuration object (CO) word.
 *
 * @param[in] cfg_addr CO address. See enum APPLICATION_CO_REGS.
 * @returns u32 CO
 */
u32 cfg_read_word(u32 cfg_addr) TS_CHECK_RETVAL;

/**
 * @brief Get bit configuration state from an configuration object.
 *
 * @param[in] cfg_addr Address of the configuration object. 
 * @param[in] cfg_item 
 * @returns TS_TRUE if enabled, TS_FALSE if disabled
 */
ts_bool cfg_get_bit(u32 cfg_addr, u32 cfg_item) TS_CHECK_RETVAL;

#endif // ! CFG_H

