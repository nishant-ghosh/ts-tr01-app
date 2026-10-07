/**
 * @file ts_l3.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Communication layer L3 request / response processing
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"

#include "secchnl.h"
#include "ts_l3.h"
#include "mcounter.h"
#include "log.h"
#include "ptrng.h"
#include "macandd.h"
#include "flash.h"
#include "iconfig.h"
#include "layout_flash_app.h"
#include "otp.h"
#include "layout_otp_app.h"
#include "tropic01_application_co.h"
#include "tls.h"
#include "spect.h"
#include "scb.h"
#include "cpb.h"
#include "puf.h"
#include "pairing_key.h"

LOG_DEF("L3");

#define _LOG_DEBUG(...) //  LOG_DEBUG(__VA_ARGS__)

#define _UNUSED(X) (void)X

#define _NOT_IMPLEMENTED _UNUSED(output); _UNUSED(input); _UNUSED(input_len);return (TS_L3_RESULT_FAILED)

#define _R_MEM_FLASH_ADDRESS(slot) (LAYOUT_FLASH_ADDR_USER_DATA + ((slot) << 9))
#define _R_MEM_DATA_OFFSET offsetof(ts_l3_r_mem_data_write_input_t, data)

static TS_CHECK_RETVAL ts_bool _co_address_valid(u16 address)
{
    if ((address & 0x3) // not u32 aligned
     || (address >= LAYOUT_FLASH_SIZE_R_CONFIG))
    {
        return TS_FALSE;
    }
    // NOTE: we let access to whole CO space including undefined addresses
    return TS_TRUE;
}

/**
 * @brief Wakes up PTRNG, reads `n` random bytes and suspends it.
 * @warning If reading from PTRNG fails, alarm is entered.
 * 
 * @param dest Buffer for random data
 * @param n Number of random bytes to read
 */
static void _rng_read(u8 *dest, size_t n)
{
    ptrng_wakeup(PTRNG1);
    OS_ASSERT(ptrng_read(PTRNG1, dest, n) == TS_TRUE);
    ptrng_suspend(PTRNG1);
}

ts_l3_result_t ts_l3_ping(ts_l3_ping_output_t *output, ts_l3_ping_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    _LOG_DEBUG("ping, l=%d", input_len);
    if (input_len > sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    // just return the same as input
    // The only failure mode is len > SECCHNL_MAX_DATA_LEN. input_len is bounded by
    // sizeof(*input) above, so the static assert rules the failure out at compile time.
    _Static_assert(sizeof(*input) <= SECCHNL_MAX_DATA_LEN, "ping input exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)input, input_len));
    return TS_L3_RESULT_OK;
}


ts_l3_result_t ts_l3_pairing_key_write(ts_l3_pairing_key_write_output_t *output, ts_l3_pairing_key_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }

    if (pairing_key_state(input->slot) != TS_L3_RESULT_SLOT_EMPTY)
    {
        return TS_L3_RESULT_FAILED;
    }
    return (pairing_key_write(input->slot, input->s_hipub) == TS_TRUE) ? TS_L3_RESULT_OK : TS_L3_RESULT_HARDWARE_FAIL;
}

ts_l3_result_t ts_l3_pairing_key_read(ts_l3_pairing_key_read_output_t *output, ts_l3_pairing_key_read_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }

    u8 result = pairing_key_state(input->slot);
    if (result != TS_L3_RESULT_OK)
    {
        return result;
    }
    pairing_key_read(output->s_hipub, input->slot);

    // The only failure mode is len > SECCHNL_MAX_DATA_LEN, ruled out at compile time.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)output, sizeof(*output)));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_pairing_key_invalidate(ts_l3_pairing_key_invalidate_output_t *output, ts_l3_pairing_key_invalidate_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }

    u8 pkey_state = pairing_key_state(input->slot);
    if (pkey_state == TS_L3_RESULT_SLOT_INVALID)
    {
        return TS_L3_RESULT_OK; // already invalidated
    }
    if (pkey_state != TS_L3_RESULT_OK)
    {   // empty slot, slot out of range, or anything else - refuse to invalidate
        return TS_L3_RESULT_FAILED;
    }

    return (pairing_key_invalidate(input->slot) == TS_TRUE) ? TS_L3_RESULT_OK : TS_L3_RESULT_HARDWARE_FAIL;
}

ts_l3_result_t ts_l3_r_config_write(ts_l3_r_config_write_output_t *output, ts_l3_r_config_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (_co_address_valid(input->address) != TS_TRUE)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    u32 address = LAYOUT_FLASH_ADDR_R_CONFIG + input->address;
    if (flash_read_word(address) != FLASH_EMPTY_VALUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    if (flash_safe_write_word(address, input->value) != TS_TRUE)
    {
        return TS_L3_RESULT_HARDWARE_FAIL;
    }
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_r_config_read(ts_l3_r_config_read_output_t *output, ts_l3_r_config_read_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (_co_address_valid(input->address) != TS_TRUE)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    output->value = flash_read_word(LAYOUT_FLASH_ADDR_R_CONFIG + input->address);
    // The only failure mode is len > SECCHNL_MAX_DATA_LEN, ruled out at compile time.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)output, sizeof(*output)));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_r_config_erase(ts_l3_r_config_erase_output_t *output, ts_l3_r_config_erase_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(input);
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    flash_erase_sector(LAYOUT_FLASH_ADDR_R_CONFIG);
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_i_config_write(ts_l3_i_config_write_output_t *output, ts_l3_i_config_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if ((_co_address_valid(input->address) != TS_TRUE)
      || (input->bit_index > 31))
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    return (iconfig_write_bit(input->address, input->bit_index) == TS_TRUE) ? TS_L3_RESULT_OK : TS_L3_RESULT_HARDWARE_FAIL;
}

ts_l3_result_t ts_l3_i_config_read(ts_l3_i_config_read_output_t *output, ts_l3_i_config_read_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (_co_address_valid(input->address) != TS_TRUE)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    output->value = iconfig_read_word(input->address);
    // The only failure mode is len > SECCHNL_MAX_DATA_LEN, ruled out at compile time.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)output, sizeof(*output)));
    return TS_L3_RESULT_OK;
}


ts_l3_result_t ts_l3_r_mem_data_write(ts_l3_r_mem_data_write_output_t *output, ts_l3_r_mem_data_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    u8 nonce[FLASH_NONCE_SIZE];

    // The largest payload this handler can pass to the driver is
    // sizeof(*input) - _R_MEM_DATA_OFFSET; the generated API header and the driver limit are
    // independent definitions, so tie them together at compile time rather than by hand.
    _Static_assert(sizeof(input->data) <= FLASH_MAX_ENCRYPTED_PAYLOAD,
                   "R_Mem write payload exceeds the encrypted-sector limit");

    if ((input_len > sizeof(*input)) || (input_len < (_R_MEM_DATA_OFFSET+1)))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->udata_slot >= (LAYOUT_FLASH_SIZE_USER_DATA >> 9))
    {
        return TS_L3_RESULT_INVALID_PARAMETER; // slot 0 ..511
    }
    _LOG_DEBUG("WR: %d", input->udata_slot);

    if (flash_verify_erased(_R_MEM_FLASH_ADDRESS(input->udata_slot)) != TS_TRUE)
    {
        return TS_L3_RESULT_SLOT_NOT_EMPTY;
    }
    // setup nonce
    // NOTE: we may set anything, because nonce is stored in sector data
    _rng_read(nonce, sizeof(nonce));

    puf_wakeup();
    ts_bool result = flash_write_sector_enc(_R_MEM_FLASH_ADDRESS(input->udata_slot), input->data, input_len-_R_MEM_DATA_OFFSET, nonce);
    puf_suspend();

    // NOTE: we dont handle TS_L3_RESULT_SLOT_EXPIRED, there is no way how to do that
    return ((result == TS_TRUE) ? TS_L3_RESULT_OK : TS_L3_RESULT_HARDWARE_FAIL);
}

ts_l3_result_t ts_l3_r_mem_data_read(ts_l3_r_mem_data_read_output_t *output, ts_l3_r_mem_data_read_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->udata_slot >= (LAYOUT_FLASH_SIZE_USER_DATA >> 9))
    {
        return TS_L3_RESULT_INVALID_PARAMETER; // slot 0 ..511
    }
    _LOG_DEBUG("RD: %d", input->udata_slot);

    // Mirror of the assert in ts_l3_r_mem_data_write(): this buffer is large enough for the
    // biggest payload a sector can hold, so flash_read_sector_enc() never has to truncate for
    // this caller and the length it returns is always the full stored payload.
    _Static_assert(sizeof(output->data) >= FLASH_MAX_ENCRYPTED_PAYLOAD,
                   "R_Mem read buffer smaller than the encrypted-sector limit");

    flash_flush_rambuf();

    puf_wakeup();
    size_t len = flash_read_sector_enc(output->data, sizeof(output->data), _R_MEM_FLASH_ADDRESS(input->udata_slot));
    // NOTE: zero length is valid number, it means empty slot
    puf_suspend();

    // flash_read_sector_enc() clamps its copy to the dest_size passed above, so 'len' cannot
    // exceed sizeof(output->data) - this OS_ASSERT is an FI backstop on a value crossing a
    // module boundary, not a bound the logic depends on.
    OS_ASSERT(len<=sizeof(output->data));
    // Given that clamp, the result length is at most offsetof(data) + sizeof(output->data)
    // == sizeof(*output), so this assert rules out the only failure mode of
    // secchnl_result_data() and is what justifies ignoring its return value.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)output, offsetof(typeof(*output), data) + len));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_r_mem_data_erase(ts_l3_r_mem_data_erase_output_t *output, ts_l3_r_mem_data_erase_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->udata_slot >= (LAYOUT_FLASH_SIZE_USER_DATA >> 9))
    {
        return TS_L3_RESULT_INVALID_PARAMETER; // slot 0 ..511
    }
    flash_erase_sector(_R_MEM_FLASH_ADDRESS(input->udata_slot));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_random_value_get(ts_l3_random_value_get_output_t *output, ts_l3_random_value_get_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    size_t n = input->n_bytes;

    if (n > sizeof(output->random_data))
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    _rng_read((u8 *)output->random_data, n);

    // The only failure mode is len > SECCHNL_MAX_DATA_LEN. The check of n above bounds the
    // result length by sizeof(*output), so the static assert rules it out at compile time.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    TS_IGNORE_RESULT(secchnl_result_data((u8 *)output,  offsetof(typeof(*output), random_data) + n));
    return TS_L3_RESULT_OK;
}

static TS_CHECK_RETVAL ts_bool _spect_ecc_task(u8 op, int size)
{
    // for ECC operations we need to enable PUF and SPECT
    spect_wakeup();
    puf_wakeup();

    ts_bool result = spect_cpb_op_task(op, size);

    puf_suspend();
    // NOTE: dont suspend SPECT here, we need to read result later 
    
    return (result);
}

static void _flash_set_rng_nonce(void)
{
    u8 nonce[FLASH_NONCE_SIZE];
    _rng_read(nonce, sizeof(nonce));
    flash_set_nonce(nonce);
}

ts_l3_result_t ts_l3_ecc_key_generate(ts_l3_ecc_key_generate_output_t *output, ts_l3_ecc_key_generate_input_t *input, ts_l3_len_t input_len)
{
    // I/O operations goes through CPB buffer (already prepared)
    _UNUSED(input);
    _UNUSED(output);
    ts_l3_result_t result = TS_L3_RESULT_OK;

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    _flash_set_rng_nonce();
    if (_spect_ecc_task(SPECT_OP_ID_ECC_KEY_GEN, sizeof(*input)) != TS_TRUE)
    {
        result = TS_L3_RESULT_FAILED;
    }
    return result;
}

ts_l3_result_t ts_l3_ecc_key_store(ts_l3_ecc_key_store_output_t *output, ts_l3_ecc_key_store_input_t *input, ts_l3_len_t input_len)
{
    // I/O operations goes through CPB buffer (already prepared)
    _UNUSED(input); 
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    _flash_set_rng_nonce();
    if (_spect_ecc_task(SPECT_OP_ID_ECC_KEY_STORE, sizeof(*input)) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_ecc_key_read(ts_l3_ecc_key_read_output_t *output, ts_l3_ecc_key_read_input_t *input, ts_l3_len_t input_len)
{
    // I/O operations goes through CPB buffer (already prepared)
    _UNUSED(input);
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (_spect_ecc_task(SPECT_OP_ID_ECC_KEY_READ, sizeof(*input) ) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    // use data prepared in CPB buffer
    secchnl_cpb_result(spect_result_size());
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_ecc_key_erase(ts_l3_ecc_key_erase_output_t *output, ts_l3_ecc_key_erase_input_t *input, ts_l3_len_t input_len)
{
    // I/O operations goes through CPB buffer (already prepared)
    _UNUSED(input);
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    spect_wakeup();
    if (spect_cpb_op_task(SPECT_OP_ID_ECC_KEY_ERASE, sizeof(*input)) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_ecdsa_sign(ts_l3_ecdsa_sign_output_t *output, ts_l3_ecdsa_sign_input_t *input, ts_l3_len_t input_len)
{
    // I/O operations goes through CPB buffer (already prepared)
    _UNUSED(input);
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    spect_wakeup();
    if (tls_cpb_ecdsa_sign(secchnl_get_nonce(), secchnl_get_hash_ptr()) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    // use data prepared in CPB buffer
    secchnl_cpb_result(spect_result_size());
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_eddsa_sign_raw(u8 *ciphertext, ts_l3_len_t ciphertext_len)
{   // NOTE: in this function we have encrypted data as input
    ts_l3_len_t l = ciphertext_len;

    // NOTE: Message length of 0 bytes is also valid
    if (l < offsetof(ts_l3_eddsa_sign_input_t, msg))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    spect_wakeup();
    if (tls_cpb_eddsa_sign(ciphertext, l, secchnl_get_nonce(), secchnl_get_hash_ptr()) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    // use data prepared in CPB buffer
    secchnl_cpb_result(sizeof(ts_l3_eddsa_sign_output_t));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_mcounter_init(ts_l3_mcounter_init_output_t *output, ts_l3_mcounter_init_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    // Defence in depth - this should be unreachable. The CPB checks the index at its full
    // u16 width before the command is handed over to FW and answers UNAUTHORIZED if it is
    // out of range. The check is kept because mcounter_id_t is u8: should the command ever
    // reach us unchecked, the cast below would truncate and e.g. 0x0100 would silently
    // address counter 0 instead of being rejected.
    if (input->mcounter_index > MCOUNTER_ID_MAX)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    if (mcounter_init((mcounter_id_t)input->mcounter_index,  input->mcounter_val) != MCOUNTER_OK)
    {
        return TS_L3_RESULT_FAILED;
    }
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_mcounter_update(ts_l3_mcounter_update_output_t *output, ts_l3_mcounter_update_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    // Defence in depth - this should be unreachable. The CPB checks the index at its full
    // u16 width before the command is handed over to FW and answers UNAUTHORIZED if it is
    // out of range. The check is kept because mcounter_id_t is u8: should the command ever
    // reach us unchecked, the cast below would truncate and e.g. 0x0100 would silently
    // address counter 0 instead of being rejected.
    if (input->mcounter_index > MCOUNTER_ID_MAX)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    switch (mcounter_update((mcounter_id_t)input->mcounter_index))
    {
    case MCOUNTER_OK:
        return TS_L3_RESULT_OK;
    case MCOUNTER_UPDATE_ERR:
        return TS_L3_RESULT_UPDATE_ERR;
    case MCOUNTER_COUNTER_INVALID:
        return TS_L3_RESULT_COUNTER_INVALID;
    case MCOUNTER_FAILED:
    default:
        break;
    }
    return TS_L3_RESULT_FAILED;
}

ts_l3_result_t ts_l3_mcounter_get(ts_l3_mcounter_get_output_t *output, ts_l3_mcounter_get_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    // Defence in depth - this should be unreachable. The CPB checks the index at its full
    // u16 width before the command is handed over to FW and answers UNAUTHORIZED if it is
    // out of range. The check is kept because mcounter_id_t is u8: should the command ever
    // reach us unchecked, the cast below would truncate and e.g. 0x0100 would silently
    // address counter 0 instead of being rejected.
    if (input->mcounter_index > MCOUNTER_ID_MAX)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    // The only failure mode of secchnl_result_data() below is len > SECCHNL_MAX_DATA_LEN,
    // ruled out at compile time. Declared here, a label cannot be followed by a declaration.
    _Static_assert(sizeof(*output) <= SECCHNL_MAX_DATA_LEN, "output exceeds L3 data buffer");
    switch (mcounter_get((u8 *)&(output->mcounter_val), (mcounter_id_t)input->mcounter_index))
    {
    case MCOUNTER_OK:
        TS_IGNORE_RESULT(secchnl_result_data((u8 *)output, sizeof(*output)));
        return TS_L3_RESULT_OK;
    case MCOUNTER_COUNTER_INVALID:
        return TS_L3_RESULT_COUNTER_INVALID;
    case MCOUNTER_FAILED:
    case MCOUNTER_UPDATE_ERR:
    default:
        break;
    }
    return TS_L3_RESULT_FAILED;
}

ts_l3_result_t ts_l3_mac_and_destroy(ts_l3_mac_and_destroy_output_t *output, ts_l3_mac_and_destroy_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(input); // input is here unused, because data already prepared in CPB buffer
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    _LOG_DEBUG("macandd, l=%d", input_len);
    macandd_wakeup();

    puf_wakeup();
    ts_bool result = macandd_exec();
    macandd_suspend();
    puf_suspend();

    if (result != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
    }
    
    // use data prepared in CPB buffer
    secchnl_cpb_result(sizeof(*output));
    return TS_L3_RESULT_OK;
}

