// GENERATED ON 2026-07-17 12:39:09.830581
// BY API_GENERATOR VERSION 1.7
// INPUT FILE: 6F0E812E895FBC4B56CF4781CEFCA0DC85A37A3F082AEAE65F9E8F4F45033A07
//
// Copyright 2024 TropicSquare
// SPDX-License-Identifier: Apache-2.0

#ifndef TROPIC01_L3_API_H
#define TROPIC01_L3_API_H

#include "type.h"


/************************************* Ping ************************************
 * A dummy command to check the Secure Channel Session communication.
*******************************************************************************/

// Ping
#define TS_L3_PING 0x01

typedef struct {
    u8 result; // Result status indication
    u8 data_out[4096]; // Data out
    /*
    The output data (loopback of the DATA_IN L3 Field).
    */
} __attribute__((__packed__)) ts_l3_ping_output_t;

typedef struct {
    u8 command; // Command Identifier
    u8 data_in[4096]; // Data in
    /*
    The input data
    */
} __attribute__((__packed__)) ts_l3_ping_input_t;

ts_l3_result_t ts_l3_ping(ts_l3_ping_output_t *output, ts_l3_ping_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/****************************** Pairing_Key_Write ******************************
 * Command to write the X25519 public key to a Pairing Key slot.
*******************************************************************************/

// Write Pairing key slot
#define TS_L3_PAIRING_KEY_WRITE 0x10

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_pairing_key_write_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // Slot to write in
    /*
    The Pairing Key slot. Valid values are 0 - 3.
    */
    # define TS_L3_PAIRING_KEY_WRITE_SLOT_PAIRING_KEY_SLOT_0 0 // Corresponds to $S_{H0Pub}$.
    # define TS_L3_PAIRING_KEY_WRITE_SLOT_PAIRING_KEY_SLOT_1 1 // Corresponds to $S_{H1Pub}$.
    # define TS_L3_PAIRING_KEY_WRITE_SLOT_PAIRING_KEY_SLOT_2 2 // Corresponds to $S_{H2Pub}$.
    # define TS_L3_PAIRING_KEY_WRITE_SLOT_PAIRING_KEY_SLOT_3 3 // Corresponds to $S_{H3Pub}$.
    u8 padding; // Padding
    /*
    The padding by dummy data.
    */
    u8 s_hipub[32]; // Public Key
    /*
    The X25519 public key to be written in the Pairing Key slot specified in the SLOT field.
    */
} __attribute__((__packed__)) ts_l3_pairing_key_write_input_t;

ts_l3_result_t ts_l3_pairing_key_write(ts_l3_pairing_key_write_output_t *output, ts_l3_pairing_key_write_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* Pairing_Key_Read ******************************
 * Command to read the X25519 public key from a Pairing Key slot.
*******************************************************************************/

// Read Pairing key slot
#define TS_L3_PAIRING_KEY_READ 0x11

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u8 s_hipub[32]; // Public Key
    /*
    The X25519 public key to be written in the Pairing Key slot specified in the SLOT field.
    */
} __attribute__((__packed__)) ts_l3_pairing_key_read_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // Slot to Read
    /*
    The Pairing Key slot. Valid values are 0 - 3.
    */
    # define TS_L3_PAIRING_KEY_READ_SLOT_PAIRING_KEY_SLOT_0 0 // Corresponds to $S_{H0Pub}$.
    # define TS_L3_PAIRING_KEY_READ_SLOT_PAIRING_KEY_SLOT_1 1 // Corresponds to $S_{H1Pub}$.
    # define TS_L3_PAIRING_KEY_READ_SLOT_PAIRING_KEY_SLOT_2 2 // Corresponds to $S_{H2Pub}$.
    # define TS_L3_PAIRING_KEY_READ_SLOT_PAIRING_KEY_SLOT_3 3 // Corresponds to $S_{H3Pub}$.
} __attribute__((__packed__)) ts_l3_pairing_key_read_input_t;

ts_l3_result_t ts_l3_pairing_key_read(ts_l3_pairing_key_read_output_t *output, ts_l3_pairing_key_read_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/**************************** Pairing_Key_Invalidate ***************************
 * Command to invalidate the X25519 public key in a Pairing Key slot.
*******************************************************************************/

// Invalidate Pairing Key in a slot
#define TS_L3_PAIRING_KEY_INVALIDATE 0x12

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_pairing_key_invalidate_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // Slot to Invalidate
    /*
    The Pairing Key slot. Valid values are 0 - 3.
    */
    # define TS_L3_PAIRING_KEY_INVALIDATE_SLOT_PAIRING_KEY_SLOT_0 0 // Corresponds to $S_{H0Pub}$.
    # define TS_L3_PAIRING_KEY_INVALIDATE_SLOT_PAIRING_KEY_SLOT_1 1 // Corresponds to $S_{H1Pub}$.
    # define TS_L3_PAIRING_KEY_INVALIDATE_SLOT_PAIRING_KEY_SLOT_2 2 // Corresponds to $S_{H2Pub}$.
    # define TS_L3_PAIRING_KEY_INVALIDATE_SLOT_PAIRING_KEY_SLOT_3 3 // Corresponds to $S_{H3Pub}$.
} __attribute__((__packed__)) ts_l3_pairing_key_invalidate_input_t;

ts_l3_result_t ts_l3_pairing_key_invalidate(ts_l3_pairing_key_invalidate_output_t *output, ts_l3_pairing_key_invalidate_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** R_Config_Write *******************************
 * Command to write a single CO to R-Config.
*******************************************************************************/

// Write R-Config
#define TS_L3_R_CONFIG_WRITE 0x20

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_r_config_write_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 address; // Configuration object address
    /*
    The CO address offset for TROPIC01 to compute the actual CO address.
    */
    u8 padding; // Padding
    /*
    The padding by dummy data.
    */
    u32 value; // Configuration object value
    /*
    The CO value to write in the computed address.
    */
} __attribute__((__packed__)) ts_l3_r_config_write_input_t;

ts_l3_result_t ts_l3_r_config_write(ts_l3_r_config_write_output_t *output, ts_l3_r_config_write_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** R_Config_Read ********************************
 * Command to read a single CO from R-Config.
*******************************************************************************/

// Read R-Config
#define TS_L3_R_CONFIG_READ 0x21

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u32 value; // Configuration object value
    /*
    The CO value TROPIC01 read from the computed address.
    */
} __attribute__((__packed__)) ts_l3_r_config_read_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 address; // Configuration object address
    /*
    The CO address offset for TROPIC01 to compute the actual CO address.
    */
} __attribute__((__packed__)) ts_l3_r_config_read_input_t;

ts_l3_result_t ts_l3_r_config_read(ts_l3_r_config_read_output_t *output, ts_l3_r_config_read_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** R_Config_Erase *******************************
 * Command to erase the whole R-Config (convert the bits of all CO to 1).
*******************************************************************************/

// Erase R-Config
#define TS_L3_R_CONFIG_ERASE 0x22

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_r_config_erase_output_t;

typedef struct {
    u8 command; // Command Identifier
} __attribute__((__packed__)) ts_l3_r_config_erase_input_t;

ts_l3_result_t ts_l3_r_config_erase(ts_l3_r_config_erase_output_t *output, ts_l3_r_config_erase_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** I_Config_Write *******************************
 * Command to write a single bit of CO (from I-Config) from 1 to 0.
*******************************************************************************/

// Write I-Config
#define TS_L3_I_CONFIG_WRITE 0x30

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_i_config_write_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 address; // Configuration object address
    /*
    The CO address offset for TROPIC01 to compute the actual CO address.
    */
    u8 bit_index; // Bit to write.
    /*
    The bit to write from 1 to 0. Valid values are 0-31.
    */
} __attribute__((__packed__)) ts_l3_i_config_write_input_t;

ts_l3_result_t ts_l3_i_config_write(ts_l3_i_config_write_output_t *output, ts_l3_i_config_write_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** I_Config_Read ********************************
 * Command to read a single CO from I-Config.
*******************************************************************************/

// Read I-Config
#define TS_L3_I_CONFIG_READ 0x31

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u32 value; // Configuration object value
    /*
    The CO value TROPIC01 read from the computed address.
    */
} __attribute__((__packed__)) ts_l3_i_config_read_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 address; // Configuration object address
    /*
    The CO address offset for TROPIC01 to compute the actual CO address.
    */
} __attribute__((__packed__)) ts_l3_i_config_read_input_t;

ts_l3_result_t ts_l3_i_config_read(ts_l3_i_config_read_output_t *output, ts_l3_i_config_read_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* R_Mem_Data_Write ******************************
 * Command to write general purpose data in a slot from the User Data partition in R-Memory.
*******************************************************************************/

// Write User data
#define TS_L3_R_MEM_DATA_WRITE 0x40

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_r_mem_data_write_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 udata_slot; // Slot to write
    /*
    The slot of the User Data partition. Valid values are 0 - 511.
    */
    u8 padding; // Padding
    /*
    The padding by dummy data.
    */
    u8 data[475]; // Data to write
    /*
    The data stream to be written in the slot specified in the UDATA_SLOT L3 field.
    */
} __attribute__((__packed__)) ts_l3_r_mem_data_write_input_t;

ts_l3_result_t ts_l3_r_mem_data_write(ts_l3_r_mem_data_write_output_t *output, ts_l3_r_mem_data_write_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* R_Mem_Data_Read *******************************
 * Command to read the general purpose data from a slot of the User Data partition in R-Memory.
*******************************************************************************/

// Read User data
#define TS_L3_R_MEM_DATA_READ 0x41

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u8 data[475]; // Data to read
    /*
    The data stream read from the slot specified in the UDATA_SLOT L3 field.
    */
} __attribute__((__packed__)) ts_l3_r_mem_data_read_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 udata_slot; // Slot to read
    /*
    The slot of the User Data partition. Valid values are 0 - 511.
    */
} __attribute__((__packed__)) ts_l3_r_mem_data_read_input_t;

ts_l3_result_t ts_l3_r_mem_data_read(ts_l3_r_mem_data_read_output_t *output, ts_l3_r_mem_data_read_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* R_Mem_Data_Erase ******************************
 * Command to erase a slot from the User Data partition in R-Memory.
*******************************************************************************/

// Erase User data
#define TS_L3_R_MEM_DATA_ERASE 0x42

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_r_mem_data_erase_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 udata_slot; // Slot to erase
    /*
    The slot of the User Data partition. Valid values are 0 - 511.
    */
} __attribute__((__packed__)) ts_l3_r_mem_data_erase_input_t;

ts_l3_result_t ts_l3_r_mem_data_erase(ts_l3_r_mem_data_erase_output_t *output, ts_l3_r_mem_data_erase_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* Random_Value_Get ******************************
 * Command to get random numbers generated by TRNG2.
*******************************************************************************/

// Get random numbers
#define TS_L3_RANDOM_VALUE_GET 0x50

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u8 random_data[255]; // Random data
    /*
    The random data from TRNG2 in the number of bytes specified in the N_BYTES L3 Field.
    */
} __attribute__((__packed__)) ts_l3_random_value_get_output_t;

typedef struct {
    u8 command; // Command Identifier
    u8 n_bytes; // Number of bytes to get.
    /*
    The number of random bytes to get.
    */
} __attribute__((__packed__)) ts_l3_random_value_get_input_t;

ts_l3_result_t ts_l3_random_value_get(ts_l3_random_value_get_output_t *output, ts_l3_random_value_get_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* ECC_Key_Generate ******************************
 * Command to generate an ECC Key and store the key in a slot from the ECC Keys partition in R-Memory.
*******************************************************************************/

// Generate ECC Key
#define TS_L3_ECC_KEY_GENERATE 0x60

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_ecc_key_generate_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot to write the generated key. Valid values are 0 - 31.
    */
    u8 curve; // Elliptic Curve
    /*
    The Elliptic Curve the key is generated from.
    */
    # define TS_L3_ECC_KEY_GENERATE_CURVE_P256 1 // P256 Curve - 64-byte long public key.
    # define TS_L3_ECC_KEY_GENERATE_CURVE_ED25519 2 // Ed25519 Curve - 32-byte long public key.
} __attribute__((__packed__)) ts_l3_ecc_key_generate_input_t;

ts_l3_result_t ts_l3_ecc_key_generate(ts_l3_ecc_key_generate_output_t *output, ts_l3_ecc_key_generate_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** ECC_Key_Store ********************************
 * Command to store an ECC Key in a slot from the ECC Keys partition in R-Memory.
*******************************************************************************/

// Store ECC Key
#define TS_L3_ECC_KEY_STORE 0x61

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_ecc_key_store_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot to write the K L3 Field. Valid values are 0 - 31.
    */
    u8 curve; // The type of Elliptic Curve the K L3 Field belongs to.
    /*
    The Elliptic Curve the key is generated from.
    */
    # define TS_L3_ECC_KEY_STORE_CURVE_P256 1 // P256 Curve - 64-byte long public key.
    # define TS_L3_ECC_KEY_STORE_CURVE_ED25519 2 // Ed25519 Curve - 32-byte long public key.
    u8 padding[12]; // Padding
    /*
    The padding by dummy data.
    */
    u8 k[32]; // Key to store
    /*
    The ECC Key to store. The key must be a member of the field given by the curve specified in the CURVE L3 Field.
    */
} __attribute__((__packed__)) ts_l3_ecc_key_store_input_t;

ts_l3_result_t ts_l3_ecc_key_store(ts_l3_ecc_key_store_output_t *output, ts_l3_ecc_key_store_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/********************************* ECC_Key_Read ********************************
 * Command to read the public ECC Key from a slot of the ECC Keys partition in R-Memory.
*******************************************************************************/

// Read Public part of ECC Key
#define TS_L3_ECC_KEY_READ 0x62

typedef struct {
    u8 result; // Result status indication
    u8 curve; // Elliptic Curve
    /*
    The type of Elliptic Curve public key returned.
    */
    # define TS_L3_ECC_KEY_READ_CURVE_P256 1 // P256 Curve - 64-byte long public key.
    # define TS_L3_ECC_KEY_READ_CURVE_ED25519 2 // Ed25519 Curve - 32-byte long public key.
    u8 origin; // Origin of the key.
    /*
    The origin of the key.
    */
    # define TS_L3_ECC_KEY_READ_ORIGIN_ECC_KEY_GENERATE 1 // The key is from key generation on the device.
    # define TS_L3_ECC_KEY_READ_ORIGIN_ECC_KEY_STORE 2 // The key is from key storage in the device.
    u8 padding[13]; // Padding
    /*
    The padding by dummy data.
    */
    u8 pub_key[64]; // Public Key
    /*
    The public key from the ECC Key slot as specified in the SLOT L3 Field.
    */
} __attribute__((__packed__)) ts_l3_ecc_key_read_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot to read the public ECC Key from. Valid values are 0 - 31.
    */
} __attribute__((__packed__)) ts_l3_ecc_key_read_input_t;

ts_l3_result_t ts_l3_ecc_key_read(ts_l3_ecc_key_read_output_t *output, ts_l3_ecc_key_read_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** ECC_Key_Erase ********************************
 * Command to erase an ECC Key from a slot in the ECC Keys partition in R-Memory.
*******************************************************************************/

// Erase ECC Key slot
#define TS_L3_ECC_KEY_ERASE 0x63

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_ecc_key_erase_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot to erase. Valid values are 0 - 31.
    */
} __attribute__((__packed__)) ts_l3_ecc_key_erase_input_t;

ts_l3_result_t ts_l3_ecc_key_erase(ts_l3_ecc_key_erase_output_t *output, ts_l3_ecc_key_erase_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/********************************** ECDSA_Sign *********************************
 * Command to sign a message hash with an ECDSA algorithm.
*******************************************************************************/

// ECDSA Sign
#define TS_L3_ECDSA_SIGN 0x70

typedef struct {
    u8 result; // Result status indication
    u8 padding[15]; // Padding
    /*
    The padding by dummy data.
    */
    u8 r[32]; // ECDSA Signature - R part
    /*
    ECDSA signature - The R part
    */
    u8 s[32]; // ECDSA Signature - S part
    /*
    ECDSA signature - The S part
    */
} __attribute__((__packed__)) ts_l3_ecdsa_sign_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot (from the ECC Keys partition in R-Memory) to read the key for ECDSA signing.
    */
    u8 padding[13]; // Padding
    /*
    The padding by dummy data.
    */
    u8 msg_hash[32]; // Hash of the Message to sign.
    /*
    The hash of the message to sign (max size of 32 bytes).
    */
} __attribute__((__packed__)) ts_l3_ecdsa_sign_input_t;

ts_l3_result_t ts_l3_ecdsa_sign(ts_l3_ecdsa_sign_output_t *output, ts_l3_ecdsa_sign_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/********************************** EDDSA_Sign *********************************
 * Command to sign a message with an EdDSA algorithm.
*******************************************************************************/

// EDDSA Sign
#define TS_L3_EDDSA_SIGN 0x71

typedef struct {
    u8 result; // Result status indication
    u8 padding[15]; // Padding
    /*
    The padding by dummy data.
    */
    u8 r[32]; // EDDSA Signature - R part
    /*
    EdDSA signature - The R part
    */
    u8 s[32]; // EDDSA Signature - S part
    /*
    EdDSA signature - The S part
    */
} __attribute__((__packed__)) ts_l3_eddsa_sign_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // ECC Key slot
    /*
    The slot (from the ECC Keys partition in R-Memory) to read the key for EdDSA signing.
    */
    u8 padding[13]; // Padding
    /*
    The padding by dummy data.
    */
    u8 msg[4096]; // Message to sign.
    /*
    The message to sign (max size of 4096 bytes).
    */
} __attribute__((__packed__)) ts_l3_eddsa_sign_input_t;

ts_l3_result_t ts_l3_eddsa_sign(ts_l3_eddsa_sign_output_t *output, ts_l3_eddsa_sign_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************** MCounter_Init ********************************
 * Command to initialize the Monotonic Counter.
*******************************************************************************/

// Monotonic Counter init
#define TS_L3_MCOUNTER_INIT 0x80

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_mcounter_init_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 mcounter_index; // Index of Monotonic Counter
    /*
    The index of the Monotonic Counter to initialize. Valid values are 0 - 15.
    */
    u8 padding; // Padding
    /*
    The padding by dummy data.
    */
    u32 mcounter_val; // Initialization value.
    /*
    The initialization value of the Monotonic Counter.
    */
} __attribute__((__packed__)) ts_l3_mcounter_init_input_t;

ts_l3_result_t ts_l3_mcounter_init(ts_l3_mcounter_init_output_t *output, ts_l3_mcounter_init_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* MCounter_Update *******************************
 * Command to update the Monotonic Counter (decrement by 1).
*******************************************************************************/

// Monotonic Counter update
#define TS_L3_MCOUNTER_UPDATE 0x81

typedef struct {
    u8 result; // Result status indication
} __attribute__((__packed__)) ts_l3_mcounter_update_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 mcounter_index; // Index of Monotonic Counter
    /*
    The index of the Monotonic Counter to update. Valid values are 0 - 15.
    */
} __attribute__((__packed__)) ts_l3_mcounter_update_input_t;

ts_l3_result_t ts_l3_mcounter_update(ts_l3_mcounter_update_output_t *output, ts_l3_mcounter_update_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/********************************* MCounter_Get ********************************
 * Command to get the value of the Monotonic Counter.
*******************************************************************************/

// Read Monotonic Counter
#define TS_L3_MCOUNTER_GET 0x82

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u32 mcounter_val; // Initialization value.
    /*
    The value of the Monotonic Counter specified by the MCOUNTER_INDEX L3 Field.
    */
} __attribute__((__packed__)) ts_l3_mcounter_get_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 mcounter_index; // Index of Monotonic Counter
    /*
    The index of the Monotonic Counter to get the value of. Valid index values are 0 - 15.
    */
} __attribute__((__packed__)) ts_l3_mcounter_get_input_t;

ts_l3_result_t ts_l3_mcounter_get(ts_l3_mcounter_get_output_t *output, ts_l3_mcounter_get_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

/******************************* MAC_And_Destroy *******************************
 * Command to execute the MAC-and-Destroy sequence.
*******************************************************************************/

// MAC-and-Destroy
#define TS_L3_MAC_AND_DESTROY 0x90

typedef struct {
    u8 result; // Result status indication
    u8 padding[3]; // Padding
    /*
    The padding by dummy data.
    */
    u8 data_out[32]; // Output data
    /*
    The data output from the MAC-and-Destroy sequence.
    */
} __attribute__((__packed__)) ts_l3_mac_and_destroy_output_t;

typedef struct {
    u8 command; // Command Identifier
    u16 slot; // Mac-and-Destroy slot
    /*
    The slot (from the MAC-and-Destroy data partition in R-Memory) to execute the MAC_And_Destroy sequence. Valid values are 0 - 127.
    */
    u8 padding; // Padding
    /*
    The padding by dummy data.
    */
    u8 data_in[32]; // Input data
    /*
    The data input for the MAC-and-Destroy sequence.
    */
} __attribute__((__packed__)) ts_l3_mac_and_destroy_input_t;

ts_l3_result_t ts_l3_mac_and_destroy(ts_l3_mac_and_destroy_output_t *output, ts_l3_mac_and_destroy_input_t *input, ts_l3_len_t input_len) TS_CHECK_RETVAL;

#endif // !TROPIC01_L3_API_H
