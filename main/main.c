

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
#include "shm.h"
#include "sleep.h"
#include "spi.h"
#include "sec_cntr.h"
#include "sec_cntr_regs.h"
#include "ts_rd_bool.h"
#include "edb.h"
#include "kdb_config.h"
#include "session.h"
#include "util.h"
#include "arch.h"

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

/** @brief Exclusive end of the stack, provided by the linker script. */
extern u32 __stack_top[];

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

static void _ui_rx_callback(msg_t *msg)
{

#define CMD_EXECUTE(name) \
    do {                  \
        _Static_assert(TS_L2_MAX_LEN_DATA >= sizeof(name##_output_t), "response.data too small"); \
        ts_result = name((name##_output_t *)response.data, (name##_input_t *)msg->data, msg->len); \
        if (ts_result < TS_RESULT_OK) { \
            goto err;                   \
        }                               \
    } while (0);

    // static on purpose: on the stack this buffer sits directly below our own saved ra, so a
    // handler overrun would be an adjacent return-address overwrite (no -fstack-protector, no
    // stack guard - see the TODO in linker_script_ram.ld). In .bss the nearest live frame is
    // the whole rest of .bss plus the unused DRAM gap away. cmd_l3 keeps its _result_buffer
    // static for the same reason. Not reentrant-safe, which is fine - the only caller is
    // ui_task() in the main loop. NOTE: this does not prevent an overrun, it only keeps it
    // away from the return path; the bounds in the handlers are what prevent it.
    static msg_t response;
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
        return; // ts_l2_resend_req() re-sent the retained response itself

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
        return;
    }
    // ts_result is the payload length claimed by the handler. Above the limit the handler is
    // broken: it either overflowed response.data, or claims bytes it never wrote (which would
    // ship buffer content to the host). The (u8) cast below turns both into a plausible length.
    OS_ASSERT(ts_result <= TS_L2_MAX_LEN_DATA);
    response.len = (u8)ts_result;
    ui_response(&response);
    return;

err:
    // in case of error ts_result contains negative error code (instead of length)
    response.hdr = (u8)(0 - ts_result);
    LOG_DEBUG("rsp=%x", response.hdr);
    response.len = 0;
    ui_response(&response);
#undef CMD_EXECUTE
}

/**
 * @param cfg_item Mask of CFG_DEBUG bitfield
 * @returns TS_TRUE - If the cfg_item bitfield is non-zero
 *          TS_FALSE - If the cfg_item bitfield is zero
 */
static TS_CHECK_RETVAL ts_bool _get_cfg_debug_bit(u32 cfg_item)
{
    return (cfg_get_bit(BOOTLOADER_CO_CFG_DEBUG_ADDR, cfg_item));
}

/**
 * @brief Seed the fast RNG using true random value
 */
/**
 * @brief Seed the fast pseudo RNG using random value from PTRNG1.
 * @warning If reading from PTRNG fails, alarm is entered.
 *
 */
static void _prng_seed(void)
{
    u32 rnd = 0;
    ptrng_wakeup(PTRNG1);
    OS_ASSERT(ptrng_read(PTRNG1, (u8 *)&rnd, sizeof(rnd)) == TS_TRUE);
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

/**
 * @brief Erases the stack of the interrupted code and halts the CPU.
 *
 * The stack grows downwards, so the frames of the interrupted code sit between
 * @p from and @c __stack_top. None of them ever resumes, because this function does
 * not return, and they may still hold plaintext which no other erase covers. The
 * prime example is the SCB handshake context: an alarm entered from inside
 * secchnl_handshake() (i.e. from a failed OS_ASSERT or an SCB timeout) skips its
 * memerase_safe() call and leaves the X25519 shared secret on the stack.
 *
 * memerase_safe() cannot fail here: prng_read() reports an unseeded PRNG instead of
 * asserting, and the erase then falls back to zeros. So an alarm entered before
 * prng_seed() erases the stack just as well, it only uses a weaker fill pattern.
 *
 * @param from Lowest address to erase, the stack pointer of the caller. Taking it
 *             there - instead of reading 'sp' here - puts the frame of this function,
 *             the frames of everything it calls and the frames of any interrupt below
 *             @p from, so the erase cannot touch the stack in use. The SPI TX ISR,
 *             which is still sending the alarm response, runs there too.
 *
 * @warning Must be the last thing os_alarm() does: the erase covers the frame of
 *          os_alarm() itself from @p from up, so neither os_alarm() nor an
 *          interrupted ISR can return afterwards.
 * @note The CPU registers are erased at the very end, in the halt loop - neither
 *       erase-on-return nor the stack erase covers those.
 *
 * @warning 'noinline' is required, not cosmetic. It keeps this function in a frame of
 *          its own below @p from, together with everything the erase needs - LTO
 *          inlines memerase_safe() in here, which spills its working value to that
 *          frame. Inlined into os_alarm(), those spill slots would land inside the
 *          erased region and the loop would overwrite its own state.
 */
__attribute__((noreturn, noinline)) static void _stack_erase_and_halt(uintptr_t from)
{
    memerase_safe((void *)from, (size_t)((uintptr_t)__stack_top - from));

    // Erase what is left of the interrupted code in the registers and halt. Registers
    // are covered by neither erase-on-return nor the stack erase above: the callee-saved
    // ones survive for as long as nothing happens to overwrite them.
    //
    // The clear sits inside the loop, so anything an interrupt handler or the compiler
    // puts back into a register is erased again on the next pass, and the only code
    // following it is the loop itself, which needs no register value.
    //
    // NOTE: no clobber list on purpose - declaring the registers as clobbered makes the
    //       compiler save them to the stack before the block runs, which copies out the
    //       very values being erased into memory the alarm path does not erase.
    // NOTE: x0 is hardwired to zero, so there is nothing to clear and it is the source of
    //       the zeros. x2 (sp) is KEPT, so an interrupt still has a stack - the SPI TX
    //       interrupt is what sends the alarm response. x3 (gp) and x4 (tp) are cleared
    //       as well, this FW never sets them up (see crt.s) and generates no gp-relative
    //       accesses.
    // NOTE: ARCH_SECURE_LOOP() hides the endless loop from the compiler, so the
    //       'noreturn' promise has to be restated below.
    ARCH_SECURE_LOOP(
        __asm__ volatile (
            "mv x1, x0 \n mv x3, x0 \n mv x4, x0 \n mv x5, x0 \n mv x6, x0 \n"
            "mv x7, x0 \n mv x8, x0 \n mv x9, x0 \n mv x10, x0 \n mv x11, x0 \n"
            "mv x12, x0 \n mv x13, x0 \n mv x14, x0 \n mv x15, x0 \n mv x16, x0 \n"
            "mv x17, x0 \n mv x18, x0 \n mv x19, x0 \n mv x20, x0 \n mv x21, x0 \n"
            "mv x22, x0 \n mv x23, x0 \n mv x24, x0 \n mv x25, x0 \n mv x26, x0 \n"
            "mv x27, x0 \n mv x28, x0 \n mv x29, x0 \n mv x30, x0 \n mv x31, x0 \n"
            : : : "memory");
        os_sleep());
    __builtin_unreachable();
}

__attribute__((noreturn)) void os_alarm(void)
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
        response.len = (u8)debug_fetch(response.data, sizeof(response.data));
        ui_response(&response);
    }
#endif // TS_LOG_SPI

    // we switch ON the ALARM
    spi_set_chip_status(TS_CHIP_ST_ALARM);

    // disable SPI receiving to keep debug message data in TX fifo
    spi_rx_disable();

    // Invalidate the session and erase the sensitive data in the peripherals and in
    // CPU DRAM.
    // NOTE: one-way, the peripherals are left reset and uninitialized. The stack is not
    // erased here - it stays usable until _stack_erase_and_halt() below.
    session_erase();

    // The erase starts at the stack pointer of this frame, so the frame of
    // _stack_erase_and_halt() and everything below it stays out of the erased region.
    uintptr_t sp = 0;
    ARCH_READ_STACK_POINTER(sp);

    // NOTE: never returns, erases the stack of the interrupted code and halts
    _stack_erase_and_halt(sp);
}

void os_alarm_isr(void)
{   // reimplemented __WEAK dummy function from os.c
    spi_set_chip_status(TS_CHIP_ST_ALARM);
    _state.alarm_detected = TS_RD_TRUE;
    // NOTE: to have debug messages working, we cant enter dead loop and issue the ISR never ends
}

void main_reboot_rq(u32 cmd)
{
    // shm_set() can only fail on bad offset argument, but the currently passed offset is guaranteed to pass.
    // WARNING: if SHM_OFFSET_STATE_COMMAND changes, verify it still can't fail.
    TS_IGNORE_RESULT(shm_set(SHM_OFFSET_STATE_COMMAND, cmd));
    _state.do_reboot = TS_TRUE;

    // reboot request was send using L2, so we can close session immediately
    session_close();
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
    
    // Clear CHIP_STATUS[START] previously set by bootloader.
    // spi_ll_init() is not needed, as it was called by bootloader.
    spi_set_chip_status(TS_CHIP_ST_IDLE);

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
    OS_ASSERT(cmd_l3_init() == TS_TRUE);
    // NOTE: we dont init PUF which was initialized by bootloader

    ui_init(&_ui_rx_callback); // This also makes the chip ready.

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
                    // NOTE: sleep_deep() never returns, wake-up is by system reset
                    sleep_deep();
                }
            #endif // DEEP_SLEEP_ENABLE

                if (spi_idle() != TS_TRUE)
                {   // A host transfer is in progress, so soc_ctrl_sleep_enter() would refuse to
                    // stop the oscillator anyway. Bail out before the sleep prologue, so we dont
                    // suspend OTP and reset the frequency monitor only to undo it on the same
                    // pass. os_sleep() keeps the clocks and the SPI ISR running, and the system
                    // timer bounds the wait. A pending sleep_rq is kept for a later pass.
                    // NOTE: this is only an optimization. The guard which prevents stopping the
                    //       oscillator with a deferred STATUS[NREQN] clear pending is in
                    //       soc_ctrl_sleep_enter() - do not remove that one. (ETR01FW-265)
                    os_sleep();
                }
                else if (_state.sleep_rq == TS_TRUE)
                {
                    sleep_normal();
                    _state.sleep_rq = TS_FALSE;
                }
                else
                {
                    sleep_soft();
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

