/**
 * @file kdb_config.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief KDB (Key Distribution Block) configuration module for KDB driver.
 * 
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

 #include "common.h"
 #include "otp.h"
 #include "kdb.h"
 #include "kdb_config.h"

#define KEY_ADDR_S_H_0_PUB      (OTP_MEMORY_OTP_MEMORY_BLOCK_BASE_ADDR + LAYOUT_OTP_ADDR_S_H_PUB)
#define KEY_ADDR_K_FXA          (OTP_MEMORY_OTP_MEMORY_BLOCK_BASE_ADDR + LAYOUT_OTP_ADDR_K_FXA)
#define KEY_ADDR_K_FXB          (OTP_MEMORY_OTP_MEMORY_BLOCK_BASE_ADDR + LAYOUT_OTP_ADDR_K_FXB)
#define KEY_ADDR_S_T_PRIV       (OTP_MEMORY_OTP_MEMORY_BLOCK_BASE_ADDR + LAYOUT_OTP_ADDR_S_T_PRIV)
#define KEY_ADDR_S_T_PUB        (OTP_MEMORY_OTP_MEMORY_BLOCK_BASE_ADDR + LAYOUT_OTP_ADDR_S_T_PUB)

#define KEY_ADDR_ECC            (FSS_FMM_BASE_ADDR + 0x68000)


/**
 * @name Don't care defines
 */
///@{
#define DONT_CARE_INT           0
#define DONT_CARE_BOOL          1
///@}

#define _KDB_CONFIG_ITEMS (7)


 /**
 * @brief Key Distribution Block configuration
 */
const kdb_config_t kdb_config = {
    .mode               = KDB_NORMAL_MODE,
    .debug_wait         = 0,
    .debug_cb           = NULL
};

// Configuration memory entries according to Tropic01 functional specification:
//  - 18.1.1 - Key types
//  - 12.1   - Flash Memory Layout
//  - 12.2   - OTP Memory Layout
const kdb_cfg_mem_entry_t KDB_CONFIG[_KDB_CONFIG_ITEMS] = {

    // STPriv - Tropic01 Static Private X25519 key for Secure Channel Session
    //          256 bit key located only in OTP, single slot
    {
        .key_type                   = KDB_KEY_TYPE_STPRIV,
        .puf_offset                 = DONT_CARE_INT,
        .slot_size_exp              = 0,
        .puf_low_part               = DONT_CARE_BOOL,
        .key_base_address           = KEY_ADDR_S_T_PRIV,
        .puf_challenge              = DONT_CARE_INT,
    },

    // STPub - Tropic01 Static Public X25519 key for Secure Channel Session
    //         256 bit key located only in OTP, single slot
    {
        .key_type                   = KDB_KEY_TYPE_STPUB,
        .puf_offset                 = DONT_CARE_INT,
        .slot_size_exp              = 0,
        .puf_low_part               = DONT_CARE_BOOL,
        .key_base_address           = KEY_ADDR_S_T_PUB,
        .puf_challenge              = DONT_CARE_INT,
    },

    // SHxPub - Tropic01 Session Public X25519 key for Secure Channel Session
    //          256 bit key located only in OTP, 4 slots
    {
        .key_type                   = KDB_KEY_TYPE_SHIPUB,
        .puf_offset                 = DONT_CARE_INT,
        .slot_size_exp              = 5,
        .puf_low_part               = DONT_CARE_BOOL,
        .key_base_address           = KEY_ADDR_S_H_0_PUB,
        .puf_challenge              = DONT_CARE_INT,
    },

    // KFXA - Key for MAC-And-Destroy F1 KMAC
    //        256 bit key - 128 bits from OTP, 128 bits from PUF, single slot
    //
    {
        .key_type                  = KDB_KEY_TYPE_KFXA,
        .puf_offset                = 0x10,            // LSB 16B from OTP, MSB from PUF
        .slot_size_exp             = 8,
        .puf_low_part              = 0,
        .key_base_address          = KEY_ADDR_K_FXA,
        .puf_challenge             = LAYOUT_OTP_ADDR_KFA_PUF_CHALLENGE,  //OPT address of the challenge       
    },

    // KFXB - Key for MAC-And-Destroy F2 KMAC
    //        256 bit key - 128 bits from OTP, 128 bits from PUF, single slot
    {
        .key_type                  = KDB_KEY_TYPE_KFXB,
        .puf_offset                = 0x10,     // LSB 16B bits from OTP, MSB from PUF
        .slot_size_exp             = 8,
        .puf_low_part              = 0,
        .key_base_address          = KEY_ADDR_K_FXB,
        .puf_challenge             = LAYOUT_OTP_ADDR_KFB_PUF_CHALLENGE,  //OPT address of the challenge   
    },

    // ECC Key - Keys for Elliptic Curve Cryptography
    //           256 bit keys from Flash, 32 user slots, 64 physical slots, mapping in SPECT
    //           Flash slots are 512 byte large.
    {
        .key_type                  = KDB_KEY_TYPE_ECC,
        .puf_offset                = DONT_CARE_INT,
        .slot_size_exp             = 9,
        .puf_low_part              = DONT_CARE_BOOL,
        .key_base_address          = KEY_ADDR_ECC,
        .puf_challenge             = DONT_CARE_INT,
    },

    //  K_FENC - Keys for Flash encryption
    //           128 bit keys, whole key from PUF, 1024 slots in Flash are mapped to
    //           256 key slots. Consecutive 4 Flash slots are encrypted by equal Key.
    {
        .key_type                  = KDB_KEY_TYPE_KFENC,
        .puf_offset                = 0x7F,             // End of slot so that everything goes from PUF
        .slot_size_exp             = 7,
        .puf_low_part              = 1,
        .key_base_address          = DONT_CARE_INT,
        .puf_challenge             = LAYOUT_OTP_ADDR_FENC_PUF_CHALLENGE,  //OPT address of the challenge 
    },
};


void kdb_config_init(void)
{
    kdb_cfg_mem_entry_t config[_KDB_CONFIG_ITEMS];

    memcpy(config, KDB_CONFIG, sizeof(KDB_CONFIG));

    u32 addr;

    for (int i = 0; i < _KDB_CONFIG_ITEMS; i++) {

        addr = config[i].puf_challenge;

        if (addr != DONT_CARE_INT) {
            config[i].puf_challenge = otp_read_word(addr);
        }        
    }

    kdb_init(&kdb_config, &(config[0]), _KDB_CONFIG_ITEMS);

}
