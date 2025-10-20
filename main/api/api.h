/**
 * @file api.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Top level definition of TROPIC01 API (L2, L3 and Configuration objects)
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef API_H
#define API_H

#include "ts_l1_defs.h"
#include "ts_l2_defs.h"
#include "ts_l3_defs.h"

// include auto-generated API files
// source of the following files is in '<tassic.git>/doc/user_api/'
#include "tropic01_l2_api.h"
#include "tropic01_l3_api.h"
#include "tropic01_bootloader_co.h"
#include "tropic01_application_co.h"


/**
 * @name Some result codes for internal functionality
 * 
 */
///@{
#define TS_RESULT_CODE(code) (0-(code))
/** @brief No data in response. */
#define TS_RESULT_OK         (0)
#define TS_RESULT_FAILED     TS_RESULT_CODE(TS_L2_RESP_GEN_ERR)
///@}

/**
 * @name Some commands not handled by documentation and api-generator
 * 
 */
///@{
#define TS_L2_CMD_TEST             (0xA1)
#define TS_L2_CMD_DEBUG            (0xA2)
///@}

#endif // ! API_H
