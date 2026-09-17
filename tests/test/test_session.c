/**
 * @file test_session.c
 * @brief Unit tests for the secure data clearing — main/session.c
 *
 * Covers the clearing specified by the FCP (CM_TR01_FCP_2026062200):
 *   - case D (completion of an L3 command, and the L2 handshake) -> session_clear()
 *   - case A (closing the secure session)                        -> session_close()
 * Cases B (L2 Sleep_Req) and C (Startup_Req) reach session_close() through
 * main_sleep_rq() / main_reboot_rq() in main.c, which cannot be linked into a test of
 * its own because of main(). What they rely on is session_close() covered below.
 *
 * Every collaborator is mocked, so the whole clearing sequence is observable.
 * project.yml sets :enforce_strict_ordering: true, which means the expectations below
 * are matched in the exact order they are set up across all mocks - that is what
 * asserts flash_flush_rambuf() runs BEFORE the MBIST erase, the ordering the FSS needs
 * (see the note in session_clear()). :fail_on_unexpected_calls: true makes any call
 * that is not expected fail the test, so "session_clear() does not tear the session
 * down" and "a failed MBIST erase does not alarm" need no explicit assertion - simply
 * not expecting those calls is the assertion.
 *
 * session_erase() is not covered here, it belongs to the alarm clearing FCP.
 */

#include "unity.h"
/* Before the mocks: the stub defines __PACK, which the packed structs in edb.h and
   kdb.h use. session.c pulls it in through common.h, the mock headers do not. */
#include "common.h"
#include "mock_cfg.h"
#include "mock_cmd_l3.h"
#include "mock_cpb.h"
#include "mock_edb.h"
#include "mock_flash.h"
#include "mock_kdb.h"
#include "mock_macandd.h"
#include "mock_mbist.h"
#include "mock_os.h"
#include "mock_scb.h"
#include "mock_secchnl.h"
#include "mock_soc_ctrl.h"
#include "mock_spect.h"
#include "session.h"

/*
 * The MBIST channel lists, mirrored test-side. session.c carries a "keep both in sync"
 * note on its two lists; mirroring them here is what turns that note into a check -
 * changing either list in session.c without changing it here fails the argument
 * expectation of mbist_erase().
 */
#define EXPECTED_CLEAR_CHNLS  (MBIST_CHN_SPECT_DRAM_OUT | \
                               MBIST_CHN_SPECT_RF_0     | \
                               MBIST_CHN_SPECT_RF_1     | \
                               MBIST_CHN_CPB_CMD_BUF    | \
                               MBIST_CHN_CPB_RES_BUF)

#define EXPECTED_CLOSE_CHNLS  (EXPECTED_CLEAR_CHNLS)

/* The CPB descriptor memory is in no MBIST list. It holds the User Access Privileges, so
   session_clear() must leave it alone entirely, and session_close() clears it through the
   CPB instead - the privilege check authorizes on the first descriptor whose DID matches
   the command ID, and only an all zero descriptor is guaranteed never to match. */
_Static_assert((EXPECTED_CLOSE_CHNLS & MBIST_CHN_CPB_DESC_MEM) == 0,
               "the CPB descriptor memory must not be cleared by MBIST");

/* The FSS RAM buffer is in neither list. An MBIST erase of it is not visible to the FSS,
   which then serves the wiped buffer when the same M&D slot is read again, so it is
   cleared with the FLUSH_RAM FSS command instead. */
_Static_assert((EXPECTED_CLOSE_CHNLS & MBIST_CHN_FSS_RAM_BUF) == 0,
               "the FSS RAM buffer must not be cleared by MBIST");

/*
 * The channels the FCP requires for every case, spelled out a second time on purpose.
 * The mirrored lists above are matched against session.c, so dropping a channel there
 * fails the mbist_erase() expectation - and the obvious way to "fix" that failure is to
 * drop it from the mirror as well. This assertion is what makes that a deliberate act
 * rather than a silent one.
 *
 * SPECT RF1/RF2 matter most here: TPDI cannot read them back, so no system test can
 * check them (see the Test update row of the FCP). What is checked here is that the
 * firmware asks for them - that the memories really end up wiped stays HW verification.
 */
#define FCP_REQUIRED_CHNLS    (MBIST_CHN_SPECT_DRAM_OUT | \
                               MBIST_CHN_SPECT_RF_0     | \
                               MBIST_CHN_SPECT_RF_1     | \
                               MBIST_CHN_CPB_CMD_BUF    | \
                               MBIST_CHN_CPB_RES_BUF)

_Static_assert((EXPECTED_CLEAR_CHNLS & FCP_REQUIRED_CHNLS) == FCP_REQUIRED_CHNLS,
               "session_clear() must clear every channel the FCP lists for case D");
_Static_assert((EXPECTED_CLOSE_CHNLS & FCP_REQUIRED_CHNLS) == FCP_REQUIRED_CHNLS,
               "session_close() must clear every channel the FCP lists for case A");

/*
 * The alarm path clears everything the session close does and two channels more: the
 * SPECT data RAM in, and the FSS RAM buffer. The FSS RAM buffer is cleared by MBIST
 * here on purpose - the coherency problem which made session_clear() use FLUSH_RAM
 * only matters for operations that follow, and the chip is going down.
 */
#define EXPECTED_ERASE_CHNLS  (EXPECTED_CLOSE_CHNLS       | \
                               MBIST_CHN_SPECT_DRAM_IN    | \
                               MBIST_CHN_FSS_RAM_BUF)

_Static_assert((EXPECTED_ERASE_CHNLS & EXPECTED_CLOSE_CHNLS) == EXPECTED_CLOSE_CHNLS,
               "session_erase() must clear at least everything session_close() does");

/* The peripherals whose flip-flops hold key material - the SCB nonce and keys, the
   MAC-and-Destroy keys, the PUF and the TRNGs - are reset through UTRESET. */
#define EXPECTED_UTRESET      (SOC_CTRL_UTRESET_MBISTRST_MASK | \
                               SOC_CTRL_UTRESET_MADRST_MASK   | \
                               SOC_CTRL_UTRESET_SPECTRST_MASK | \
                               SOC_CTRL_UTRESET_FSSRST_MASK   | \
                               SOC_CTRL_UTRESET_OTPRST_MASK   | \
                               SOC_CTRL_UTRESET_KDBRST_MASK   | \
                               SOC_CTRL_UTRESET_EDBRST_MASK   | \
                               SOC_CTRL_UTRESET_SCBRST_MASK   | \
                               SOC_CTRL_UTRESET_CPBRST_MASK   | \
                               SOC_CTRL_UTRESET_PUFRST_MASK   | \
                               SOC_CTRL_UTRESET_TRNG1RST_MASK | \
                               SOC_CTRL_UTRESET_TRNG2RST_MASK)

void setUp(void)
{
}

void tearDown(void)
{
}

/**
 * @brief Expect the peripheral suspend done by session_suspend().
 *
 * session_suspend() is part of the unit under test, so its calls are expected here
 * rather than mocked away.
 */
static void expect_session_suspend(void)
{
    edb_suspend_Expect();
    kdb_suspend_Expect();
    scb_suspend_Expect();
    spect_suspend_Expect();
    macandd_suspend_Expect();
}

/**
 * @brief Expect the CPB descriptor memory clear.
 *
 * cpb_clear_descriptors() does not wake the CPB up itself, and the callers leave it
 * suspended - the wake-up before it is what stops the 40 writes being lost.
 */
static void expect_cpb_descriptor_clear(void)
{
    cpb_wakeup_Expect();
    cpb_clear_descriptors_Expect();
    cpb_suspend_Expect();
}

/* --- session_clear (FCP case D) ------------------------------------------- */

void test_session_clear_flushes_the_fss_ram_buffer_before_the_mbist_erase(void)
{
    flash_flush_rambuf_Expect();
    mbist_erase_ExpectAndReturn(EXPECTED_CLEAR_CHNLS, TS_TRUE);

    session_clear();

    // The secure session survives an L3 command, only the data behind it is cleared:
    // no secchnl_reset(), no cmd_l3_reset(), no session_suspend() is expected above.
}

void test_session_clear_does_not_alarm_when_the_mbist_erase_fails(void)
{   // a failed erase is only logged
    flash_flush_rambuf_Expect();
    mbist_erase_ExpectAndReturn(EXPECTED_CLEAR_CHNLS, TS_FALSE);

    session_clear();
}

/* --- session_close (FCP case A) ------------------------------------------- */

void test_session_close_tears_the_session_down_in_order(void)
{
    secchnl_reset_Expect();
    cmd_l3_reset_Expect();
    expect_session_suspend();
    flash_flush_rambuf_Expect();
    expect_cpb_descriptor_clear();
    mbist_erase_ExpectAndReturn(EXPECTED_CLOSE_CHNLS, TS_TRUE);

    session_close();

    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, session_ready());

    // Not expected above, on purpose:
    // - cmd_l3_erase(): cmd_l3_exec() erases the L3 result buffer where it falls dead,
    //   repeating it here would only cost another ~1.4 ms memerase_safe(),
    // - flash_clear_sector_cache(): the flash driver erases the cache on every exit path
    //   that filled it, only the alarm path (session_erase()) has to repeat it,
    // - macandd_reset(): with MODE[KKP] at its reset value of 0 the M&D block erases its
    //   key registers itself at the end of every operation, through the same signal the
    //   CLEAR_KEYS command drives.
}

void test_session_close_does_not_alarm_when_the_mbist_erase_fails(void)
{   // os_alarm() must not be called from here, it calls session_erase() itself
    secchnl_reset_Expect();
    cmd_l3_reset_Expect();
    expect_session_suspend();
    flash_flush_rambuf_Expect();
    expect_cpb_descriptor_clear();
    mbist_erase_ExpectAndReturn(EXPECTED_CLOSE_CHNLS, TS_FALSE);

    session_close();

    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, session_ready());
}

/* --- session_erase (alarm cleanup) ---------------------------------------- */

void test_session_erase_destroys_the_dram_buffers_before_the_peripherals(void)
{   // the DRAM buffers first, because the MBIST erase and the peripheral reset below
    // cannot reach them - MBIST only covers the peripheral memories
    secchnl_erase_Expect();
    cmd_l3_erase_Expect();
    flash_clear_sector_cache_Expect();
    expect_cpb_descriptor_clear();
    mbist_erase_ExpectAndReturn(EXPECTED_ERASE_CHNLS, TS_TRUE);
    soc_ctrl_reset_Expect(EXPECTED_UTRESET);

    session_erase();

    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, session_ready());

    // Not expected above, on purpose:
    // - cmd_l3_reset(): it only resets the L3 receiving state, which nothing acts on
    //   once the alarm loop is entered,
    // - session_suspend(): the peripherals are reset through UTRESET instead, and the
    //   SoC Controller gates their clocks while the reset is asserted.
}

void test_session_erase_resets_the_peripherals_even_if_the_mbist_erase_fails(void)
{   // the flip-flops hold key material, so the reset must not be skipped because the
    // memory erase reported a failure. os_alarm() must not be called either - it is
    // what calls session_erase() in the first place
    secchnl_erase_Expect();
    cmd_l3_erase_Expect();
    flash_clear_sector_cache_Expect();
    expect_cpb_descriptor_clear();
    mbist_erase_ExpectAndReturn(EXPECTED_ERASE_CHNLS, TS_FALSE);
    soc_ctrl_reset_Expect(EXPECTED_UTRESET);

    session_erase();

    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, session_ready());
}
