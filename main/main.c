

/**
 * @file main.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Flash memory based application main file
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "common.h"
#include "api.h"
#include "flash.h"
#include "ts_l2.h"
#include "cfg.h"
#include "cmd_l3.h"
#include "debug.h"
#include "iconfig.h"
#include "io_ops.h"
#include "gpo.h"
#include "log.h"
#include "macandd.h"
#include "main.h"
#include "mcounter.h"
#include "msg.h"
#include "ui.h"
#include "prng.h"
#include "ptrng.h"
#include "otp.h"
#include "pwr.h"
#include "shm.h"
#include "spi.h"
#include "sec_cntr.h"
#include "sec_cntr_regs.h"
#include "soc_ctrl.h"
#include "ts_rd_bool.h"
#include "edb.h"
#include "kdb_config.h"
#include "session.h"

LOG_DEF("MAIN");

enum {
    _MAIN_ERR_SHM       = 1,
    _MAIN_ERR_TAMPERING = 2,
    _MAIN_ERR_OTP_FAIL  = 3,
    _MAIN_ERR_ALARM     = 0x80000000
};

#define DEEP_SLEEP_ENABLE 0 // disabled until WUD is fixed

#if CSP_VERSION == CSP_VERSION_TR01C
  // release CSP version, normal situation
#elif CSP_VERSION == CSP_VERSION_DEVELOPMENT
  #pragma message "selected development CSP version"
#else
  #error "unknown CSP version"
#endif

typedef struct {
    volatile ts_rd_bool alarm_detected; /**< request to enter alarm mode */
    ts_bool sleep_rq;                   /**< request to enter sleep mode */
    ts_bool deep_sleep_rq;              /**< request to enter deep sleep mode */
    ts_bool do_reboot;                  /**< request to reboot */
    ts_bool debug_out_enabled;
} main_state_t;

static main_state_t _state;

/**
 * @brief Entropy Distribution Block configuration
 */
static const edb_cfg_t edb_cfg = {
    // Keep the mode as is set in HW. This allows booting the app FW if between POR and
    // App booting DEBUG_MODE and DEBUG_RANDOM_VAL was configured. This allows matching
    // entropy between Tropic01 and Model, and therefore comparison of Secure Channel
    // Handshake tags between Tropic01 and Model.
    .mode               = EDB_DONT_SET_MODE,

    .debug_wait         = 0,
    .keccak_rounds      = 20,
    .dummy_rounds       = 4,
    .absorb_rounds      = 4,
    .raw_threshold      = 8,
    .debug_random_val   = 0
};


static void _sec_cntr_configure_workaround(void )
{   // workaround for BL bug (voltage monitor not enabled), enable voltage monitor now
#define _SEC_CNTR_PTR32(offset)             PTR32_T(TROPIC01_MEMORY_MAP_SCNTR_BASE_ADDR+(offset))
#define _SEC_CNTR_REG_READ(offset)          IO_READ_32(TROPIC01_MEMORY_MAP_SCNTR_BASE_ADDR+(offset))
#define _SEC_CNTR_REG_WRITE(offset,value)   IO_WRITE_32(TROPIC01_MEMORY_MAP_SCNTR_BASE_ADDR+(offset), value)
#define _INT_MASK  (SEC_CNTR_ALM_CHNL_VOLT_MON_UNDERVOLTAGE | SEC_CNTR_ALM_CHNL_VOLT_MON_UNDERVOLTAGE_N \
                  | SEC_CNTR_ALM_CHNL_VOLT_MON_OVERVOLTAGE | SEC_CNTR_ALM_CHNL_VOLT_MON_OVERVOLTAGE_N)

    // backup SEC_CNTR_INT_ENA_* 
    // NOTE: we dont mind the SEC_CNTR_INT_ENA_*_2_ADDR registers, the VM is in low part
    u32 int_en = _SEC_CNTR_REG_READ(SEC_CNTR_INT_ENA_A_1_ADDR);
    int_en |= _SEC_CNTR_REG_READ(SEC_CNTR_INT_ENA_B_1_ADDR);
    int_en |= _SEC_CNTR_REG_READ(SEC_CNTR_INT_ENA_C_1_ADDR);

    // disable VM/SM channel
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_A_1_ADDR, int_en & ~_INT_MASK);
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_B_1_ADDR, int_en & ~_INT_MASK);
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_C_1_ADDR, int_en & ~_INT_MASK);
    
    // switch ON the voltage monitor
    _SEC_CNTR_PTR32(SEC_CNTR_CONFIG_ADDR) |= SEC_CNTR_CONFIG_MON_VCC_ENA_MASK;
    os_delay_us(10);

    // clear alarm if present
    if (sec_cntr_get_alarms() & _INT_MASK)
    {
        sec_cntr_clr_alarms(_INT_MASK);
    }
    
    // re-enable VM/SM channel (according to previous state)
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_A_1_ADDR, int_en);
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_B_1_ADDR, int_en);
    _SEC_CNTR_REG_WRITE(SEC_CNTR_INT_ENA_C_1_ADDR, int_en);
}

static ts_bool _ui_rx_callback(msg_t *msg)
{

#define CMD_EXECUTE(name) \
    do {                  \
        ts_result = name((name##_output_t *)response.data, (name##_input_t *)msg->data, msg->len); \
        if (ts_result < TS_RESULT_OK) { \
            goto err;                   \
        }                               \
    } while (0);

    msg_t response;
    ts_l2_result_t ts_result = TS_RESULT_FAILED; // command processing internal result

    if (msg->hdr != TS_L2_GET_LOG_REQ)
    {
        LOG_DEBUG("RX: cmd=0x%02x,l=%d", msg->hdr, msg->len);
    }

    msg_clear(&response);
    response.hdr = TS_L2_RESP_REQ_OK;
    response.len = 0;

    switch (msg->hdr)
    {
    case TS_L2_GET_INFO_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_get_info_req);
        break;

    case TS_L2_HANDSHAKE_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_handshake_req);
        break;

    case TS_L2_ENCRYPTED_CMD_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_encrypted_cmd_req);
        break;

    case TS_L2_ENCRYPTED_SESSION_ABT_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_encrypted_session_abt_req);
        break;

    case TS_L2_RESEND_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_resend_req);
        return (TS_TRUE);

    case TS_L2_SLEEP_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_sleep_req);
        break;

    case TS_L2_STARTUP_REQ:
        // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
        CMD_EXECUTE(ts_l2_startup_req);
        break;

        
#if (TS_LOG_SPI == 1)
    case TS_L2_GET_LOG_REQ:
        if (_state.debug_out_enabled == TS_TRUE)
        {
            // codechecker_suppress [alpha.core.CastToStruct] Intentional packed L2 protocol overlay; handler validates msg->len before field access.
            CMD_EXECUTE(ts_l2_get_log_req);
        }
        else
        {
            ts_result = TS_RESULT_CODE(TS_L2_RESP_DISABLED);
            goto err;
        }
        break;
#endif // TS_LOG_SPI == 1

    default:
        response.hdr = TS_L2_RESP_UNKNOWN_REQ;
        ui_response(&response);
        return TS_FALSE;
    }
    response.len = (u8)ts_result;
    ui_response(&response);
    return TS_TRUE;

err:
    // in case of error ts_result contains negative error code (instead of length)
    response.hdr = (u8)(0 - ts_result);
    LOG_DEBUG("rsp=%x", response.hdr);
    response.len = 0;
    ui_response(&response);
    return TS_FALSE;
#undef CMD_EXECUTE
}

/**
 * @param cfg_item Mask of CFG_DEBUG bitfield
 * @returns TS_TRUE - If the cfg_item bitfield is non-zero
 *          TS_FALSE - If the cfg_item bitfield is zero
 */
static ts_bool _get_cfg_debug_bit(u32 cfg_item)
{
    return (cfg_get_bit(BOOTLOADER_CO_CFG_DEBUG_ADDR, cfg_item));
}

/**
 * @brief Seed the fast RNG using true random value
 */
static void _prng_seed(void)
{
    u32 rnd = 0;
    ptrng_wakeup(PTRNG1);
    ptrng_read(PTRNG1, (u8 *)&rnd, sizeof(rnd));
    ptrng_suspend(PTRNG1);
    prng_seed(rnd);
}

/**
 * @brief Detects configuration tampering during boot.
 *
 * This internal function performs a security-critical check to detect any tampering
 * of the system configuration in shared memory (SHM) during the boot process.
 *
 * The bootloader initializes SHM by merging two configuration sources:
 * - **R-config** (reversible config)
 * - **I-config** (irreversible configuration, security-sensitive)
 *
 * This function hardens the validation by re-reading the I-config and comparing it
 * with the merged configuration in SHM. If any bit is found to be set in SHM but
 * cleared in I-config, this indicates a potential tampering attempt.
 *
 * Upon detecting such a mismatch, the function triggers an alarm via `os_alarm()`.
 *
 * @note This function is intended for internal use only and should be called
 * during the system boot sequence.
 */
static void _detect_config_tampering(void)
{
    for (int i = 0; i < SHM_SIZE_CONFIGURATION; i += sizeof(u32))
    {
        u32 w = cfg_read_word(i);

        if (w & (~ iconfig_read_word(i)))
        {   // there is set some bit which should be cleared
            LOG_ERROR_NUM(_MAIN_ERR_TAMPERING);
            os_alarm();
        }
    }
}

static void _iconfig_health_check(void)
{
    if (iconfig_ready() != TS_TRUE)
    {   // OTP HW error detected, chip is unusable
        LOG_ERROR_NUM(_MAIN_ERR_OTP_FAIL);
        os_alarm();
    }
}

void main_sleep_rq(void)
{   // request for sleep mode
    // postpone the sleep until response correctly sent
    _state.sleep_rq = TS_TRUE;
    
    // sleep request was send using L2, so we can close session immediately
    session_close();
}

#if DEEP_SLEEP_ENABLE == 1
void main_deep_sleep_rq(void)
{   // request for deep-sleep mode
    // postpone the sleep until response correctly sent
    _state.deep_sleep_rq = TS_TRUE;

    // deep-sleep request was send using L2, so we can close session immediately
    session_close();
}
#endif // DEEP_SLEEP_ENABLE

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

void main_sleep(void)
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
    _state.sleep_rq = TS_FALSE;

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
// see the main_sleep function for comments about sleep
void main_soft_sleep(void)
{
    otp_suspend();

    u64 sensors_enabled = sec_cntr_get_active_sensors();
    _freq_mon_alarm_disable(sensors_enabled);

    _sleep_now();

    otp_wakeup();
    soc_ctrl_sleep_leave();

    _freq_mon_alarm_restore(sensors_enabled);
}


#if DEEP_SLEEP_ENABLE == 1
void main_deep_sleep(void)
{   // deep-sleep now    
    // suspend all modules as in sleep
    session_close(); 
    session_suspend();
    otp_suspend();
    flash_suspend();

    // re-enabling of freq mon not needed as deep sleep wakeup is by system reset
    u64 sensors_enabled = sec_cntr_get_active_sensors();
    _freq_mon_alarm_disable(sensors_enabled);

    LOG_DEBUG("enter deep sleep");

    // stop all clocks and minimize power consumption
    // NOTE: wake-up possible only by system reset, no any memory retention
    os_power_off();
    //
    LOG_ERROR("deep sleep failed");
    // os_reset();
    _state.deep_sleep_rq = TS_FALSE;  // in case wake-up happen, switch off deep sleep request
}
#endif // DEEP_SLEEP_ENABLE == 1

void os_alarm(void)
{   // reimplemented __WEAK dummy function from os.c
    void *return_address = NULL;
    // Move the value of register "ra" (return address) to return_address
    ARCH_READ_RETURN_ADDRESS(return_address);
    LOG_ERROR_NUM(_MAIN_ERR_ALARM + (u32)return_address);

#if TS_LOG_SPI
    if (_state.debug_out_enabled == TS_TRUE)
    {
        ui_init(&_ui_rx_callback); // to be able fetch messages in early alarm case
        debug_crop(TS_L2_MAX_LEN_DATA);

        msg_t response;
        msg_clear(&response);
        response.hdr = TS_L2_RESP_GEN_ERR;
        response.len = (u8)debug_fetch(response.data, TS_L2_MAX_LEN_DATA);
        ui_response(&response);
    }
#endif // TS_LOG_SPI

    // we switch ON the ALARM
    spi_set_chip_status(TS_CHIP_ST_ALARM);

    // disable SPI receiving to keep debug message data in TX fifo
    spi_rx_disable();

    // close session and erase all sensitive data
    session_close();

    while (1)
    {
        os_sleep();
    }
}

void os_alarm_isr(void)
{   // reimplemented __WEAK dummy function from os.c
    spi_set_chip_status(TS_CHIP_ST_ALARM);
    _state.alarm_detected = TS_RD_TRUE;
    // NOTE: to have debug messages working, we cant enter dead loop and issue the ISR never ends
}

void main_reboot_rq(u32 cmd)
{
    shm_set(SHM_OFFSET_STATE_COMMAND, cmd);
    _state.do_reboot = TS_TRUE;
}

/** 
 * @brief: Main application program
 */

int main(void)
{
    _state.alarm_detected = TS_RD_FALSE;
    _state.do_reboot = TS_FALSE;
    _state.sleep_rq = TS_FALSE;
    _state.deep_sleep_rq = TS_FALSE;
    _state.debug_out_enabled = TS_FALSE;
    // NOTE: we init static variables here, because our crt.s does not use init table
    //       the reason is memory usege optimization
    
    os_init();

    if (shm_ok() != TS_TRUE)
    {   // shm should be prepared by bootloader
        LOG_ERROR_NUM(_MAIN_ERR_SHM);
        shm_init();
        goto alarm_loop;
    }

    _state.debug_out_enabled = _get_cfg_debug_bit(BOOTLOADER_CO_CFG_DEBUG_FW_LOG_EN_MASK);

    _sec_cntr_configure_workaround();
    sec_cntr_init_app();

    ui_init(&_ui_rx_callback);

    LOG_DEBUG("start, v: %x", shm_read(SHM_CPU_FW_VERSION));

    if (sec_cntr_lc_read() == LIFE_CYCLE_PROVISIONED)
    {
        LOG_INFO("PROVISION OK");
    }

    gpo_init();
    gpo4_set_mode((cfg_read_word(APPLICATION_CO_CFG_GPO_ADDR) & APPLICATION_CO_CFG_GPO_GPO_FUNC_MASK) >> APPLICATION_CO_CFG_GPO_GPO_FUNC_POS);

    flash_init();
    otp_init();
    otp_timing_init();
    ptrng_init_app();
    _prng_seed();
    _iconfig_health_check();
    _detect_config_tampering();

    session_init();
    edb_init_cfg(&edb_cfg);
    kdb_config_init();
    macandd_init();

    mcounter_main_init();
    cmd_l3_init();
    // NOTE: we dont init PUF which was initialized by bootloader

    spi_set_chip_status(TS_CHIP_ST_IDLE);

    while (1)
    {   // main application loop
        ui_task();
        cmd_l3_task();

        if ((ui_idle() == TS_TRUE) && (cmd_l3_idle() == TS_TRUE))
        {
            if (ui_done() == TS_TRUE)
            {   // response already read by MCU
                // process asynchronous commands
                if (_state.do_reboot == TS_TRUE)
                {   // there may be last one byte unread (which is already in SPI TX register)
                    // so wait until CSN goes UP 
                    // NOTE: We dont allow main loop to continue, because quick CSN UP & DOWN may be not recognized
                    while (spi_idle() != TS_TRUE)
                    {   // busy loop to have fast response
                    }
                    os_reset();
                }
            #if DEEP_SLEEP_ENABLE
                if (_state.deep_sleep_rq == TS_TRUE)
                {
                    while (spi_idle() != TS_TRUE)
                    {
                    }
                    main_deep_sleep();
                }
            #endif // DEEP_SLEEP_ENABLE

                if (_state.sleep_rq == TS_TRUE)
                {
                    main_sleep();
                }
                else
                {
                    main_soft_sleep();
                }
            }
            else
            {
                os_sleep();
            }
        }

        if (_state.alarm_detected.w1 != TS_RD_FALSE.w1)
        {
            break;
        }
        if (_state.alarm_detected.w2 != TS_RD_FALSE.w2)
        {
            break;
        }
        if (sec_cntr_get_active_alarms())
        {   // Under normal conditions a sec_cntr alarm raises an IRQ, whose handler calls
            // os_alarm_isr() -> sets _state.alarm_detected, so it is normally caught by the
            // checks above. This directly polls the latched HW alarm status as an independent,
            // redundant path hardening against FI (skipped ISR / corrupted flag).
            break;
        }
    }

alarm_loop:
    os_alarm();
}

