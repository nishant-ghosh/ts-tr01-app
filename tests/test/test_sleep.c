/**
 * @file test_sleep.c
 * @brief Unit tests for the sleep modes — main/sleep.c
 *
 * Mocks every suspend/wakeup driver call, so the whole sleep sequence is observable.
 * project.yml sets :enforce_strict_ordering: true, which means the expectations below
 * are matched in the exact order they are set up across all mocks - that is what
 * asserts the frequency monitor is masked BEFORE the oscillator is stopped and
 * re-enabled AFTER the wake-up. :fail_on_unexpected_calls: true makes any call that
 * is not expected fail the test, so "the monitor is never enabled" needs no explicit
 * assertion - simply not expecting sec_cntr_set_active_sensors() is the assertion.
 */

#include "unity.h"
#include "mock_flash.h"
#include "mock_os.h"
#include "mock_otp.h"
#include "mock_ptrng.h"
#include "mock_pwr.h"
#include "mock_sec_cntr.h"
#include "mock_session.h"
#include "mock_soc_ctrl.h"
#include "mock_ui.h"
#include "sleep.h"

/* Alarm channel of the Secure Clock frequency monitor. */
#define FM_CHNL  SEC_CNTR_ALM_CHNL_SECURE_CLOCK_SOURCE

_Static_assert(FM_CHNL == BIT64(4), "frequency monitor alarm channel moved");

/* Representative bootloader sensor sets: with the frequency monitor and without it. */
#define MASK_WITH_FM \
    (FM_CHNL | SEC_CNTR_ALM_CHNL_VOLT_MON_UNDERVOLTAGE | SEC_CNTR_ALM_CHNL_TEMP_SENS_HIGH \
     | SEC_CNTR_ALM_CHNL_LIFE_CYCLE)

#define MASK_WITHOUT_FM  (MASK_WITH_FM & ~FM_CHNL)

void setUp(void)
{
}

void tearDown(void)
{
}

/* --- Helpers -------------------------------------------------------------- */

/**
 * @brief Expect the oscillator stand-by sequence done by the static _sleep_now().
 *
 * @param[in] enters_sleep TS_TRUE when ui_done() reports the SPI is quiet, so the
 *                         oscillator is really stopped. TS_FALSE exercises the
 *                         early return taken when something arrived on SPI.
 */
static void expect_sleep_now(ts_bool enters_sleep)
{
    soc_ctrl_sleep_prepare_Expect();
    ui_done_ExpectAndReturn(enters_sleep);
    if (enters_sleep == TS_TRUE)
    {
        soc_ctrl_sleep_enter_Expect();
    }
}

/* --- sleep_soft ----------------------------------------------------------- */

void test_soft_sleep_masks_and_restores_the_freq_monitor(void)
{
    otp_suspend_Expect();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITH_FM);
    sec_cntr_set_active_sensors_Expect(MASK_WITHOUT_FM);   // masked before the oscillator stops

    expect_sleep_now(TS_TRUE);

    otp_wakeup_Expect();
    soc_ctrl_sleep_leave_Expect();
    sec_cntr_set_active_sensors_Expect(MASK_WITH_FM);      // cleared and re-enabled after wake-up

    sleep_soft();
}

void test_soft_sleep_never_enables_a_disabled_freq_monitor(void)
{
    otp_suspend_Expect();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITHOUT_FM);
    // no sec_cntr_set_active_sensors() expected - neither before nor after the sleep

    expect_sleep_now(TS_TRUE);

    otp_wakeup_Expect();
    soc_ctrl_sleep_leave_Expect();

    sleep_soft();
}

void test_soft_sleep_restores_the_freq_monitor_even_if_sleep_is_skipped(void)
{   // SPI activity between sleep prepare and sleep enter aborts the stand-by,
    // the mask must still be taken back
    otp_suspend_Expect();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITH_FM);
    sec_cntr_set_active_sensors_Expect(MASK_WITHOUT_FM);

    expect_sleep_now(TS_FALSE);

    otp_wakeup_Expect();
    soc_ctrl_sleep_leave_Expect();
    sec_cntr_set_active_sensors_Expect(MASK_WITH_FM);

    sleep_soft();
}

/* --- sleep_normal --------------------------------------------------------- */

static void expect_normal_suspend(void)
{
    session_close_Expect();
    ptrng_suspend_Expect(PTRNG0);
    session_suspend_Expect();
    otp_suspend_Expect();
    flash_suspend_Expect();
    pwr_suspend_Expect();
}

static void expect_normal_wakeup(void)
{
    pwr_wakeup_Expect();
    flash_wakeup_Expect();
    otp_wakeup_Expect();
    soc_ctrl_sleep_leave_Expect();
}

void test_normal_sleep_masks_and_restores_the_freq_monitor(void)
{
    expect_normal_suspend();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITH_FM);
    sec_cntr_set_active_sensors_Expect(MASK_WITHOUT_FM);

    expect_sleep_now(TS_TRUE);

    expect_normal_wakeup();
    sec_cntr_set_active_sensors_Expect(MASK_WITH_FM);

    sleep_normal();
}

void test_normal_sleep_never_enables_a_disabled_freq_monitor(void)
{
    expect_normal_suspend();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITHOUT_FM);

    expect_sleep_now(TS_TRUE);

    expect_normal_wakeup();

    sleep_normal();
}

void test_normal_sleep_restores_the_freq_monitor_even_if_sleep_is_skipped(void)
{
    expect_normal_suspend();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITH_FM);
    sec_cntr_set_active_sensors_Expect(MASK_WITHOUT_FM);

    expect_sleep_now(TS_FALSE);

    expect_normal_wakeup();
    sec_cntr_set_active_sensors_Expect(MASK_WITH_FM);

    sleep_normal();
}

/* --- sleep_deep ----------------------------------------------------------- */

void test_deep_sleep_masks_the_freq_monitor_and_never_restores_it(void)
{   // wake-up from deep sleep is a system reset, so there is nothing to restore
    session_close_Expect();
    session_suspend_Expect();
    otp_suspend_Expect();
    flash_suspend_Expect();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITH_FM);
    sec_cntr_set_active_sensors_Expect(MASK_WITHOUT_FM);

    os_power_off_Expect();
    // os_power_off() normally never returns; the mock does, and nothing may follow

    sleep_deep();
}

void test_deep_sleep_never_enables_a_disabled_freq_monitor(void)
{
    session_close_Expect();
    session_suspend_Expect();
    otp_suspend_Expect();
    flash_suspend_Expect();

    sec_cntr_get_active_sensors_ExpectAndReturn(MASK_WITHOUT_FM);

    os_power_off_Expect();

    sleep_deep();
}
