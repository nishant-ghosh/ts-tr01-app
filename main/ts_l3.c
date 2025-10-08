/**
 * @file ts_l3.c
 * @author Tropic Square
 * @brief Communication layer L3 request / response processing
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"

#include "api.h"
#include "secchnl.h"
#include "ts_l3.h"
#include "mcounter.h"
#include "log.h"
#include "ptrng.h"
#include "macandd.h"
#include "flash.h"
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

#define _LOG_DEBUG(...) LOG_DEBUG(__VA_ARGS__)

#define _UNUSED(X) (void)X

#define _NOT_IMPLEMENTED _UNUSED(output); _UNUSED(input); _UNUSED(input_len);return (TS_L3_RESULT_FAILED)

#define OFFSET_OF_MEMBER(s, m) ((size_t)(&(((s*)0)->m)))
#define _R_MEM_FLASH_ADDRESS(slot) (LAYOUT_FLASH_ADDR_USER_DATA + ((slot) << 9))
#define _R_MEM_DATA_OFFSET OFFSET_OF_MEMBER(ts_l3_r_mem_data_write_input_t, data)

static ts_bool _co_address_valid(u16 address)
{
    if ((address & 0x3) // not u32 aligned
     || (address >= FLASH_SECTOR_SIZE))
    {
        return TS_FALSE;
    }
    // NOTE: we let access to whole CO space including undefined addresses
    return TS_TRUE;
}

static u32 _co_read_i_config_word(u32 address)
{
    // Merge 4x u32 words to one u32
    u32 addr = LAYOUT_OTP_ADDR_I_CONFIG + (address << 2);

    union {
        u32 w;
        u8 b[4];
    } u;

    u.b[0] = otp_read_bit_field(addr + (0 * 4));
    u.b[1] = otp_read_bit_field(addr + (1 * 4));
    u.b[2] = otp_read_bit_field(addr + (2 * 4));
    u.b[3] = otp_read_bit_field(addr + (3 * 4));

    return u.w;
}

static void _co_write_i_config_word(u32 address, u32 bit)
{   // in OTP we have 4x u32 for one u32 value (split to 8 config bits per word)
    OS_ASSERT(bit < 32);
    OS_ASSERT(address < 512);

    address = ((address + (bit >> 3)) << 2);

    bit &= 0x7; // mask 3 bits (select nibble 0..7)
    u32 value = ~(0xF << (bit << 2)); // select corresponding nibbles as 0b0000
    otp_write_word(LAYOUT_OTP_ADDR_I_CONFIG + address, value);
}

static void _rng_read(u8 *dest, size_t n)
{
    ptrng_wakeup(PTRNG1);
    ptrng_read(PTRNG1, dest, n);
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
    secchnl_result_data((u8 *)input, input_len);
    return TS_L3_RESULT_OK;
}


ts_l3_result_t ts_l3_pairing_key_write(ts_l3_pairing_key_write_output_t *output, ts_l3_pairing_key_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->slot >= LAYOUT_OTP_S_H_PUB_SLOTS)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    if (pairing_key_state(input->slot) != TS_L3_RESULT_PAIRING_KEY_EMPTY)
    {
        return TS_L3_RESULT_FAILED;
    }
    pairing_key_write(input->slot, input->s_hipub);
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_pairing_key_read(ts_l3_pairing_key_read_output_t *output, ts_l3_pairing_key_read_input_t *input, ts_l3_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->slot >= LAYOUT_OTP_S_H_PUB_SLOTS)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    u8 result = pairing_key_state(input->slot);
    if (result != TS_L3_RESULT_OK)
    {
        return result;
    }
    pairing_key_read(output->s_hipub, input->slot);

    secchnl_result_data((u8 *)output, sizeof(*output));
    return TS_L3_RESULT_OK;
}

ts_l3_result_t ts_l3_pairing_key_invalidate(ts_l3_pairing_key_invalidate_output_t *output, ts_l3_pairing_key_invalidate_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    if (input_len != sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    if (input->slot >= LAYOUT_OTP_S_H_PUB_SLOTS)
    {
        return TS_L3_RESULT_INVALID_PARAMETER;
    }
    switch (pairing_key_state(input->slot))
    {
    case TS_L3_RESULT_PAIRING_KEY_INVALID:
        return TS_L3_RESULT_OK; // already invalidated
    case TS_L3_RESULT_PAIRING_KEY_EMPTY:
        return TS_L3_RESULT_FAILED; // slot is empty, refuse to invalidate
    default:
        break;
    }

    pairing_key_invalidate(input->slot);
    return TS_L3_RESULT_OK;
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
    if (flash_safe_write_word(LAYOUT_FLASH_ADDR_R_CONFIG + input->address, input->value) != TS_TRUE)
    {
        return TS_L3_RESULT_FAILED;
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
    secchnl_result_data((u8 *)output, sizeof(*output));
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
    _co_write_i_config_word(input->address, input->bit_index);
    return TS_L3_RESULT_OK;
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
    output->value = _co_read_i_config_word(input->address);
    secchnl_result_data((u8 *)output, sizeof(*output));
    return TS_L3_RESULT_OK;
}


ts_l3_result_t ts_l3_r_mem_data_write(ts_l3_r_mem_data_write_output_t *output, ts_l3_r_mem_data_write_input_t *input, ts_l3_len_t input_len)
{
    _UNUSED(output);
    ts_bool result;
    u8 nonce[FLASH_NONCE_SIZE];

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
        return TS_L3_RESULT_WRITE_FAIL;
    }
    // setup nonce
    // NOTE: we may set anything, because nonce is stored in sector data
    _rng_read(nonce, sizeof(nonce));

    puf_wakeup();
    result = flash_write_sector_enc(_R_MEM_FLASH_ADDRESS(input->udata_slot), input->data, input_len-_R_MEM_DATA_OFFSET, nonce);
    puf_suspend();

    // NOTE: we dont handle TS_L3_RESULT_SLOT_EXPIRED, there no way how to do that
    return ((result == TS_TRUE) ? TS_L3_RESULT_OK : TS_L3_RESULT_WRITE_FAIL);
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

    flash_flush_rambuf();

    puf_wakeup();
    size_t len = flash_read_sector_enc(output->data, _R_MEM_FLASH_ADDRESS(input->udata_slot));
    // NOTE: zero length is valid number, it means empty slot
    puf_suspend();

    OS_ASSERT(len<=sizeof(output->data));
    secchnl_result_data((u8 *)output, OFFSET_OF_MEMBER(typeof(*output), data) + len);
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

    secchnl_result_data((u8 *)output,  OFFSET_OF_MEMBER(typeof(*output), random_data) + n);
    return TS_L3_RESULT_OK;
}

static ts_bool _spect_ecc_task(u8 op, int size)
{
    ts_bool result;

    // for ECC operations we need to enable PUF and SPECT
    spect_wakeup();
    puf_wakeup();

    result = spect_cpb_op_task(op, size);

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
    if (l < OFFSET_OF_MEMBER(ts_l3_eddsa_sign_input_t, msg))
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
    switch (mcounter_get(&(output->mcounter_val), (mcounter_id_t)input->mcounter_index))
    {
    case MCOUNTER_OK:
        secchnl_result_data((u8 *)output, sizeof(*output));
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

    ts_bool result;

    if (input_len < sizeof(*input))
    {
        return TS_L3_RESULT_INVALID_LENGTH;
    }
    _LOG_DEBUG("macandd, l=%d", input_len);
    macandd_wakeup();

    puf_wakeup();
    result = macandd_exec();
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

