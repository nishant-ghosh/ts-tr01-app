// GENERATED ON 2026-07-17 12:39:08.084979
// BY API_GENERATOR VERSION 1.7
// INPUT FILE: 9CF2A59F9B6E0743DC728418568F484547B5FF3523B77846793EAD107CEE1B39
//
// Copyright 2024 TropicSquare
// SPDX-License-Identifier: Apache-2.0

#ifndef TROPIC01_L2_API_H
#define TROPIC01_L2_API_H

#include "type.h"


/********************************* Get_Info_Req ********************************
 * Request to obtain information about TROPIC01.
*******************************************************************************/

// Obtain information about TROPIC01
#define TS_L2_GET_INFO_REQ 0x01

typedef struct {
    u8 object[128];
    /*
    The data content of the requested object block.
    */
} __attribute__((__packed__)) ts_l2_get_info_req_output_t;

typedef struct {
    u8 object_id;
    /*
    The Identifier of the requested object.
    */
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_X509_CERTIFICATE 0 // The X.509 Certificate Store (object size 3840B).
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_CHIP_ID 1 // The chip ID - the chip silicon revision and unique device ID (object size 128B).
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_RISCV_FW_VERSION 2 // Current version of RISC-V FW (object size 4B)
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_SPECT_FW_VERSION 4 // Current version of SPECT FW (object size 4B)
    u8 block_index; // The index of the 128B long block to request.
    /*
    X509_CERTIFICATE: index of the 128B certificate block 0 - 29
    CHIP_ID, *_FW_VERSION: do not care
    */
} __attribute__((__packed__)) ts_l2_get_info_req_input_t;

ts_l2_result_t ts_l2_get_info_req(ts_l2_get_info_req_output_t *output, ts_l2_get_info_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/******************************** Handshake_Req ********************************
 * Request to execute a Secure Channel Handshake and establish a new Secure Channel Session (TROPIC01 moves to Secure Channel Mode).
*******************************************************************************/

// Start new Secure Channel Handshake
#define TS_L2_HANDSHAKE_REQ 0x02

typedef struct {
    u8 e_tpub[32]; // Ephemeral Key of TROPIC01.
    /*
    TROPIC01's X25519 Ephemeral key.
    */
    u8 t_tauth[16]; // Authentication Tag
    /*
    The Secure Channel Handshake Authentication Tag.
    */
} __attribute__((__packed__)) ts_l2_handshake_req_output_t;

typedef struct {
    u8 e_hpub[32]; // Ephemeral Key of Host MCU.
    /*
    The Host MCU's Ephemeral X25519 public key. A little endian encoding of the x-coordinate from the public Curve25519 point.
    */
    u8 pkey_index; // Pairing Key slot
    /*
    The index of the Pairing Key slot to establish a Secure Channel Session with (TROPIC01 fetches $S_{HiPub}$ from the Pairing Key slot specified in this field).
    */
    # define TS_L2_HANDSHAKE_REQ_PKEY_INDEX_PAIRING_KEY_SLOT_0 0 // Corresponds to $S_{H0Pub}$.
    # define TS_L2_HANDSHAKE_REQ_PKEY_INDEX_PAIRING_KEY_SLOT_1 1 // Corresponds to $S_{H1Pub}$.
    # define TS_L2_HANDSHAKE_REQ_PKEY_INDEX_PAIRING_KEY_SLOT_2 2 // Corresponds to $S_{H2Pub}$.
    # define TS_L2_HANDSHAKE_REQ_PKEY_INDEX_PAIRING_KEY_SLOT_3 3 // Corresponds to $S_{H3Pub}$.
} __attribute__((__packed__)) ts_l2_handshake_req_input_t;

ts_l2_result_t ts_l2_handshake_req(ts_l2_handshake_req_output_t *output, ts_l2_handshake_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/****************************** Encrypted_Cmd_Req ******************************
 * Request to execute an L3 Command.
*******************************************************************************/

// Execute L3 Command.
#define TS_L2_ENCRYPTED_CMD_REQ 0x04

typedef struct {
    u8 l3_chunk[252]; // L3 result.
    /*
    The encrypted L3 result or a chunk of it.
    */
} __attribute__((__packed__)) ts_l2_encrypted_cmd_req_output_t;

typedef struct {
    u8 l3_chunk[252]; // L3 command.
    /*
    The encrypted L3 command or a chunk of it.
    */
} __attribute__((__packed__)) ts_l2_encrypted_cmd_req_input_t;

ts_l2_result_t ts_l2_encrypted_cmd_req(ts_l2_encrypted_cmd_req_output_t *output, ts_l2_encrypted_cmd_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/************************** Encrypted_Session_Abt_Req **************************
 * Request to abort current Secure Channel Session and execution of L3 command (TROPIC01 moves to Idle Mode).
*******************************************************************************/

// Abort current Secure Channel Session.
#define TS_L2_ENCRYPTED_SESSION_ABT_REQ 0x08

typedef void ts_l2_encrypted_session_abt_req_output_t;

typedef void ts_l2_encrypted_session_abt_req_input_t;

ts_l2_result_t ts_l2_encrypted_session_abt_req(ts_l2_encrypted_session_abt_req_output_t *output, ts_l2_encrypted_session_abt_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/********************************** Resend_Req *********************************
 * Request for TROPIC01 to resend the last L2 Response.
*******************************************************************************/

// Resend last Response.
#define TS_L2_RESEND_REQ 0x10

typedef void ts_l2_resend_req_output_t;

typedef void ts_l2_resend_req_input_t;

ts_l2_result_t ts_l2_resend_req(ts_l2_resend_req_output_t *output, ts_l2_resend_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/********************************** Sleep_Req **********************************
 * Request for TROPIC01 to go to Sleep Mode.
*******************************************************************************/

// Move to Sleep
#define TS_L2_SLEEP_REQ 0x20

typedef void ts_l2_sleep_req_output_t;

typedef struct {
    u8 sleep_kind; // Sleep Kind
    /*
    The type of Sleep mode TROPIC01 moves to.
    */
    # define TS_L2_SLEEP_REQ_SLEEP_KIND_SLEEP_MODE 5 // Sleep Mode
} __attribute__((__packed__)) ts_l2_sleep_req_input_t;

ts_l2_result_t ts_l2_sleep_req(ts_l2_sleep_req_output_t *output, ts_l2_sleep_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/********************************* Startup_Req *********************************
 * Request for TROPIC01 to reset.
*******************************************************************************/

// Reset the chip.
#define TS_L2_STARTUP_REQ 0xb3

typedef void ts_l2_startup_req_output_t;

typedef struct {
    u8 startup_id; // The request ID
    # define TS_L2_STARTUP_REQ_STARTUP_ID_REBOOT 1 // Restart, then initialize as if a power-cycle was applied.
    # define TS_L2_STARTUP_REQ_STARTUP_ID_MAINTENANCE_REBOOT 3 // Restart, then initialize. Stay in Start-up mode and do not load the mutable FW from R-Memory.
} __attribute__((__packed__)) ts_l2_startup_req_input_t;

ts_l2_result_t ts_l2_startup_req(ts_l2_startup_req_output_t *output, ts_l2_startup_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

/********************************* Get_Log_Req *********************************
 * Get debug log message (for internal development purpose only).
 * Note: Logging is irreversibly disabled in CFG_DEBUG[FW_LOG_EN] during provisioning.
*******************************************************************************/

// Get debug log message
#define TS_L2_GET_LOG_REQ 0xa2

typedef struct {
    u8 log_msg[252]; // Debug log message
    /*
    Debug log message
    */
} __attribute__((__packed__)) ts_l2_get_log_req_output_t;

typedef void ts_l2_get_log_req_input_t;

ts_l2_result_t ts_l2_get_log_req(ts_l2_get_log_req_output_t *output, ts_l2_get_log_req_input_t *input, ts_l2_len_t input_len) TS_CHECK_RETVAL;

#endif // !TROPIC01_L2_API_H
