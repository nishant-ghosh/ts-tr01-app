/**
 * @file secchnl.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Secure channel handling module source file.:
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "secchnl.h"
#include "log.h"
#include "scb.h"
#include "cpb.h"
#include "util.h"
#include "tls.h"
#include "ptrng.h"
#include "session.h"
#include "api.h"
#include "layout_otp_app.h"

LOG_DEF("SECCHNL");

#define _SECCHNL_ERR_TAG  2
#define _SECCHNL_ERR_AUTH 3

#if SCB_KEY_SIZE != 32
  #error "key size mismatch"
#endif // (SCB_KEY_SIZE != 32)

typedef struct {
    u8 buf[SECCHNL_MAX_DATA_LEN + SCB_TAG_SIZE];
    u8 tag[SCB_TAG_SIZE]; // valid tag for current request
    u8 e_tpub[SCB_KEY_SIZE]; // current pub key for session
    u8 hash[SCB_HASH_SIZE];
    size_t data_len;
    size_t result_len;
    u8 command; // current command being processed
    u8 error_code; // may be L2 or L3 result depending on situation
} secchnl_context_t;

static secchnl_context_t _ctx;

ts_bool secchnl_init(size_t len)
{
    _ctx.error_code = TS_L2_RESP_GEN_ERR;

    if ((len < 1) || (len > sizeof(_ctx.buf)))
    {
        return TS_FALSE;
    }
    session_wakeup();
    _ctx.data_len = len;
    _ctx.result_len = 0;
    return TS_TRUE;
}

ts_bool secchnl_write(u8 *data, size_t offset, size_t len)
{   // store encrypted chunk of data
    if (offset + len >  sizeof(_ctx.buf))
    {
        return TS_FALSE;
    }
    memcpy(_ctx.buf + offset, data, len);
    return TS_TRUE;
}

void secchnl_get_tpub(u8 tpub[SCB_KEY_SIZE])
{
    memcpy(tpub, _ctx.e_tpub, SCB_KEY_SIZE);
}

void secchnl_get_tag(u8 *dest)
{
    memcpy(dest, _ctx.tag, SCB_TAG_SIZE);
}

u8 secchnl_get_cmd(void)
{
    return _ctx.command;
}

ts_bool secchnl_detect_access(void)
{
    _ctx.error_code = TS_L2_RESP_GEN_ERR;

    if (_ctx.data_len < SECCHNL_PADDING_SIZE + SCB_TAG_SIZE)
    {
        return TS_FALSE; // not enough data for decrypt
    }
    size_t ciphertext_len = _ctx.data_len - SCB_TAG_SIZE;
    if (ciphertext_len > SCB_AES_CHUNK_SIZE)
    {
        ciphertext_len = SCB_AES_CHUNK_SIZE;
    }
    cpb_wakeup(); // keep running until result sent
    scb_enc_dec_init(SCB_DECRYPT);
    // decrypt first block to have CMD_ID accessible (for CPB/CPU RAM routing) (we don't need plaintext here)
    scb_decrypt_data(NULL, _ctx.buf, ciphertext_len);
    _ctx.command = cpb_get_command();

    // dont check secchnl_access_ok() here, we will do it after TAG checking
    return TS_TRUE;
}

ts_bool secchnl_decrypt(void)
{   
    if (_ctx.data_len < SECCHNL_PADDING_SIZE + SCB_TAG_SIZE)
    {
        return TS_FALSE;
    }

    size_t ciphertext_len = _ctx.data_len - SCB_TAG_SIZE;

    // 1) decrypt
    // NOTE: here we restart first chunk decryption again, see secchnl_detect_access()
    //       This may be optimized, but it would cost us more code memory.
    scb_enc_dec_init(SCB_DECRYPT);
    scb_decrypt_data(_ctx.buf, _ctx.buf, ciphertext_len);
    scb_enc_dec_finish(_ctx.tag);

    LOG_DEBUG("N: %x", scb_nonce_get());
    
    // 2) check TAG
    // NOTE: using constant-time memcmp to prevent timing attack on tag
    if (ct_memcmp(_ctx.buf + ciphertext_len, _ctx.tag, SCB_TAG_SIZE) != 0)
    {
        LOG_ERROR_NUM(_SECCHNL_ERR_TAG);
        _ctx.error_code = TS_L2_RESP_TAG_ERR;
        return TS_FALSE;
    }
    return TS_TRUE;
}

ts_bool secchnl_encrypt(void)
{
    if ((_ctx.result_len  < 1) || (_ctx.result_len > SECCHNL_MAX_DATA_LEN))
    {
        return TS_FALSE;
    }
    scb_enc_dec_init(SCB_ENCRYPT);
    scb_encrypt_data(_ctx.buf, _ctx.buf, _ctx.result_len);
    // update TAG for response
    scb_enc_dec_finish(_ctx.tag);
#if SECCHNL_PADDING_SIZE != 1
    // in case some padding, it should be handled here
    #error "padding not implemented"
#endif //  SECCHNL_PADDING_SIZE != 1
    // add the TAG to data
    memcpy( _ctx.buf + _ctx.result_len, _ctx.tag, SCB_TAG_SIZE);
    // update final length
    _ctx.result_len += SCB_TAG_SIZE;
    return TS_TRUE;
}

void secchnl_cpb_result(size_t len)
{
    OS_ASSERT(len <= CPB_RESULT_BUFFER_SIZE);
    secchnl_set_cpb_mode(); // use data prepared in CPB buffer
    _ctx.result_len = len;
}

ts_bool secchnl_result_data(u8 *data, size_t len)
{
    if (len > SECCHNL_MAX_DATA_LEN)
    {
        return TS_FALSE;
    }
    // we may use the same buffer for input and output, so use copy safe 'memmove'
    if (data != NULL)
    {
        memmove(_ctx.buf, data, len);
    }
    // update default result code (first byte)
    _ctx.buf[0] = TS_L3_RESULT_OK;
    _ctx.result_len = len;
    return TS_TRUE;
}

void secchnl_result_code(u8 result_code)
{
    if (result_code != TS_L3_RESULT_OK)
    {
        cpb_set_error_code(result_code);
    }
    _ctx.buf[0] = result_code;

    // if no any data prepared, update result length 
    if (_ctx.result_len == 0)
    {
        _ctx.result_len = 1;
    }
}

ts_bool secchnl_result_read(u8 *dest, size_t offset, size_t len)
{
    if ((offset + len) > _ctx.result_len)
    {
        return TS_FALSE;
    }
    memcpy(dest, _ctx.buf + offset, len);
    return TS_TRUE;
}

size_t secchnl_result_len(void)
{
    return (_ctx.result_len);
}

ts_bool secchnl_access_ok(void)
{
    u8 cpb_result = cpb_result_code();
    if (cpb_result != CPB_RESULT_AUTH_OK)
    {
        LOG_ERROR_NUM(_SECCHNL_ERR_AUTH);
        LOG_DEBUG("CPB: %d", cpb_result);

        if (cpb_result == CPB_RESULT_AUTH_FAILED)
        {
            _ctx.error_code = TS_L3_RESULT_UNAUTHORIZED;
        }
        else
        {
            _ctx.error_code = TS_L3_RESULT_INVALID_CMD;
        }
        return TS_FALSE;
    }
    return TS_TRUE;
}

void secchnl_erase(void)
{
    memerase_safe(&_ctx, sizeof(_ctx));
}

void secchnl_reset(void)
{
    // Erase context and initialize specific members to defined values.
    secchnl_erase();
    _ctx.data_len   = 0;
    _ctx.result_len = 0;
    _ctx.command    = 0; // no command, the generated L3 IDs start at 0x01
    _ctx.error_code = TS_L2_RESP_GEN_ERR;

    cpb_wakeup();
    cpb_result_reset();
    cpb_suspend();

    scb_wakeup();
    scb_nonce_clear();
    scb_suspend();
}

/**
 * @brief Destroy the plaintext left in the data buffer.
 *
 * The response was encrypted in place, so what is left is the decrypted command past
 * the end of the (usually shorter) result - up to SECCHNL_MAX_DATA_LEN of it for a
 * large write.
 *
 * @note Erasing only the used part is an optimization, it saves up to ~1.4 ms per L3
 * command. The two lengths bound every write into the buffer, but they are ordinary
 * RAM variables - a fault on either one makes the erase partial.
 */
static void _secchnl_clear_data(void)
{
    size_t used = (_ctx.data_len > _ctx.result_len) ? _ctx.data_len : _ctx.result_len;

    memerase_safe(_ctx.buf, used);
    _ctx.data_len   = 0;
    _ctx.result_len = 0;
}

void secchnl_done(void)
{
    _secchnl_clear_data();
    scb_nonce_increment();
    cpb_result_reset();
    cpb_suspend();
    session_suspend();
}

u8  *secchnl_get_data_ptr(void)
{
    if (_ctx.data_len <= SCB_TAG_SIZE)
    {
        return NULL;
    }
    return _ctx.buf;
}

size_t secchnl_get_data_len(void)
{
    if (_ctx.data_len <= SCB_TAG_SIZE)
    {
        return 0;
    }
    return (_ctx.data_len - SCB_TAG_SIZE);
}

u8 *secchnl_get_hash_ptr(void)
{
    return (_ctx.hash);
}

void secchnl_set_cpb_mode(void)
{
    scb_set_cpb_mode(TS_TRUE);
}

u8 secchnl_get_err_code(void)
{
    LOG_DEBUG("code: %x", _ctx.error_code);
    return _ctx.error_code;
}

ts_bool secchnl_handshake(u8 pkey_index, u8 e_hpub[SCB_KEY_SIZE])
{   /* top level functional overview according to datasheet:
     1) Generate Ephemeral X25519 keys
     2) Calculate the SHA256 function
     3) Calculate the X25519 function
     4) Calculate the HKDF function
    */

    // erase sensitive values from stack before returning
#define CHECK(func) if((func) != TS_TRUE) { memerase_safe(&hsk, sizeof(hsk)); return TS_FALSE; }
    scb_handshake_context_t hsk;

    // ETR01FW-320 removed the secchnl_reset() call from here due to optimization:
    // secchnl_handshake() (this function) is currently called only by ts_l2_handshake_req().
    // Because the removed secchnl_reset() is called by session_close() in ts_l2_handshake_req(),
    // calling it here is redundant and adds almost 1.4 ms slow down due to memerase_safe() used
    // to erase a secure session context.

    if (pkey_index >= LAYOUT_OTP_S_H_PUB_SLOTS)
    {
        return TS_FALSE;
    }
    memset(&hsk, 0, sizeof(hsk));
    hsk.pkey_index = pkey_index;
    memcpy(hsk.e_hpub, e_hpub, sizeof(hsk.e_hpub));
   
    spect_wakeup();
    ptrng_wakeup(PTRNG0); 

    // 1) Invokes SPECT to generate ephemeral X25519 Key pair
    // SPECT: SPECT_OP_ID_X25519_KPAIR_GEN (0x11)
    //     in: NULL, out: e_tpub[32], internal: e_tpriv
    CHECK( tls_generate_key_pair(hsk.e_tpub));
    // 2) Pass X25519 results to SCB and compute handshake HASH.
    // Execute SCB steps as described in 'scb_des_spec.pdf' 
    // tmp = SHA256(protocol_name)
    // tmp = SHA256(tmp || s_hipub)
    // tmp = SHA256(tmp || s_tpub)
    // tmp = SHA256(tmp || e_hpub)
    // tmp = SHA256(tmp || PKEY_INDEX)
    // HSK_HASH = SHA256(tmp || e_tpub)
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_SHA));

    // 3) 
    // ck = protocol_name
    // ck = HKDF (ck, X25519(e_tpriv, e_hhpub), 1)
    CHECK( tls_compute_x25519_sc_et_eh(hsk.x25519, hsk.e_hpub));
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_HKDF_1));
    // ck = HKDF (ck, X25519(e_tpriv, s_hipub), 1)
    CHECK( tls_compute_x25519_sc_et_sh(hsk.x25519, hsk.pkey_index));
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_HKDF_2));
    // ck, k_auth = HKDF (ck, X25519(s_tpriv, e_hpub), 2)
    CHECK( tls_compute_x25519_sc_st_eh(hsk.x25519));
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_HKDF_3));
    // k_cmd, k_res = HKDF (ck, emptystring, 2)
    // TAG = AES − 256 − GCM − ENCRYPT(key = k_auth, IV = {0}, ad)
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_TAG));
    CHECK( scb_handshake_step(&hsk, SCB_HSK_STEP_HKDF_4));
    // done, read current TAG
    scb_tag_read(_ctx.tag);
    memcpy(_ctx.e_tpub, hsk.e_tpub, sizeof(_ctx.e_tpub));
    // we need to keep hash for i.e. ecdsa signing
    memcpy(_ctx.hash, hsk.hash, sizeof(_ctx.hash));

    memerase_safe(&hsk, sizeof(hsk)); // erase sensitive values from stack before returning
    return TS_TRUE;
#undef CHECK
}


