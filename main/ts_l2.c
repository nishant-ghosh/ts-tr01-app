/**
 * @file ts_l2.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o. s.r.o.
 * @brief Transaction Layer Security - L2 request / response processing
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"

#include "main.h"
#include "cfg.h"
#include "cmd_l3.h"
#include "otp.h"
#include "layout_otp.h"
#include "secchnl.h"
#include "session.h"
#include "ts_l2.h"
#include "ui.h"
#include "shm.h"
#include "pairing_key.h"
#include "spect.h"
#include "debug.h"

#define _UNUSED(X) (void)X

ts_l2_result_t ts_l2_get_info_req(ts_l2_get_info_req_output_t *output, ts_l2_get_info_req_input_t *input, ts_l2_len_t input_len)
{
    if (input_len != sizeof(*input))
    {
        return TS_RESULT_FAILED;
    }
    switch (input->object_id)
    {
    // X.509 chip certificate read from I-Memory (max length 512B).
    case TS_L2_GET_INFO_REQ_OBJECT_ID_X509_CERTIFICATE:
        // data split to 128B blocks
        #define _X509_BLOCK_SIZE 128
       
        if (input->block_index >= (LAYOUT_OTP_SIZE_X509_CERTIFICATE / _X509_BLOCK_SIZE))
        {
            break; // out of bounds
        }

        OS_ASSERT(sizeof(output->object) >= _X509_BLOCK_SIZE);

        // Read from OTP 0x00100 == LAYOUT_OTP_ADDR_X509_CERTIFICATE
        otp_read_data(output->object, LAYOUT_OTP_ADDR_X509_CERTIFICATE + (input->block_index << 7), _X509_BLOCK_SIZE);
        return _X509_BLOCK_SIZE;

    // Chip ID (Chip silicon revision, unique device ID, ROM FW version, ROM FW CRC) (max length 128B)
    case TS_L2_GET_INFO_REQ_OBJECT_ID_CHIP_ID:
        // read from OTP 0x01900 == LAYOUT_OTP_ADDR_CHIP_ID
        OS_ASSERT(sizeof(output->object) >= LAYOUT_OTP_SIZE_CHIP_ID);
        otp_read_data(output->object, LAYOUT_OTP_ADDR_CHIP_ID, LAYOUT_OTP_SIZE_CHIP_ID);
        return LAYOUT_OTP_SIZE_CHIP_ID;

    // RISCV ROM FW version (4 Bytes)
    case TS_L2_GET_INFO_REQ_OBJECT_ID_RISCV_FW_VERSION:
        {
        u32 ver = shm_read(SHM_CPU_FW_VERSION);
        memcpy(output->object, &ver, sizeof(ver));
        return (sizeof(ver));
        }
        break;

    // SPECT FW version (4 Bytes)
    case TS_L2_GET_INFO_REQ_OBJECT_ID_SPECT_FW_VERSION:
        {
        u32 ver = shm_read(SHM_SPECT_FW_VERSION);
        memcpy(output->object, &ver, sizeof(ver));
        return (sizeof(ver));
        }

    default:
        break;
    }
    return TS_RESULT_FAILED;
}

ts_l2_result_t ts_l2_handshake_req(ts_l2_handshake_req_output_t *output, ts_l2_handshake_req_input_t *input, ts_l2_len_t input_len)
{
    session_close();
    if (input_len != sizeof(*input))
    {
        return TS_RESULT_FAILED;
    }
    session_wakeup();
    spect_wakeup();
    
    if (pairing_key_state(input->pkey_index) != TS_L3_RESULT_OK)
    {
        return TS_RESULT_CODE(TS_L2_RESP_HSK_ERR);
    }

    if (secchnl_handshake(input->pkey_index, input->e_hpub) != TS_TRUE)
    {
        return TS_RESULT_CODE(TS_L2_RESP_HSK_ERR);
    }
    session_open(input->pkey_index);
    secchnl_get_tpub(output->e_tpub);
    secchnl_get_tag(output->t_tauth);
    
    spect_suspend();
    session_suspend();
    return (sizeof(*output));
}

ts_l2_result_t ts_l2_encrypted_cmd_req(ts_l2_encrypted_cmd_req_output_t *output, ts_l2_encrypted_cmd_req_input_t *input, ts_l2_len_t input_len)
{
    ts_l2_result_t ts_result;
    _UNUSED(output);
    
    if ((ts_result = cmd_l3_rx((u8 *)input, input_len)) != TS_RESULT_OK)
    {   // any error closes secure session
        session_close();
        return ts_result;
    }
    if (cmd_l3_rx_done() == TS_FALSE)
    {   // the L3 packet is not complete, we need more chunks
        return TS_RESULT_CODE(TS_L2_RESP_REQ_CONT);
    }
    return TS_RESULT_OK;
}

ts_l2_result_t ts_l2_resend_req(ts_l2_resend_req_output_t *output, ts_l2_resend_req_input_t *input, ts_l2_len_t input_len)
{
    _UNUSED(input);
    _UNUSED(output);
    if (input_len != 0)
    {
        return TS_RESULT_FAILED;
    }
    return (ui_resend() ? TS_RESULT_OK : TS_RESULT_FAILED);
}

ts_l2_result_t ts_l2_sleep_req(ts_l2_sleep_req_output_t *output, ts_l2_sleep_req_input_t *input, ts_l2_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_RESULT_FAILED;
    }
    switch (input->sleep_kind)
    {
    case TS_L2_SLEEP_REQ_SLEEP_KIND_SLEEP_MODE:
        if (cfg_get_bit(APPLICATION_CO_CFG_SLEEP_MODE_ADDR, APPLICATION_CO_CFG_SLEEP_MODE_SLEEP_MODE_EN_MASK) != TS_TRUE)
        {
            return TS_RESULT_CODE(TS_L2_RESP_DISABLED);
        }
        main_sleep_rq();
        break;
    
    // removed until WUD is fixed
    // case TS_L2_SLEEP_REQ_SLEEP_KIND_DEEP_SLEEP_MODE:
    //     if (cfg_get_bit(APPLICATION_CO_CFG_SLEEP_MODE_ADDR, BOOTLOADER_CO_CFG_SLEEP_MODE_DEEP_SLEEP_MODE_EN_MASK) != TS_TRUE)
    //         return TS_RESULT_CODE(TS_L2_RESP_DISABLED);

    //     main_deep_sleep_rq();
    //     break;

    default:
        return TS_RESULT_FAILED; // unhandled sleep mode
    }

    return TS_RESULT_OK;
}


ts_l2_result_t ts_l2_startup_req(ts_l2_startup_req_output_t *output, ts_l2_startup_req_input_t *input, ts_l2_len_t input_len)
{
    _UNUSED(output);

    if (input_len != sizeof(*input))
    {
        return TS_RESULT_FAILED;
    }
    switch (input->startup_id)
    {
    case TS_L2_STARTUP_REQ_STARTUP_ID_REBOOT:
        main_reboot_rq(SHM_STATE_COMMAND_REBOOT);
        break;

    case TS_L2_STARTUP_REQ_STARTUP_ID_MAINTENANCE_REBOOT:
        if (cfg_get_bit(BOOTLOADER_CO_CFG_START_UP_ADDR, BOOTLOADER_CO_CFG_START_UP_MAINTENANCE_ENA_MASK) != TS_TRUE)
        {   // disabled by configuration object
            return TS_RESULT_CODE(TS_L2_RESP_DISABLED);
        }
        main_reboot_rq(SHM_STATE_COMMAND_MAINTENANCE);
        break;

    default:
        return TS_RESULT_FAILED;
    }
    return TS_RESULT_OK;
}


ts_l2_result_t ts_l2_get_log_req(ts_l2_get_log_req_output_t *output,
                                 ts_l2_get_log_req_input_t *input, ts_l2_len_t input_len)
{
    _UNUSED(input);

    if (input_len != 0)
    {
        return TS_RESULT_FAILED;
    }
    size_t debug_size = debug_fetch(output->log_msg, TS_L2_MAX_LEN_DATA);
    return (ts_l2_result_t)debug_size;
}

ts_l2_result_t ts_l2_encrypted_session_abt_req(ts_l2_encrypted_session_abt_req_output_t *output, 
                                           ts_l2_encrypted_session_abt_req_input_t *input, ts_l2_len_t input_len)
{
    _UNUSED(input);
    _UNUSED(output);

    if (input_len != 0)
    {
        return TS_RESULT_FAILED;
    }
    session_close();
    return TS_RESULT_OK;
}
