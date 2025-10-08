// GENERATED ON 2025-06-18 11:21:50.550301
// BY API_GENERATOR VERSION 1.7
// INPUT FILE: 561BB2C37494B1FD939517827E80B5BE89F64C85A2CE5B060AB2FE00424452C3
//
// Copyright 2024 TropicSquare
// SPDX-License-Identifier: Apache-2.0

#ifndef TROPIC01_L2_API_H
#define TROPIC01_L2_API_H

#include "type.h"


/********************************* Get_Info_Req ********************************
 * Request to obtain information about TROPIC01. The type of information obtained is distinguished by OBJECT_ID.
 * 
 * NOTE: If Start-up mode is active, TROPIC01 executes the immutable FW. Any version identification then has the highest bit set to 1.
 * SPECT_FW_VERSION then returns a dummy value of 0x80000000 because the SPECT FW is part of the immutable FW.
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
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_X509_CERTIFICATE 0 // The X.509 Certificate Store read from I-Memory and signed by Tropic Square.
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_CHIP_ID 1 // The chip ID - the chip silicon revision and unique device ID (max length of 128B).
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_RISCV_FW_VERSION 2 // The RISCV current running FW version (4 Bytes)
    # define TS_L2_GET_INFO_REQ_OBJECT_ID_SPECT_FW_VERSION 4 // The SPECT FW version (4 Bytes)
    u8 block_index; // The index of the 128 Byte long block to request
    /*
    In case the requested object is larger than 128B use chunk number.
    First chunk has index 0 and maximum value is 29 for 3840B Certificate Store .
    */
} __attribute__((__packed__)) ts_l2_get_info_req_input_t;

ts_l2_result_t ts_l2_get_info_req(ts_l2_get_info_req_output_t *output, ts_l2_get_info_req_input_t *input, ts_l2_len_t input_len);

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

ts_l2_result_t ts_l2_handshake_req(ts_l2_handshake_req_output_t *output, ts_l2_handshake_req_input_t *input, ts_l2_len_t input_len);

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

ts_l2_result_t ts_l2_encrypted_cmd_req(ts_l2_encrypted_cmd_req_output_t *output, ts_l2_encrypted_cmd_req_input_t *input, ts_l2_len_t input_len);

/************************** Encrypted_Session_Abt_Req **************************
 * Request to abort current Secure Channel Session and execution of L3 command (TROPIC01 moves to Idle Mode).
*******************************************************************************/

// Abort current Secure Channel Session.
#define TS_L2_ENCRYPTED_SESSION_ABT_REQ 0x08

typedef void ts_l2_encrypted_session_abt_req_output_t;

typedef void ts_l2_encrypted_session_abt_req_input_t;

ts_l2_result_t ts_l2_encrypted_session_abt_req(ts_l2_encrypted_session_abt_req_output_t *output, ts_l2_encrypted_session_abt_req_input_t *input, ts_l2_len_t input_len);

/********************************** Resend_Req *********************************
 * Request for TROPIC01 to resend the last L2 Response.
*******************************************************************************/

// Resend last Response.
#define TS_L2_RESEND_REQ 0x10

typedef void ts_l2_resend_req_output_t;

typedef void ts_l2_resend_req_input_t;

ts_l2_result_t ts_l2_resend_req(ts_l2_resend_req_output_t *output, ts_l2_resend_req_input_t *input, ts_l2_len_t input_len);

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

ts_l2_result_t ts_l2_sleep_req(ts_l2_sleep_req_output_t *output, ts_l2_sleep_req_input_t *input, ts_l2_len_t input_len);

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

ts_l2_result_t ts_l2_startup_req(ts_l2_startup_req_output_t *output, ts_l2_startup_req_input_t *input, ts_l2_len_t input_len);

/********************************* Get_Log_Req *********************************
 * Get log from FW running on RISCV CPU.
*******************************************************************************/

// Get FW log
#define TS_L2_GET_LOG_REQ 0xa2

typedef struct {
    u8 log_msg[255]; // Log message
    /*
    Log message of RISCV FW.
    */
} __attribute__((__packed__)) ts_l2_get_log_req_output_t;

typedef void ts_l2_get_log_req_input_t;

ts_l2_result_t ts_l2_get_log_req(ts_l2_get_log_req_output_t *output, ts_l2_get_log_req_input_t *input, ts_l2_len_t input_len);

#endif // !TROPIC01_L2_API_H
