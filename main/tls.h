/**
 * @file tls.h
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Transport Layer Security support module header file.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef TLS_H
#define TLS_H

#include "type.h"
#include "spect.h"
#include "scb.h"

/**
 * @brief Initializes the TLS module.
 *
 * @return TS_TRUE if initialization is successful, otherwise TS_FALSE.
 */
ts_bool tls_init(void) TS_CHECK_RETVAL;

/**
 * @brief Generates an elliptic curve key pair.
 *
 * @param e_tpub Output buffer for the generated public key of size SPECT_KEY_SIZE.
 * @return TS_TRUE if key pair generation is successful, otherwise TS_FALSE.
 *
 * @note The private key is handled internally.
 */
ts_bool tls_generate_key_pair(u8 e_tpub[SPECT_KEY_SIZE]) TS_CHECK_RETVAL;

/**
 * @brief Computes the X25519 shared secret using ephemeral and host public keys.
 *
 * @param r1 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @param e_hpub The host public key of size SPECT_KEY_SIZE.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_et_eh(u8 r1[SPECT_KEY_SIZE], u8 e_hpub[SPECT_KEY_SIZE]) TS_CHECK_RETVAL;

/**
 * @brief Computes the X25519 shared secret using ephemeral and stored keys.
 *
 * @param r2 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @param key_slot Identifier for the key slot used.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_et_sh(u8 r2[SPECT_KEY_SIZE], u8 key_slot) TS_CHECK_RETVAL;

/**
 * @brief Computes the X25519 shared secret using stored and host public keys.
 *
 * @param r3 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_st_eh(u8 r3[SPECT_KEY_SIZE]) TS_CHECK_RETVAL;

/**
 * @brief Signs a data in CPB buffer using ECDSA.
 *
 * @param nonce The nonce value used in the signing process.
 * @param hash Pointer to the session context hash.
 * @return TS_TRUE if signing is successful, otherwise TS_FALSE.
 */
ts_bool tls_cpb_ecdsa_sign(u32 nonce, u8 hash[SCB_HASH_SIZE]) TS_CHECK_RETVAL;

/**
 * @brief Signs encrypted data using CPB EdDSA.
 *
 * @param ciphertext Pointer to the ciphertext data to be signed after decryption.
 * @param ciphertext_len Length of the ciphertext data.
 * @param nonce The nonce value used in the signing process.
 * @param hash Pointer to the session context hash.
 * @return TS_TRUE if signing is successful, otherwise TS_FALSE.
 */
ts_bool tls_cpb_eddsa_sign(u8 *ciphertext, size_t ciphertext_len, u32 nonce, u8 hash[SCB_HASH_SIZE]) TS_CHECK_RETVAL;

/**
 * @brief Sets the EdDSA signing context.
 *
 * @param nonce The nonce value used in the context.
 * @param hash Pointer to the hash used in the context.
 * @return TS_TRUE if context setting is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_set_context(u32 nonce, u8 *hash) TS_CHECK_RETVAL;

/**
 * @brief Updates the EdDSA nonce.
 *
 * @return TS_TRUE if update is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_nonce_update(void) TS_CHECK_RETVAL;

/**
 * @brief Finalizes and clears the EdDSA nonce.
 *
 * @return TS_TRUE if finalization is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_nonce_finish(void) TS_CHECK_RETVAL;

#endif // ! TLS_H

