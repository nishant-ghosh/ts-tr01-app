/**
 * @file cmd_l3.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief L3 command processing module source file.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"

#include "api.h"
#include "log.h"
#include "msg.h"
#include "secchnl.h"
#include "spi.h"
#include "tls.h"
#include "cmd_l3.h"
#include "ts_l3.h"
#include "ui.h"
#include "cpb.h"
#include "session.h"
#include "util.h"


LOG_DEF("CMD3");

#define _CMD3_ERR_NO_DATA        2
#define _CMD3_ERR_READ_FAILED    3
#define _CMD3_ERR_DECRYPT_FAILED 4
#define _CMD3_ERR_EXEC_FAILED    5

static u32 _tx_len_req = 0;
static u32 _tx_len = 0;

/** @brief User command data length (to be executed). */
static u32 _rx_len_cmd = 0;
/** @brief Length including padding and TAG (to be received). */
static u32 _rx_len_all = 0;
/** @brief Already received part of _rx_len_all. */
static u32 _rx_len = 0;

/** @brief SPECT work in progress indicator. */
static bool _processing = false;

/** @brief Set once the result has been encrypted, so a deferred send does not
 *         re-run secchnl_encrypt() (which would double-encrypt the buffer). */
static bool _encrypted = false;

#define _L3_MIN_SIZE (1)
#define _L3_MAX_SIZE (SECCHNL_MAX_DATA_LEN)

/** @brief u16 */
#define _L3_SIZE_LEN (2)

static u32 _result_buffer[SECCHNL_MAX_DATA_LEN / sizeof(u32)];

ts_bool cmd_l3_init(void)
{
    return tls_init();
}


static void cmd_l3_setup(void)
{
    if (session_mode_cpb(secchnl_get_cmd()) == TS_TRUE)
    {
        secchnl_set_cpb_mode();
    }
}

static TS_CHECK_RETVAL ts_bool cmd_l3_exec(void)
{
#define CMD_L3_EXECUTE(name) \
    result = name((name##_output_t *)_result_buffer, (name##_input_t *)pdata, (ts_l3_len_t)len); \
    _Static_assert(sizeof(_result_buffer) >= sizeof(name##_output_t), "_result_buffer too small")

    static u32 cnt=0;
    u8 *pdata = secchnl_get_data_ptr();
    size_t len = secchnl_get_data_len();

    ts_l3_result_t result = TS_L3_RESULT_INVALID_CMD;

    if ((pdata == NULL) || (len == 0))
    {
        LOG_ERROR_NUM(_CMD3_ERR_NO_DATA);
        return TS_FALSE;
    }
    // LOG_DUMP("D", pdata, len);
    if (secchnl_access_ok() != TS_TRUE)
    {   // authorization failed, no access to this command
        LOG_DEBUG("L3 access failed, cmd: %d, len: %d ",  secchnl_get_cmd(), len);
        secchnl_result_code(secchnl_get_err_code());
        // return TS_TRUE to send response and dont close session
        return TS_TRUE;
    }
    LOG_DEBUG("L3 cmd %d: %x, len: %d", cnt++,  secchnl_get_cmd(), len);

    // Clear L3 result buffer so padding consists of zeros.
    memset(_result_buffer, 0, sizeof(_result_buffer));

    switch (secchnl_get_cmd())
    {
    case TS_L3_PING: // reply the same data
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ping);
        break;

    case TS_L3_PAIRING_KEY_WRITE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_pairing_key_write);
        break;

    case TS_L3_PAIRING_KEY_READ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_pairing_key_read);
        break;

    case TS_L3_PAIRING_KEY_INVALIDATE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_pairing_key_invalidate);
        break;

    case TS_L3_R_CONFIG_WRITE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_config_write);
        break;

    case TS_L3_R_CONFIG_READ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_config_read);
        break;

    case TS_L3_R_CONFIG_ERASE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_config_erase);
        break;

    case TS_L3_I_CONFIG_WRITE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_i_config_write);
        break;

    case TS_L3_I_CONFIG_READ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_i_config_read);
        break;

    case TS_L3_R_MEM_DATA_WRITE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_mem_data_write);
        break;

    case TS_L3_R_MEM_DATA_READ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_mem_data_read);
        break;

    case TS_L3_R_MEM_DATA_ERASE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_r_mem_data_erase);
        break;

    case TS_L3_RANDOM_VALUE_GET:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_random_value_get);
        break;

    case TS_L3_ECC_KEY_GENERATE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ecc_key_generate);
        break;

    case TS_L3_ECC_KEY_STORE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ecc_key_store);
        break;

    case TS_L3_ECC_KEY_READ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ecc_key_read);
        break;

    case TS_L3_ECC_KEY_ERASE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ecc_key_erase);
        break;

    case TS_L3_ECDSA_SIGN:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_ecdsa_sign);
        break;

    case TS_L3_EDDSA_SIGN:
        // this is special command, it must be processed using step by step decryption
        result = ts_l3_eddsa_sign_raw(pdata, (ts_l3_len_t)len);
        break;

    case TS_L3_MCOUNTER_INIT:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_mcounter_init);
        break;

    case TS_L3_MCOUNTER_UPDATE:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_mcounter_update);
        break;

    case TS_L3_MCOUNTER_GET:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_mcounter_get);
        break;

    case TS_L3_MAC_AND_DESTROY:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L3 protocol overlay; handler validates len before field access.
        CMD_L3_EXECUTE(ts_l3_mac_and_destroy);
        break;

    default:
        break;
    }
    // clear possible sensitive data in buffer
    cmd_l3_erase();

    if (result == TS_L3_RESULT_INVALID_LENGTH)
    {   // invalid command usage cause session close
        // NOTE: we cant simply return error code (i.e. in case SPECT task)
        //       because CPB takes the result from appropriate buffer due to successful authorization
        return (TS_FALSE);
    }
    secchnl_result_code((u8)result);
    return (TS_TRUE);
#undef CMD_L3_EXECUTE
}

static TS_CHECK_RETVAL ts_bool cmd_l3_done(void)
{
    // currently all supported commands are processed online
    return (TS_TRUE);
}

void cmd_l3_reset(void)
{
    _tx_len_req = 0;
    _tx_len = 0;

    _rx_len_cmd = 0;
    _rx_len_all = 0;
    _rx_len = 0;
    _processing = false;
    _encrypted = false;
    // the result stream (if any) is finished/aborted - clear the UI stream flag
    ui_set_stream_active(TS_FALSE);
    // cpb_result_reset();
}

void cmd_l3_erase(void)
{
    memerase_safe(_result_buffer, sizeof(_result_buffer));
}

ts_l2_result_t cmd_l3_rx(u8 *data, size_t len)
{
    if (session_ready() != TS_TRUE)
    {
        return (TS_RESULT_CODE(TS_L2_RESP_NO_SESSION));
    }
    if (len < TS_L3_PADDING_SIZE)
    {
        return TS_RESULT_FAILED; // no any data, at least one byte required
    }
    if (_rx_len_all == 0)
    {   // first part of data, read u16 CMD_SIZE
        if (len < (_L3_SIZE_LEN + TS_L3_PADDING_SIZE))
        {
            return TS_RESULT_FAILED; // at least 1 block of data in first part
        }
        _rx_len_cmd = (data[0] + (data[1] << 8)); // 16bit data size
        data+=_L3_SIZE_LEN;
        len-=_L3_SIZE_LEN;

        if ((_rx_len_cmd < _L3_MIN_SIZE) || (_rx_len_cmd > _L3_MAX_SIZE))
        {
            return TS_RESULT_FAILED;
        }
        // update length with padding
        _rx_len_all = TS_L3_PAD_LEN(_rx_len_cmd);
        _rx_len_all += TS_L3_TAG_SIZE; // TAG is not included in CMD_SIZE

        if (secchnl_init(_rx_len_all) != TS_TRUE)
        {
            return TS_RESULT_FAILED;
        }
        _rx_len = 0;
        // continue to store first part of data
    }
    LOG_DEBUG("len %d/%d", _rx_len+len, _rx_len_all);

    if ((_rx_len + len) > _rx_len_all)
    {
        return TS_RESULT_FAILED;
    }
    if (secchnl_write(data, _rx_len, len) != TS_TRUE)
    {
        return TS_RESULT_FAILED;
    }
    _rx_len += len;
    return TS_RESULT_OK;
}

ts_bool cmd_l3_idle(void)
{
    return ((_processing == true) ? TS_FALSE : TS_TRUE);
}

ts_bool cmd_l3_rx_done(void)
{
    if (_rx_len_all == 0)
    {
        return TS_FALSE; // rx idle
    }
    if (_rx_len == _rx_len_all)
    {
        return TS_TRUE; // we have received all data
    }
    return TS_FALSE; // some data missing
}

static TS_CHECK_RETVAL ts_bool _send_response(void)
{
    msg_t response;
    u8 chunk_size = TS_L3_CHUNK_SIZE;
    ts_bool result = TS_FALSE; // TS_TRUE == all done

    msg_clear(&response); // ensure cleared data (i.e. padding)

    response.hdr = TS_L2_RESP_RES_CONT;

    u8 *p = response.data;

    if (_tx_len_req == 0)
    {   // first part of response
        _tx_len_req = secchnl_result_len();
        _tx_len = 0;

        OS_ASSERT(_tx_len_req >= SCB_TAG_SIZE);

        // place RES_SIZE part which is without TAG
        size_t size = _tx_len_req - SCB_TAG_SIZE;
        memcpy(p, &size, _L3_SIZE_LEN);
        p += _L3_SIZE_LEN;
        response.len = _L3_SIZE_LEN;
        // update chunk_size to include the size field
        chunk_size -= _L3_SIZE_LEN;
    }

    size_t l = _tx_len_req - _tx_len; // how much data missing to read

    // limit to max chunk size
    if (l > chunk_size)
    {
        l = chunk_size;
    }

    LOG_INFO("TX: %d/%d, l=%d", _tx_len, _tx_len_req, l);

    if (secchnl_result_read(p, _tx_len, l) != TS_TRUE)
    {
        LOG_ERROR_NUM(_CMD3_ERR_READ_FAILED);
        cmd_l3_reset();
        secchnl_done();
        return TS_FALSE;
    }
    // update already sent bytes count
    _tx_len += l;

    response.len += l;

    if (_tx_len == _tx_len_req)
    {   // all response data read
        response.hdr = TS_L2_RESP_CMD_DONE;
        // TAG is already part of data

        // last part of response prepared
        result = TS_TRUE;
    }

    // _tx_len above has already advanced past this chunk, so a frame msg_tx_send() cannot
    // queue would leave the cursor ahead of what the RESEND_REQ buffers hold and a later
    // RESEND_REQ would replay a chunk the host already has. response.len is bounded by
    // TS_L3_CHUNK_SIZE, so this is unreachable; assert here, at the layer owning the cursor,
    // rather than in the TX driver, which the alarm path itself has to use.
    OS_ASSERT(response.len <= TS_L2_MAX_LEN_DATA);
    ui_response_async(&response);
    return result;
}

static void _send_l2_response(u8 resp_code)
{
    msg_t response;

    msg_clear(&response);
    response.hdr = resp_code;
    ui_response_async(&response);
}

void cmd_l3_task(void)
{
    if (cmd_l3_rx_done() != TS_TRUE)
    {
        return;  // no L3 complete frame received
    }
    if (_processing != true)
    {   // processing not yet started, try to execute now
        if (secchnl_detect_access() != TS_TRUE)
        {
            _send_l2_response(secchnl_get_err_code());
            session_close();
            return;
        }
        // do some pre-decrypt setup (i.e. select destination memory)
        cmd_l3_setup();

        // try decrypt all data
        if (secchnl_decrypt() != TS_TRUE)
        {
            LOG_ERROR_NUM(_CMD3_ERR_DECRYPT_FAILED);
            _send_l2_response(secchnl_get_err_code());
            session_close();
            return;
        }
        if (cmd_l3_exec() != TS_TRUE)
        {
            LOG_ERROR_NUM(_CMD3_ERR_EXEC_FAILED);
            _send_l2_response(TS_L2_RESP_GEN_ERR);
            session_close();
            return;
        }
        _processing = true;
    }

    if (msg_tx_is_idle() != TS_TRUE)
    {
        return; // waiting for master to read previous response
    }
    if (msg_rx_idle() != TS_TRUE)
    {
        return; // some new L2 communication, wait with L3 response
    }
    if (spi_idle() != TS_TRUE)
    {
        return; // wait until CS inactive (CSN up)
    }
    if (cmd_l3_done() == TS_TRUE)
    {
        if ((_tx_len_req == 0) && (_encrypted == false))
        {   // TX not in progress, first part of data
            // encrypt now (slow for large results; a RESEND_REQ may arrive during this)
            
            // NOTE: cmd_l3_exec() guarantees a result length of 1..SECCHNL_MAX_DATA_LEN,
            // so a failure here means the length got corrupted - treat it as a fault
            // and alarm instead of reporting an L2 error (no retry oracle).
            // Do not turn this into OS_SANITY, it would drop the encryption itself.
            OS_ASSERT(secchnl_encrypt() == TS_TRUE);
            // encrypt exactly once, even if the send below is deferred - otherwise a
            // later pass would re-enter this branch and double-encrypt (second GCM tag)
            _encrypted = true;

            // The response is ciphertext in the secure channel buffer now and every
            // chunk (a RESEND_REQ included) is served from there, so the peripheral
            // memories it was built from can go. This is the earliest safe point: a
            // result delivered through the CPB result mailbox (see secchnl_cpb_result())
            // is read out of it by the encryption above, not before.
            session_clear();
        }

        // A new L2 request (e.g. RESEND_REQ) may have started during encryption, or
        // after the idle guards at the top of this function. Re-check as late as
        // possible so the next result chunk is not committed while a request is in
        // flight (the RX ISR will have cleared/owned the response queue).
        if (msg_rx_idle() != TS_TRUE)
        {
            return;
        }
        if (spi_idle() != TS_TRUE)
        {
            return;
        }

        if (ui_response_async_blocked() == TS_TRUE)
        {
            return;
        }
        // If a RESEND_REQ was just served, defer this chunk by one pass so the pull
        // of the re-sent chunk never triggers an immediate advance to the next one.
        if (ui_resend_served() == TS_TRUE)
        {
            return;
        }
        if (_send_response() == TS_TRUE)
        {
            LOG_INFO("sent");
            cmd_l3_reset();
            secchnl_done();
        }
        else
        {   // more chunks remain - mark the stream active so a RESEND_REQ arms the
            // async-retry block and defers the next-chunk commit
            ui_set_stream_active(TS_TRUE);
        }
    }
}
