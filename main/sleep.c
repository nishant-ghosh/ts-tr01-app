/**
 * @file sleep.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Sleep modes of the application.
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "flash.h"
#include "log.h"
#include "os.h"
#include "otp.h"
#include "ptrng.h"
#include "pwr.h"
#include "sec_cntr.h"
#include "session.h"
#include "soc_ctrl.h"
#include "ui.h"

#include "sleep.h"

LOG_DEF("SLEEP");

static void _sleep_now(void)
{
    soc_ctrl_sleep_prepare();
    // now we have disabled SPI ISR
    if (ui_done() != TS_TRUE)
    {   // something happen on SPI recently, dont enter sleep mode
        return;
    }
    soc_ctrl_sleep_enter();
}

/**
 * @brief Mask the alarm channel of the Secure Clock frequency monitor before sleep.
 *
 * The frequency monitor may raise a false alarm while the
 * oscillator is stopped and while it ramps back up after stand-by is released.
 * Does nothing if the channel is not enabled.
 *
 * @param[in] sensors_enabled State of sensors, from sec_cntr_get_active_sensors().
 */
static void _freq_mon_alarm_disable(u64 sensors_enabled)
{
    // only deactivate freq monitor if it was enabled in the first place
    if (sensors_enabled & SEC_CNTR_ALM_CHNL_SECURE_CLOCK_SOURCE)
    {
        sec_cntr_set_active_sensors(sensors_enabled & ~SEC_CNTR_ALM_CHNL_SECURE_CLOCK_SOURCE);
    }
}

/**
 * @brief Clear the frequency monitor and re-enable its alarm channel after sleep.
 *
 * @param[in] sensors_enabled State of sensors as they were BEFORE the matching
 *                            _freq_mon_alarm_disable() to see if it shall be enabled.
 */
static void _freq_mon_alarm_restore(u64 sensors_enabled)
{
    // only enable the monitor if it was enabled before
    if (sensors_enabled & SEC_CNTR_ALM_CHNL_SECURE_CLOCK_SOURCE)
    {   // NOTE: the frequency monitor is the only channel being enabled here, so
        //       sec_cntr_set_active_sensors() resets the monitor and clears its alarm
        //       channel before unmasking it again - as recommended by the IP vendor.
        sec_cntr_set_active_sensors(sensors_enabled);
    }
}

void sleep_normal(void)
{
    LOG_DEBUG("enter sleep");

    session_close();

    // suspend all modules which may not be already suspended
    ptrng_suspend(PTRNG0);
    session_suspend();
    otp_suspend();
    flash_suspend();
    pwr_suspend();

    // mask the frequency monitor alarm channel over the whole
    // oscillator stand-by window if it is enabled
    u64 sensors_enabled = sec_cntr_get_active_sensors();
    _freq_mon_alarm_disable(sensors_enabled);

    // enter sleep mode until SS interrupt
    _sleep_now();
    // here it continues after interrupt request from SS, but ISR is now disabled

    LOG_DEBUG("wakeup");

    pwr_wakeup();
    flash_wakeup();
    otp_wakeup();

    // reenable ISRs disabled in soc_ctrl_sleep_prepare()
    soc_ctrl_sleep_leave();
    // here it continues after SS ISR finished

    // restore the freq mon to the previous state
    _freq_mon_alarm_restore(sensors_enabled);
}

// sleep between L2 command processing
// see the sleep_normal function for comments about sleep
void sleep_soft(void)
{
    otp_suspend();

    // mask the frequency monitor alarm channel over the whole
    // oscillator stand-by window if it is enabled
    u64 sensors_enabled = sec_cntr_get_active_sensors();
    _freq_mon_alarm_disable(sensors_enabled);

    _sleep_now();

    otp_wakeup();
    soc_ctrl_sleep_leave();

    // restore the freq mon to the previous state
    _freq_mon_alarm_restore(sensors_enabled);
}

void sleep_deep(void)
{   // deep-sleep now
    // suspend all modules as in sleep
    session_close();
    session_suspend();
    otp_suspend();
    flash_suspend();

    // mask the frequency monitor alarm channel over the whole
    // oscillator stand-by window if it is enabled
    // re-enabling of freq mon not needed as deep sleep wakeup is by system reset
    u64 sensors_enabled = sec_cntr_get_active_sensors();
    _freq_mon_alarm_disable(sensors_enabled);

    LOG_DEBUG("enter deep sleep");

    // stop all clocks and minimize power consumption
    // NOTE: wake-up possible only by system reset, no any memory retention
    os_power_off();
    //
    LOG_ERROR("deep sleep failed");

    // power off did not take effect, the chip is in an undefined state
    os_alarm();
}
