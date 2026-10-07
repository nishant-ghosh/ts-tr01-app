# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.2.0] - 2026-09-23

### Added
- `session_erase()`: clears relevant global sensitive data, resets secure channel related blocks via SoC Controller UTRESET register and erases memories using MBIST.
- `cmd_l3_erase()` function for erasing the L3 result buffer.
- `secchnl_erase()` function for erasing the secure channel context.
- `session_clear()` function for clearing data after executing any L3 command and L2 Handshake_Req.

### Changed
- Move the sleep modes out of `main.c` into `main/sleep.c` (`sleep_normal()`, `sleep_soft()`, `sleep_deep()`) and cover them with unit tests, including the frequency monitor masking.
- Add `memerase_safe` to suitable places in code to remove sensitive values
- Refactor the globals state into `main_state_t` to match bootloader
- Harden the `main_state_t.alarm_detected` flag to use `ts_rd_bool`
- `_ui_rx_callback()`: change return value type to `void` following the `ui_callback_t` change in the SDK - every exit path already answers the host with an L2 result code, so the return value carried no information the caller could act on.
- `os_alarm()`: call `session_erase()` instead of `session_close()`, erase the stack of the interrupted code and clear the CPU registers (except `sp`) before halting.
- `session_close()`: remove redundant clear of SPECT DRAM IN via MBIST (SPECT handles it itself).
- `secchnl_handshake()`: remove redundant `secchnl_reset()` call (already called by `ts_l2_handshake_req()` via `session_close()`, the only caller of `secchnl_handshake()`).
- `session.c`: use unique error codes for callsites where `mbist_erase()` fails.
- `secchnl_done()`: erase the plaintext L3 command and response from the secure channel data buffer, keeping the session context.
- `session_close()`: remove redundant `macandd_reset()` call - with `MODE[KKP]` at its reset value of 0, which the FW never changes, the MAC-and-Destroy block erases its key registers itself at the end of every operation.
- `session_erase()`: clear the CPB descriptor memory via `cpb_clear_descriptors()` instead of MBIST - prevents a possible valid descriptor if MBIST uses rubbish for clearing. All zero descriptor is invalid by design.
- `pairing_key_state()`: don't enter alarm on invalid slot number - instead, indicate via `TS_L3_RESULT_INVALID_PARAMETER` error code. This directly changes behavior of the L2 `Handshake_Req` - on invalid `PKEY_INDEX`, chip responds with `HSK_ERR` instead of going to alarm.
- `ts_l3_r_mem_data_read()`: improved output buffer handling - the buffer size is now passed to `flash_read_sector_enc()` through its new `dest_size` parameter, and `_Static_assert`s in both R-Mem handlers tie the L3 payload sizes to `FLASH_MAX_ENCRYPTED_PAYLOAD`.

### Fixed
- `_send_response()`: assert the L3 chunk length before `ui_response_async()`. `_tx_len` is already advanced, so a frame `msg_tx_send()` rejects leaves the cursor past a chunk the `RESEND_REQ` buffers never recorded.
- The Secure Clock frequency monitor could raise a false alarm while the system oscillator is stopped for sleep and while it ramps back up. Its alarm channel is now masked before going to sleep, and the monitor is cleared before the channel is enabled again. Applied to both `main_soft_sleep()` and `main_sleep()`. Needs a new `sec_cntr_get_active_sensors()` from the SDK.
- Make the member `alarm_detected` of `main_state_t` `volatile`, as it is set in ISRs.
- `os_alarm()`: use `ARCH_READ_RETURN_ADDRESS` macro instead of plain `asm` to read the `ra` register.
- PTRNG: fix ignored return value of `ptrng_read()`. Now, alarm is entered on `TS_FALSE` during:
    1. initialization phase where PRNG is seeded,
    2. R_Mem_Data_Write, Random_Value_Get, ECC_Key_Generate and ECC_Key_Store L3 commands.
- `cmd_l3_init()`: add `ts_bool` return value and propagate return value of `tls_init()`.
- `main()`: go to alarm if `cmd_l3_init()` fails.
- `cmd_l3_task()`: if `secchnl_encrypt()` fails, go to alarm.
- `_ui_rx_callback()`: check the handler's claimed L2 response length against `TS_L2_MAX_LEN_DATA` before the `(u8)` cast, which turned both an overflow of `response.data` and an over-claimed length into a plausible one.
- `CMD_EXECUTE()`: `_Static_assert` that the L2 output struct fits into `response.data`, as `CMD_L3_EXECUTE()` already does for `_result_buffer`.
- `ts_l2_get_log_req()` and `os_alarm()`: bound `debug_fetch()` by `sizeof()` of the destination instead of `TS_L2_MAX_LEN_DATA`.
- `ts_l2_get_info_req()`: the two `output->object` size checks are `_Static_assert` instead of `OS_ASSERT`, as both compare compile-time constants.
- `_ui_rx_callback()`: `response` is `static`, so a handler overrun cannot reach this function's own saved `ra`. Does not prevent an overrun, only keeps it off the return path.
- `session_close()`: a failed MBIST erase of the sensitive data is logged now instead of being ignored (`os_alarm()` cannot be called from there, because it calls `session_close()` itself).
- Fix CHIP_STATUS initialization sequence by moving `spi_set_chip_status(TS_CHIP_ST_IDLE)` to the beginning of `main()`.
- Via SDK: `soc_ctrl_sleep_enter()` refuses to stop the oscillator while a SPI transfer is in progress; without it the CHIP_STATUS reordering above could leave the chip with a stopped oscillator that no further request can restart.
- Main loop in `main()`: skip the sleep prologue and use `os_sleep()` while a host SPI transfer is in progress, instead of suspending OTP and resetting the frequency monitor only to undo it when `soc_ctrl_sleep_enter()` declines to sleep.
- `secchnl_reset()`: erase context with `memerase_safe()` instead of `memzero_safe()`, initialize specific members to defined values.
- `secchnl_reset()`: wake up SCB and CPB before writing their registers, suspend after.
- `session_close()`: erase the FSS RAM buffer via the `FLUSH_RAM` FSS command instead of MBIST, which can corrupt a later read of the same MAC-and-Destroy slot.
- `session_close()`, `session_erase()`: wake up CPB before calling `cpb_clear_descriptors()` and suspend it after.
- `session_update_privileges()`: clear the whole CPB descriptor memory before programming it.
- Reboot via `Startup_Req`: close the session via `session_close()` right before `os_reset()`.
- Sleep via `Sleep_Req`: close the session via `session_close()` when the sleep is taken, not when it is requested.
- `ts_l3_mcounter_init()`, `ts_l3_mcounter_update()` and `ts_l3_mcounter_get()`: validate `MCOUNTER_INDEX` at its full `u16` width before narrowing it to `u8`, as defence in depth. The CPB already rejects an out-of-range index with `UNAUTHORIZED` before the command reaches FW, so the case should be unreachable; without the check an index whose low byte happened to be a valid counter id - `0x0100`, `0xFF00`, `0x010F` - would be truncated past `_id_valid()` and silently address a real counter.

## [2.1.0] - 2026-07-21

### Changed
- bump SDK (`edb_init()` renamed to `edb_init_cfg()`, resend-request stream API).
- PTRNG online test threshold update for reliability improvement.

### Fixed
- `Resend_Req` arriving during a multi-chunk L3 result could double-encrypt the result (second AES-GCM tag) or prematurely advance to the next chunk.
- Docs(User API): fixed typo in reset value of CFG_GPO register.
- Via SDK: writes to FLASH `CONFIG[PAGE]` were ignored after the ECO change; the FSS config now sets `FSS_EN`, waits for `STATUS[IDLE]`, then writes `CONFIG` (`PAGE` is read-only while not idle).
- Via SDK: SPI ISR/main shared state made `volatile` so it survives LTO (ETR01FW-278).
- Via SDK: flush the Serial Subsystem request queue right before `CHIP_STATUS.READY` is first set, and drop the SS reset from `spi_ll_init()` (READY is fully defined by POR reset).

## [2.0.0] - 2025-11-18

### Changed
- API: increase size of User Data slot to 475 Bytes
- API: changed L3 error result codes (name changes and added `TS_L3_RESULT_HARDWARE_FAIL`)
- added OTP write verification for I-config and pairing key write
- added OTP programming pulse configuration (using `OTP_ADDR_TIMING`)

### Fixed
- Response to `STARTUP_REQ` could be incomplete
- session closed immediately after L2 `Sleep_Req` (avoid processing L3 command send instantly after `Sleep_Req`)
- `Resend_Req` sometimes returned second previous L3 chunk

## [1.0.1] - 2025-09-25

### Fixed
- reorder firmware update package data to prevent device bricking from an interrupted update

## [1.0.0] - 2025-07-16

### Changed
- Added multiple null-pointer and other checks for function parameters 
- Multiple cosmetic changes and refactoring
- Clear FLASH RAM buffer after encrypted write command

### Fixed
- `MMACANDD` reset took 20ms waiting to timeout (now instant)
- `printf()` one byte buffer overflow (when filled)
- `os_delay()` could be skipped on timer overflow (once in 49 days of running)

## [0.5.0] - 2025-07-03

### Changed
- Allow EdDSA sing L3 command with empty message 
- add use of MBIST for clear peripheral memories when session closed or alarm

### Fixed
- respond with `GEN_ERR` status to L3 command with invalid length
- `TS_L2_STARTUP_REQ_STARTUP_ID_MAINTENANCE_REBOOT` returns `RESP_DISABLED` when disabled by CO


## [0.4.0] - 2025-06-13

### Changed

- Power optimization, idle down below 2mA and sleep below 1mA.

### Fixed

- Missing FLASH trim after wake-up from sleep.
- Get log request returns zeros when the log is disabled.

## [0.3.1] - 2025-05-09

