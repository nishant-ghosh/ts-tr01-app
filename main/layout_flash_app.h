/**
 * @file layout_flash_app.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief FLASH Layout defines for APP specific content.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef LAYOUT_FLASH_APP_H
#define LAYOUT_FLASH_APP_H

#include "layout_flash.h"


#define LAYOUT_FLASH_ADDR_MONOTONIC_COUNTERS (0x00200)
#define LAYOUT_FLASH_SIZE_MONOTONIC_COUNTERS (0x04000)

/** @brief == 256kiB == 512 sectors for user data*/
#define LAYOUT_FLASH_ADDR_USER_DATA          (0x04200)
#define LAYOUT_FLASH_SIZE_USER_DATA          (0x40000)

#define LAYOUT_FLASH_ADDR_SPARE_SPACE        (0x57200)
#define LAYOUT_FLASH_SIZE_SPARE_SPACE        (0x0CE00)

#endif // ! LAYOUT_FLASH_APP_H

