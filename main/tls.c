/**
 * @file tls.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Transport Layer Security support module.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "api.h"
#include "tls.h"
#include "spect.h"
#include "spect_ops_constants.h"
#include "cpb.h"
#include "scb.h"
#include "puf.h"

#include "log.h"
LOG_DEF("TLS");

ts_bool tls_init(void)
{  
    cpb_init(TS_L3_RESULT_UNAUTHORIZED);
    scb_init();

    // initialize the SPECT (Secure Processor of Elliptic Curves for TASSIC)
    // we count on FW for SPECT was prepared by the bootloader before this FW boots 
    if (spect_init() != TS_TRUE)
    {
        return TS_FALSE;
    }
    return TS_TRUE;
}

static TS_CHECK_RETVAL ts_bool _spect_task(void)
{
    spect_exec_cmd();
    return (spect_wait_done());
}

static TS_CHECK_RETVAL ts_bool _spect_x25519_process(u8 op, u8 *dest, u8 dest_len, u8 *src, u8 src_len)
{
    spect_op_init(op, src_len);

    // NOTE: in this function we rely on offsets are the same for any x25519 operation
#if  SPECT_INP_X25519_SC_ET_EH_EHPUB != SPECT_INP_X25519_SC_ET_SH_SLOT
  #error "SPECT_INP_X25519 constants differs, need to update code"
#endif 
#if  SPECT_OUT_X25519_KPAIR_GEN_ETPUB!= SPECT_OUT_X25519_SC_ET_EH_R1 \
  || SPECT_OUT_X25519_SC_ET_EH_R1 != SPECT_OUT_X25519_SC_ET_SH_R2 \
  || SPECT_OUT_X25519_SC_ET_SH_R2 != SPECT_OUT_X25519_SC_ST_EH_R3
  #error "SPECT_OUT_X25519 constants differs, need to update code"
#endif

    spect_write_dram_in(SPECT_INP_X25519_SC_ET_EH_EHPUB, src, src_len);
    if (_spect_task() != TS_TRUE)
    {
        return TS_FALSE;
    }
    spect_read_dram_out(dest, SPECT_OUT_X25519_SC_ET_EH_R1, dest_len);
    return TS_TRUE;
}

ts_bool tls_generate_key_pair(u8 e_tpub[SPECT_KEY_SIZE])
{
    return (_spect_x25519_process(SPECT_OP_ID_X25519_KPAIR_GEN, e_tpub, SPECT_KEY_SIZE, NULL, 0));
}

ts_bool tls_compute_x25519_sc_et_eh(u8 r1[SPECT_KEY_SIZE], u8 e_hpub[SPECT_KEY_SIZE])
{
    // LOG_DUMP("pub", e_hpub, SPECT_KEY_SIZE);
    return (_spect_x25519_process(SPECT_OP_ID_X25519_SC_ET_EH, r1, SPECT_KEY_SIZE, e_hpub, SPECT_KEY_SIZE));
}

ts_bool tls_compute_x25519_sc_et_sh(u8 r2[SPECT_KEY_SIZE], u8 key_slot)
{
    return (_spect_x25519_process(SPECT_OP_ID_X25519_SC_ET_SH, r2, SPECT_KEY_SIZE, &key_slot, 1));
}

ts_bool tls_compute_x25519_sc_st_eh(u8 r3[SPECT_KEY_SIZE])
{
    return (_spect_x25519_process(SPECT_OP_ID_X25519_SC_ST_EH, r3, SPECT_KEY_SIZE, NULL, 0));
}

ts_bool tls_cpb_ecdsa_sign(u32 nonce, u8 hash[SCB_HASH_SIZE])
{
    spect_write_dram_in(SPECT_INP_ECDSA_SIGN_SCH, hash, SCB_HASH_SIZE);
    spect_write_dram_in(SPECT_INP_ECDSA_SIGN_SCN, (u8 *)&nonce, sizeof(nonce));

    puf_wakeup();
    ts_bool result = spect_cpb_op_task(SPECT_OP_ID_ECDSA_SIGN, SCB_HASH_SIZE + sizeof(nonce));
    puf_suspend();

    return (result);
}


#define CHECK(x) if ((x) != TS_TRUE) return TS_FALSE;

static inline TS_CHECK_RETVAL ts_bool _eddsa_set_context(u32 nonce, u8 *hash)
{
    spect_write_dram_in(SPECT_INP_EDDSA_SET_CONTEXT_SCH, hash, SCB_HASH_SIZE);
    spect_write_dram_in(SPECT_INP_EDDSA_SET_CONTEXT_SCN, (u8 *)&nonce, sizeof(nonce));
    CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_SET_CONTEXT, 1));
    // init nonce
    CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_NONCE_INIT, 0));
    return TS_TRUE;
}

ts_bool tls_cpb_eddsa_sign(u8 *ciphertext, size_t ciphertext_len, u32 nonce, u8 hash[SCB_HASH_SIZE])
{
    u8 *p = ciphertext;
    size_t l = ciphertext_len;

    // first 16B contains slot needed for SPECT_OP_ID_EDDSA_SET_CONTEXT
  #define DATA_OFFSET 16
    scb_enc_dec_init(SCB_DECRYPT);
    scb_decrypt_data(NULL, p, DATA_OFFSET);
    l -= DATA_OFFSET;
    p += DATA_OFFSET;

    // Setting context and loading keys
    puf_wakeup();
    ts_bool result = _eddsa_set_context(nonce, hash);
    // puf needed only for setup, its done, we can suspend it
    puf_suspend();

    CHECK(result);

    while (l > CPB_COMMAND_BUFFER_SIZE)
    {   
        scb_decrypt_data(NULL, p, CPB_COMMAND_BUFFER_SIZE);
        CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_NONCE_UPDATE, CPB_COMMAND_BUFFER_SIZE));
        l -= CPB_COMMAND_BUFFER_SIZE;
        p += CPB_COMMAND_BUFFER_SIZE;
    }
    scb_decrypt_data(NULL, p, l);
    CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_NONCE_FINISH, l));
    CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_R_PART, 0));

    // second round of decryption
    p = ciphertext;
    l = ciphertext_len;

    scb_enc_dec_init(SCB_DECRYPT);
    scb_decrypt_data(NULL, p, DATA_OFFSET);
    l -= DATA_OFFSET;
    p += DATA_OFFSET;

  #define FIRST_CHUNK_SIZE 64
  #define NEXT_CHUNK_SIZE 128

    if (l<FIRST_CHUNK_SIZE)
    {
        scb_decrypt_data(NULL, p, l);
        CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_E_AT_ONCE, l));
    }
    else 
    {
        scb_decrypt_data(NULL, p, FIRST_CHUNK_SIZE);
        CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_E_PREP, FIRST_CHUNK_SIZE));
        l -= FIRST_CHUNK_SIZE;
        p += FIRST_CHUNK_SIZE;

        while (l > NEXT_CHUNK_SIZE)
        {
            scb_decrypt_data(NULL, p, NEXT_CHUNK_SIZE);
            CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_E_UPDATE, NEXT_CHUNK_SIZE));
            l -= NEXT_CHUNK_SIZE;
            p += NEXT_CHUNK_SIZE;
        }
        scb_decrypt_data(NULL, p, l);
        CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_E_FINISH, l));
    }
    CHECK( spect_cpb_op_task(SPECT_OP_ID_EDDSA_FINISH, 0));

    // the computed signature is stored in CPB buffer, ready to encrypt
    return TS_TRUE;
}

#undef CHECK



