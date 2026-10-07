/**
 * @file cfg.c
 * @brief CONFIGURATION_OBJECTS access module source file.
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "cfg.h"
#include "shm.h"

u32 cfg_read_word(u32 cfg_addr)
{
    OS_ASSERT(cfg_addr < SHM_SIZE_CONFIGURATION);
    return (shm_read(SHM_OFFSET_CONFIGURATION + cfg_addr));
}

static TS_CHECK_RETVAL ts_bool _cfg_get_bit(u32 cfg_addr, u32 cfg_item)
{
    u32 cfg = cfg_read_word(cfg_addr);

    return (cfg & cfg_item) ? TS_TRUE : TS_FALSE;
}

ts_bool cfg_get_bit(u32 cfg_addr, u32 cfg_item)
{   // NOTE: harden single bit comparison by dual reading
    //       currently it is not mandatory, because we have "lockstep" CPU
    ts_bool result1 = _cfg_get_bit(cfg_addr, cfg_item);
    ts_bool result2 = _cfg_get_bit(cfg_addr, cfg_item);

    if (result1 != result2)
    {   // tampering detected
        os_alarm();
    }
    return (result1);
}

