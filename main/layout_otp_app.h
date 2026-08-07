/**
 * @file layout_otp_app.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief OTP Layout defines for APP specific content.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef LAYOUT_OTP_APP_H
#define LAYOUT_OTP_APP_H

#include "layout_otp.h"

/**
 * @name Key physical memory locations
 * 
 */
///@{
#define LAYOUT_OTP_S_H_PUB_SLOTS                                               (4)

#define LAYOUT_OTP_ADDR_S_H_PUB_STATE                                     (0x1BF0)
#define LAYOUT_OTP_SIZE_S_H_PUB_STATE               (LAYOUT_OTP_S_H_PUB_SLOTS * 4)

#define LAYOUT_OTP_ADDR_S_H_PUB                                           (0x1C00)
#define LAYOUT_OTP_SIZE_S_H_PUB   (LAYOUT_OTP_S_H_PUB_SLOTS * LAYOUT_OTP_KEY_SIZE)

#define LAYOUT_OTP_ADDR_K_FXA                                             (0x1F40)
#define LAYOUT_OTP_ADDR_K_FXB                                             (0x1F60)
#define LAYOUT_OTP_ADDR_S_T_PRIV                                          (0x1F80)
#define LAYOUT_OTP_ADDR_S_T_PUB                                           (0x1FA0)
///@}

/**
 * @name Other OTP layout
 * 
 */
///@{
#define LAYOUT_OTP_ADDR_KFA_PUF_CHALLENGE           (LAYOUT_OTP_ADDR_PUF_CHALLENGES + 0)
#define LAYOUT_OTP_ADDR_KFB_PUF_CHALLENGE           (LAYOUT_OTP_ADDR_PUF_CHALLENGES + 4)
#define LAYOUT_OTP_ADDR_FENC_PUF_CHALLENGE          (LAYOUT_OTP_ADDR_PUF_CHALLENGES + 8)
///@}

#endif // ! LAYOUT_OTP_APP_H


