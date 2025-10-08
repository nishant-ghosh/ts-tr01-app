/**
 * @file secchnl.h
 * @author Tropic Square
 * @brief  Secure channel handling module header file.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef SECCHNL_H
#define SECCHNL_H

#include "common.h"
#include "scb.h"

/** @brief Define maximal length including padding without TAG (command + padding + data). */
#define SECCHNL_MAX_DATA_LEN (16+4096)

/**
 * @brief Encryption padding size setup.
 * @note Must be \f$2^N\f$.
 * @note For other AES modes (like CBC or ECB) must be padding set to 16.
 * @warning AES-GCM is based on CTR mode and does not need padding!
 */
#define SECCHNL_PADDING_SIZE  (1)

ts_bool secchnl_init(size_t len);
void secchnl_get_tpub(u8 *tpub);
void secchnl_get_tag(u8 *dest);
u8   secchnl_get_cmd(void);
ts_bool secchnl_write(u8 *data, size_t offset, size_t len);
ts_bool secchnl_detect_access(void);
ts_bool secchnl_decrypt(void);
ts_bool secchnl_encrypt(void);

/**
 * @brief Use CPB buffer for result data encryption.
 * @param[in] len Size of valid data in CPB buffer.
 */
void secchnl_cpb_result(size_t len);

ts_bool secchnl_result_data(u8 *data, size_t len);
void secchnl_result_code(u8 result_code);
ts_bool secchnl_result_read(u8 *dest, size_t offset, size_t len);
size_t  secchnl_result_len(void);
ts_bool secchnl_access_ok(void);
void secchnl_reset(void);

/**
 * @brief To be called after L3 command finished.
 * Does NONCE increment and other needed cleanups to next L3 command get working.
 */
void secchnl_done(void);

// get decrypted data pointer
u8  *secchnl_get_data_ptr(void);
size_t  secchnl_get_data_len(void);
inline u32 secchnl_get_nonce(void) { return scb_nonce_get(); }
u8 *secchnl_get_hash_ptr(void);

/**
 * @brief Set mode to HW access to CPB buffer.
 * For current command expect result data to be prepared in CPB buffer by HW.
 */
void secchnl_set_cpb_mode(void);

/**
 * @brief Get last error code.
 */
u8 secchnl_get_err_code(void);

u32 secchnl_spect_version(void);
ts_bool secchnl_handshake(u8 pkey_index, u8 e_hpub[SCB_KEY_SIZE]);

#endif // ! SECCHNL_H

