/**
 * @file tls.h
 * @author Tropic Square
 * @brief Transport Layer Security support module header file.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#ifndef TLS_H
#define TLS_H

#include "type.h"
#include "spect.h"


/**
 * @brief Initializes the TLS module.
 *
 * @return TS_TRUE if initialization is successful, otherwise TS_FALSE.
 */
ts_bool tls_init(void);

/**
 * @brief Initializes the SHA-512 hashing function.
 *
 * @return TS_TRUE if initialization is successful, otherwise TS_FALSE.
 */
ts_bool tls_sha512_init(void);

/**
 * @brief Updates the SHA-512 hash with a new chunk of data.
 *
 * @param data The input data chunk of size SPECT_SHA512_CHUNK_SIZE.
 */
void tls_sha512_update(u8 data[SPECT_SHA512_CHUNK_SIZE]); 

/**
 * @brief Finalizes the SHA-512 hash computation.
 *
 * @param hash The output buffer for the final hash value of size SPECT_HASH_SIZE.
 * @param data The last part of the input data (max SPECT_SHA512_CHUNK_SIZE).
 * @param data_len The length of the last data part.
 */
void tls_sha512_final(u8 hash[SPECT_HASH_SIZE], u8 *data, u8 data_len);

/**
 * @brief Generates an elliptic curve key pair.
 *
 * @param e_tpub Output buffer for the generated public key of size SPECT_KEY_SIZE.
 * @return TS_TRUE if key pair generation is successful, otherwise TS_FALSE.
 *
 * @note The private key is handled internally.
 */
ts_bool tls_generate_key_pair(u8 e_tpub[SPECT_KEY_SIZE]);

/**
 * @brief Computes the X25519 shared secret using ephemeral and host public keys.
 *
 * @param r1 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @param e_hpub The host public key of size SPECT_KEY_SIZE.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_et_eh(u8 r1[SPECT_KEY_SIZE], u8 e_hpub[SPECT_KEY_SIZE]);

/**
 * @brief Computes the X25519 shared secret using ephemeral and stored keys.
 *
 * @param r2 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @param key_slot Identifier for the key slot used.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_et_sh(u8 r2[SPECT_KEY_SIZE], u8 key_slot);

/**
 * @brief Computes the X25519 shared secret using stored and host public keys.
 *
 * @param r3 Output buffer for the computed shared secret of size SPECT_KEY_SIZE.
 * @return TS_TRUE if computation is successful, otherwise TS_FALSE.
 */
ts_bool tls_compute_x25519_sc_st_eh(u8 r3[SPECT_KEY_SIZE]);

/**
 * @brief Signs a data in CPB buffer using ECDSA.
 *
 * @param nonce The nonce value used in the signing process.
 * @param hash Pointer to the session context hash.
 * @return TS_TRUE if signing is successful, otherwise TS_FALSE.
 */
ts_bool tls_cpb_ecdsa_sign(u32 nonce, u8 *hash);

/**
 * @brief Signs encrypted data using CPB EdDSA.
 *
 * @param ciphertext Pointer to the ciphertext data to be signed after decryption.
 * @param ciphertext_len Length of the ciphertext data.
 * @param nonce The nonce value used in the signing process.
 * @param hash Pointer to the session context hash.
 * @return TS_TRUE if signing is successful, otherwise TS_FALSE.
 */
ts_bool tls_cpb_eddsa_sign(u8 *ciphertext, size_t ciphertext_len, u32 nonce, u8 *hash);

/**
 * @brief Sets the EdDSA signing context.
 *
 * @param nonce The nonce value used in the context.
 * @param hash Pointer to the hash used in the context.
 * @return TS_TRUE if context setting is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_set_context(u32 nonce, u8 *hash);

/**
 * @brief Updates the EdDSA nonce.
 *
 * @return TS_TRUE if update is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_nonce_update(void);

/**
 * @brief Finalizes and clears the EdDSA nonce.
 *
 * @return TS_TRUE if finalization is successful, otherwise TS_FALSE.
 */
ts_bool tls_eddsa_nonce_finish(void);

#endif // ! TLS_H

