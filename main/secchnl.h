/**
 * @file secchnl.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Secure channel handling module interface.
 * 
 * @details This module provides APIs for managing a secure communication channel,
 * including encryption, decryption, command processing, and secure buffer access.
 * 
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef SECCHNL_H
#define SECCHNL_H

#include "common.h"
#include "scb.h"

/**
 * @brief Define maximal length including padding without TAG (command with padding + data).
   @note Value equals current biggest L3 structure ts_l3_eddsa_sign_input_t 
*/
#define SECCHNL_MAX_DATA_LEN (16+4096)

/**
 * @brief Encryption padding size setup.
 * @note Must be \f$2^N\f$.
 * @note For other AES modes (like CBC or ECB) must be padding set to 16.
 * @warning AES-GCM is based on CTR mode and does not need padding!
 */
#define SECCHNL_PADDING_SIZE  (1)


/**
 * @brief Initialize secure channel with a given buffer length.
 * 
 * @param[in] len Total buffer length to initialize the secure channel with.
 * @return `TS_TRUE` if initialization succeeded, `TS_FALSE` otherwise.
 */
ts_bool secchnl_init(size_t len) TS_CHECK_RETVAL;

/**
 * @brief Retrieve current public key (TPUB).
 * 
 * @param[out] tpub Buffer to store the TPUB. Must be of appropriate length.
 */
void secchnl_get_tpub(u8 tpub[SCB_KEY_SIZE]);

/**
 * @brief Get the current message authentication tag.
 * 
 * @param[out] dest Destination buffer for the tag.
 */
void secchnl_get_tag(u8 *dest);

/**
 * @brief Get the current secure channel command byte.
 * 
 * @return The command byte received over the secure channel.
 */
u8 secchnl_get_cmd(void) TS_CHECK_RETVAL;

/**
 * @brief Write data to the secure channel buffer.
 * 
 * @param[in] data   Pointer to the data to write.
 * @param[in] offset Offset within the buffer to start writing.
 * @param[in] len    Length of the data to write.
 * 
 * @return `TS_TRUE` if data was written successfully, `TS_FALSE` otherwise.
 */
ts_bool secchnl_write(u8 *data, size_t offset, size_t len) TS_CHECK_RETVAL;

/**
 * @brief Detect access to secure channel buffer.
 *
 * The access will be stored in internal context.
 * 
 * @return `TS_TRUE` if access detected successfully, `TS_FALSE` otherwise.
 */
ts_bool secchnl_detect_access(void) TS_CHECK_RETVAL;

/**
 * @brief Decrypt data in the secure channel buffer.
 * 
 * @return `TS_TRUE` if decryption was successful, `TS_FALSE` otherwise.
 */
ts_bool secchnl_decrypt(void) TS_CHECK_RETVAL;

/**
 * @brief Encrypt data in the secure channel buffer.
 * 
 * @return `TS_TRUE` if encryption was successful, `TS_FALSE` otherwise.
 */
ts_bool secchnl_encrypt(void) TS_CHECK_RETVAL;

/**
 * @brief Use CPB buffer for result data encryption.
 *
 * @param[in] len Size of valid data in CPB buffer.
 */
void secchnl_cpb_result(size_t len);

/**
 * @brief Provide result data to be encrypted and sent.
 * 
 * @param[in] data Pointer to result data.
 * @param[in] len  Length of the data.
 * 
 * @return `TS_TRUE` on success, `TS_FALSE` otherwise.
 */
ts_bool secchnl_result_data(u8 *data, size_t len) TS_CHECK_RETVAL;

/**
 * @brief Set the result code for the current secure command.
 * 
 * @param[in] result_code Result code to set.
 */
void secchnl_result_code(u8 result_code);

/**
 * @brief Read encrypted result data from the buffer.
 * 
 * @param[out] dest   Destination buffer.
 * @param[in] offset  Offset to start reading from.
 * @param[in] len     Number of bytes to read.
 * 
 * @return `TS_TRUE` if read was successful, `TS_FALSE` otherwise.
 */
ts_bool secchnl_result_read(u8 *dest, size_t offset, size_t len) TS_CHECK_RETVAL;

/**
 * @brief Get the length of the encrypted result data.
 * 
 * @return Length in bytes of result data.
 */
size_t  secchnl_result_len(void) TS_CHECK_RETVAL;


/**
 * @brief Check if access to the secure result buffer is allowed.
 * 
 * @return `TS_TRUE` if access is allowed, `TS_FALSE` otherwise.
 */
ts_bool secchnl_access_ok(void) TS_CHECK_RETVAL;

/**
 * @brief Erase the secure channel context.
 *
 * Destroys the whole `secchnl_context_t`, which holds the decrypted L3 command and
 * result, the current TAG, the ephemeral public key and the handshake hash.
 *
 * @note The erasure is done using memerase_safe().
 */
void secchnl_erase(void);

/**
 * @brief Reset the secure channel state.
 *
 * Destroys the context and puts its control fields into the known state, and resets
 * the CPB result and the SCB NONCE going with it.
 *
 * @note The context is destroyed using memerase_safe(), the control fields are then
 * restored explicitly.
 * @note Wakes the CPB and the SCB before resetting them, so it can be called on a
 * suspended session, and suspends both again before returning.
 * @note Use secchnl_erase() instead where the context only needs to be destroyed and
 * no further request is going to be served.
 */
void secchnl_reset(void);

/**
 * @brief Finalize the current L3 command.
 *
 * @details Should be called after an L3 command completes to increment the NONCE
 * and perform necessary state cleanup.
 *
 * Part of the cleanup is erasing the plaintext L3 command and response from the data
 * buffer. The response encrypts in place, so what this destroys is the decrypted
 * command left past the end of a shorter result. The session survives: the TAG, the
 * ephemeral public key and the handshake hash are kept.
 *
 * @pre The response has to be sent (or abandoned) already - the data buffer is where
 * secchnl_result_read() serves the response chunks from.
 */
void secchnl_done(void);

/**
 * @brief Get pointer to decrypted data buffer.
 * 
 * @return Pointer to the decrypted data.
 */
u8  *secchnl_get_data_ptr(void) TS_CHECK_RETVAL;


/**
 * @brief Get length of decrypted data.
 * 
 * @return Length in bytes of the decrypted data (without TAG).
 */
size_t  secchnl_get_data_len(void) TS_CHECK_RETVAL;

/**
 * @brief Get current secure channel NONCE.
 * 
 * @return NONCE value used in the secure session.
 */
inline TS_CHECK_RETVAL u32 secchnl_get_nonce(void) { return scb_nonce_get(); }

/**
 * @brief Get pointer to internal hash buffer.
 * 
 * @return Pointer to hash data used internally.
 */
u8 *secchnl_get_hash_ptr(void) TS_CHECK_RETVAL;

/**
 * @brief Enable hardware access mode to the CPB buffer.
 * 
 * @details Used when result data is prepared directly by hardware in the CPB buffer.
 */
void secchnl_set_cpb_mode(void);

/**
 * @brief Retrieve the last error code from secure channel operations.
 * 
 * @return Error code as a byte.
 */
u8 secchnl_get_err_code(void) TS_CHECK_RETVAL;

/**
 * @brief Perform secure channel handshake using public key.
 * @important session_close() and session_wakeup() have to be called before calling
 * this function - the handshake starts from the context state left by the close and
 * needs the SCB and the KDB running (it reads s_hipub and s_tpub over the KBUS).
 *
 * @param[in]  pkey_index Index of the peer's public key.
 * @param[out] e_hpub     Buffer to receive the encrypted host public key.
 *                        Must be `SCB_KEY_SIZE` bytes long.
 * 
 * @return `TS_TRUE` if handshake succeeded, `TS_FALSE` otherwise.
 */
ts_bool secchnl_handshake(u8 pkey_index, u8 e_hpub[SCB_KEY_SIZE]) TS_CHECK_RETVAL;

#endif // ! SECCHNL_H

