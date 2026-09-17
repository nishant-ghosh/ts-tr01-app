/**
 * @file session.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Session control source file 
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "session.h"
#include "api.h"
#include "os.h"
#include "tropic01_application_co.h"
#include "cfg.h"
#include "cpb.h"
#include "edb.h"
#include "kdb.h"
#include "macandd.h"
#include "scb.h"
#include "spect.h"
#include "cmd_l3.h"
#include "flash.h"
#include "secchnl.h"
#include "mbist.h"
#include "util.h"
#include "soc_ctrl.h"

#include "log.h"
LOG_DEF("SESS");

#define _SESSION_CLOSE_ERR_MBIST_ERASE 1
#define _SESSION_ERASE_ERR_MBIST_ERASE 2
#define _SESSION_CLEAR_ERR_MBIST_ERASE 3

#define _SESSIONS_MAX (4)


typedef struct {
    u32 cmd:8;
    u32 dcoix:4; /**< DCOIX 0 - CPU, 1 - MACANDD, 2 - SPECT */
    u32 dlsb:4;
    u32 valid_bytes:4; /**< number of valid bytes in UAP word (1..4) */
    u32 co_offset:12;
} __PACK session_setup_t;

#define _NO_DLSB 0xf

static const session_setup_t SESSION_SETUP[] = {
    {TS_L3_PING,              0, _NO_DLSB, 1, APPLICATION_CO_CFG_UAP_PING_ADDR},
    {TS_L3_PAIRING_KEY_WRITE, 0,        0, 4, APPLICATION_CO_CFG_UAP_PAIRING_KEY_WRITE_ADDR},
    {TS_L3_PAIRING_KEY_READ,  0,        0, 4, APPLICATION_CO_CFG_UAP_PAIRING_KEY_READ_ADDR},
    {TS_L3_PAIRING_KEY_INVALIDATE, 0,   0, 4, APPLICATION_CO_CFG_UAP_PAIRING_KEY_INVALIDATE_ADDR},
    {TS_L3_R_CONFIG_WRITE,    0,        9, 1, APPLICATION_CO_CFG_UAP_R_CONFIG_WRITE_ERASE_ADDR},
    {TS_L3_R_CONFIG_READ,     0,        8, 2, APPLICATION_CO_CFG_UAP_R_CONFIG_READ_ADDR},
    {TS_L3_R_CONFIG_ERASE,    0, _NO_DLSB, 1, APPLICATION_CO_CFG_UAP_R_CONFIG_WRITE_ERASE_ADDR},
    {TS_L3_I_CONFIG_WRITE,    0,        8, 2, APPLICATION_CO_CFG_UAP_I_CONFIG_WRITE_ADDR},
    {TS_L3_I_CONFIG_READ,     0,        8, 2, APPLICATION_CO_CFG_UAP_I_CONFIG_READ_ADDR},
    {TS_L3_R_MEM_DATA_WRITE,  0,        7, 4, APPLICATION_CO_CFG_UAP_R_MEM_DATA_WRITE_ADDR},
    {TS_L3_R_MEM_DATA_READ,   0,        7, 4, APPLICATION_CO_CFG_UAP_R_MEM_DATA_READ_ADDR},
    {TS_L3_R_MEM_DATA_ERASE,  0,        7, 4, APPLICATION_CO_CFG_UAP_R_MEM_DATA_ERASE_ADDR},
    {TS_L3_RANDOM_VALUE_GET,  0, _NO_DLSB, 1, APPLICATION_CO_CFG_UAP_RANDOM_VALUE_GET_ADDR},
    {TS_L3_ECC_KEY_GENERATE,  2,        3, 4, APPLICATION_CO_CFG_UAP_ECC_KEY_GENERATE_ADDR},
    {TS_L3_ECC_KEY_STORE,     2,        3, 4, APPLICATION_CO_CFG_UAP_ECC_KEY_STORE_ADDR},
    {TS_L3_ECC_KEY_READ,      2,        3, 4, APPLICATION_CO_CFG_UAP_ECC_KEY_READ_ADDR},
    {TS_L3_ECC_KEY_ERASE,     2,        3, 4, APPLICATION_CO_CFG_UAP_ECC_KEY_ERASE_ADDR},
    {TS_L3_ECDSA_SIGN,        2,        3, 4, APPLICATION_CO_CFG_UAP_ECDSA_SIGN_ADDR},
    {TS_L3_EDDSA_SIGN,        2,        3, 4, APPLICATION_CO_CFG_UAP_EDDSA_SIGN_ADDR},
    {TS_L3_MCOUNTER_INIT,     0,        2, 4, APPLICATION_CO_CFG_UAP_MCOUNTER_INIT_ADDR},
    {TS_L3_MCOUNTER_UPDATE,   0,        2, 4, APPLICATION_CO_CFG_UAP_MCOUNTER_UPDATE_ADDR},
    {TS_L3_MCOUNTER_GET,      0,        2, 4, APPLICATION_CO_CFG_UAP_MCOUNTER_GET_ADDR},
    {TS_L3_MAC_AND_DESTROY,   1,        5, 4, APPLICATION_CO_CFG_UAP_MAC_AND_DESTROY_ADDR},
    {0,0,0,0,0}
};

// the table is programmed into the descriptor memory one entry per descriptor,
// the last entry is the terminator and is not programmed
_Static_assert(sizeof(SESSION_SETUP) / sizeof(SESSION_SETUP[0]) <= CPB_NUM_DESCRIPTORS + 1,
               "SESSION_SETUP does not fit into the CPB descriptor memory");

static ts_bool _session_ready;

void session_init(void)
{
    _session_ready = TS_FALSE;
}

void session_update_privileges(u8 session_id)
{
    OS_ASSERT(session_id < _SESSIONS_MAX);

    cpb_wakeup();

    // The table below fills only the first descriptors, so clear the whole descriptor
    // memory first - the rest has to be all zeros, which the privilege check never matches.
    cpb_clear_descriptors();

    for (int descriptor_index = 0;  ; descriptor_index++)
    {
        const session_setup_t *ss = &SESSION_SETUP[descriptor_index];
        if (ss->cmd == 0)
        {   // end of table
            break;
        }

        u32 value = cfg_read_word(ss->co_offset);
        u32 dmask = 0;
        // mask out non existent bytes
        if (ss->valid_bytes < 4)
        {
            value &= ~(UINT32_MAX << (ss->valid_bytes << 3));
        }

        // Transform value from CFG_UAP_ format to CPB format
        value = (value >> session_id);
        
        if (ss->dlsb == _NO_DLSB)
        {   // simple command which does not use regions
            if (value & 0x01)
            {
                dmask = 0xFF;
            }
        }
        else
        {
            // each byte LSB in u32 represent one bit in 4-bit dmask
            for (int i = 0; i < _SESSIONS_MAX; i++)
            {
                if (value & (1U << (i << 3)))
                {
                    dmask |= (1U << i);
                }
            }
        }
        cpb_set_descriptor(descriptor_index, (ss->cmd << CPB_DESCRIPTOR_MEM_DID_POS)
                                           | (ss->dlsb << CPB_DESCRIPTOR_MEM_DLSB_POS)
                                           | (ss->dcoix << CPB_DESCRIPTOR_MEM_DCOIX_POS)
                                           | (dmask << CPB_DESCRIPTOR_MEM_DMASK_POS) );
    }
    cpb_suspend();
}

void session_open(u8 session_id)
{
    session_update_privileges(session_id);
    _session_ready = TS_TRUE;
}

void session_wakeup(void)
{
    edb_wakeup();
    kdb_wakeup();
    scb_wakeup();
    // NOTE: spect_wakeup() and macandd_wakeup() used on demand later
}

void session_suspend(void)
{
    edb_suspend();
    kdb_suspend();
    scb_suspend();
    spect_suspend();
    macandd_suspend();
}

void session_clear(void)
{
    // Clear the FSS RAM buffer, not via MBIST_CHN_FSS_RAM_BUF: if the same M&D slot is read
    // again, FSS returns already read data from the RAM buffer. Erasing the RAM buffer with
    // MBIST is an external operation not visible to FSS, which then blindly returns invalid
    // data when the M&D slot is read again. So the RAM buffer is cleared using the FLUSH_RAM
    // FSS command instead.
    flash_flush_rambuf();

    // clear all sensitive data using MBIST
    // NOTE: the same channel list as in session_close(), keep both in sync.
    // MBIST_CHN_CPB_DESC_MEM is in neither - it must stay for the current secure session
    // lifetime, and session_close() clears it via cpb_clear_descriptors().
    if (mbist_erase(MBIST_CHN_SPECT_DRAM_OUT |
                    MBIST_CHN_SPECT_RF_0 |
                    MBIST_CHN_SPECT_RF_1 |
                    MBIST_CHN_CPB_CMD_BUF |
                    MBIST_CHN_CPB_RES_BUF) != TS_TRUE)
    {
        LOG_ERROR_NUM(_SESSION_CLEAR_ERR_MBIST_ERASE);
    }
}

void session_close(void)
{
    _session_ready = TS_FALSE;

    secchnl_reset();
    cmd_l3_reset();
    session_suspend();
    flash_flush_rambuf();

    // Clear CPB Descriptor memory. Not cleared via MBIST - the privilege check authorizes
    // on the first descriptor whose DID matches the command ID, and only an all zero descriptor
    // is guaranteed never to match (DID 0 is not a valid command). An MBIST fill does not
    // have to be zeros if rubbish is enabled.
    cpb_wakeup();
    cpb_clear_descriptors();
    cpb_suspend();

    // clear all sensitive data using MBIST
    // NOTE: the same channel list as in session_clear() - the CPB descriptor memory is
    // handled above and the FSS RAM buffer by flash_flush_rambuf(), see the note in
    // session_clear(). session_close() can run after an L3 command executed but before
    // session_clear() flushed the buffer, i.e. with the FSS state still live.
    if (mbist_erase(MBIST_CHN_SPECT_DRAM_OUT |
                    MBIST_CHN_SPECT_RF_0 |
                    MBIST_CHN_SPECT_RF_1 |
                    MBIST_CHN_CPB_CMD_BUF |
                    MBIST_CHN_CPB_RES_BUF) != TS_TRUE)
    {
        LOG_ERROR_NUM(_SESSION_CLOSE_ERR_MBIST_ERASE);
    }
}

void session_erase(void)
{
    _session_ready = TS_FALSE;

    // Erase the plaintext buffers in CPU DRAM (MBIST clear is too aggresive).
    // Each buffer is erased by the code owning it once the operation
    // ends, so what is covered here is an alarm entered in the middle of one.
    // NOTE: cmd_l3_reset() is not called - it only resets the L3 receiving state, which
    // nothing acts on any more once the alarm loop is entered.
    secchnl_erase();
    cmd_l3_erase();
    flash_clear_sector_cache();

    // The CPB Descriptor memory is not reached by the UTRESET below - that clears flip-flops,
    // not memories - so it is cleared through the CPB, which has to be woken up first.
    // Not cleared via MBIST - the privilege check authorizes on the first descriptor whose DID
    // matches the command ID, and only an all zero descriptor is guaranteed never to match (DID
    // 0 is not a valid command). An MBIST fill does not have to be zeros if rubbish is enabled.
    cpb_wakeup();
    cpb_clear_descriptors();
    cpb_suspend();

    // clear all sensitive data using MBIST
    // NOTE: can't call os_alarm() here, because it calls session_erase()
    if (mbist_erase(
            MBIST_CHN_SPECT_DRAM_IN |
            MBIST_CHN_SPECT_DRAM_OUT |
            MBIST_CHN_SPECT_RF_0 |
            MBIST_CHN_SPECT_RF_1 |
            MBIST_CHN_CPB_CMD_BUF |
            MBIST_CHN_CPB_RES_BUF |
            MBIST_CHN_FSS_RAM_BUF) != TS_TRUE)
    {
        LOG_ERROR_NUM(_SESSION_ERASE_ERR_MBIST_ERASE);
    }

    // Reset peripherals using UTRESET register in SOC Controller.
    soc_ctrl_reset(
        SOC_CTRL_UTRESET_MBISTRST_MASK |
        SOC_CTRL_UTRESET_MADRST_MASK |
        SOC_CTRL_UTRESET_SPECTRST_MASK |
        SOC_CTRL_UTRESET_FSSRST_MASK |
        SOC_CTRL_UTRESET_OTPRST_MASK |
        SOC_CTRL_UTRESET_KDBRST_MASK |
        SOC_CTRL_UTRESET_EDBRST_MASK |
        SOC_CTRL_UTRESET_SCBRST_MASK |
        SOC_CTRL_UTRESET_CPBRST_MASK |
        SOC_CTRL_UTRESET_PUFRST_MASK |
        SOC_CTRL_UTRESET_TRNG1RST_MASK |
        SOC_CTRL_UTRESET_TRNG2RST_MASK
    );
}

ts_bool session_ready(void)
{
    return _session_ready;
}

ts_bool session_mode_cpb(u8 cmd)
{
    for (const session_setup_t *ss = SESSION_SETUP; ss->cmd != 0; ss++)
    { 
        if (ss->cmd == cmd)
        {   // we found command setup
            return ((ss->dcoix == 0) ? TS_FALSE : TS_TRUE);
        }
    }
    return TS_FALSE;
}
