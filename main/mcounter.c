/**
 * @file mcounter.c
 * @copyright Copyright (c) 2020-2025 Tropic Square s.r.o.
 * @brief Monotonic counters source file
 *
 * @license For the license see file LICENSE.txt file in the root directory of this source tree.
 */

#include "mcounter.h"
#include "flash.h"
#include "layout_flash_app.h"
#include "log.h"

LOG_DEF("MCNT");

#define _MCNT_ERR_ERASE_FAILED     1
/** @brief (+ ID) suddenly stopped working, data corrupted. */
#define _MCNT_ERR_DIED         0x100


#if (FLASH_SECTOR_SIZE != 512)
  #error "unsupported FLASH_SECTOR_SIZE code update needed"
#endif // FLASH_SECTOR_SIZE != 512

#if (MCOUNTER_ID_MAX > 31)
  #error "unsupported MCOUNTER_ID_MAX > 31, code update needed"
#endif // MCOUNTER_ID_MAX > 31

// we use 2 sectors per counter to be able do safe erase operation
// in case erase is needed we update shadow sector first to have backup and then update main sector
#define MCOUNTER_ADDRESS(id) (LAYOUT_FLASH_ADDR_MONOTONIC_COUNTERS + ((id) << 10))
#define MCOUNTER_ADDRESS_SHADOW(id) (MCOUNTER_ADDRESS(id) + FLASH_SECTOR_SIZE)
#define _BIT_WORDS ((FLASH_SECTOR_SIZE / sizeof(u32)) - 1)



typedef struct {
    /** @brief Base value from which is number of bits subtracted. */
    u32 base;
    u32 bits[_BIT_WORDS];
} mcounter_t;

static u32 enabled_mask = 0; /** @brief All counters disabled by default. */

static TS_CHECK_RETVAL ts_bool _id_valid(mcounter_id_t id)
{
    if ((id > MCOUNTER_ID_MAX)
  #if MCOUNTER_ID_MIN > 0
     || (id < MCOUNTER_ID_MIN)
  #endif // MCOUNTER_ID_MIN > 0
     )
    {
        return TS_FALSE;
    }
    return TS_TRUE;
}

static TS_CHECK_RETVAL ts_bool _id_enabled(mcounter_id_t id)
{
    return ((enabled_mask & (1UL << id)) ? TS_TRUE : TS_FALSE);
}

static void _id_enable(mcounter_id_t id)
{
    enabled_mask |= (1UL << id);
}

static void _id_disable(mcounter_id_t id)
{
    LOG_ERROR_NUM(_MCNT_ERR_DIED + id);
    enabled_mask &= ~(1UL << id);
}

static TS_CHECK_RETVAL ts_bool _empty(const u32 *buf, size_t size)
{
    size >>= 2; // bytes to words

    for (size_t i=0; i<size; i++)
    {
        if (buf[i] != MCOUNTER_EMPTY_VALUE)
        {
            return TS_FALSE;
        }
    }
    return TS_TRUE;
}

static TS_CHECK_RETVAL ts_bool _check_bit_field(const u32 *buf, size_t size)
{   // check if bit field is consistent == row of zeroes + row of ones
    u32 i = 0;

    size >>= 2; // bytes to words

    for (i=0; i<size; i++)
    {
        if (buf[i] != 0)
        {
            break;
        }
    }

    if (i < size)
    {
        u32 b = 0;
        for (b=0; b<32; b++)
        {
            if ((buf[i] & (1UL<<b)) != 0)
            {   // found beginning of row of "1"
                break;
            }
        }
        for ( ; b<32; b++)
        {   // rest of the bits must be filled by '1'
            if ((buf[i] & (1UL<<b)) == 0)
            {
                return TS_FALSE;
            }
        }
        i++;
    }

    // rest of the words must be filled by '1'
    for ( ; i<size; i++)
    {
        if (buf[i] != MCOUNTER_EMPTY_VALUE)
        {
            return TS_FALSE;
        }
    }
    return TS_TRUE;
}

static TS_CHECK_RETVAL u32 _cnt_cleared_bits(mcounter_t *c)
{
    u32 *buf = c->bits;
    size_t size = (sizeof(c->bits) >> 2);  // number of words
    u32 n = 0;
    
    for (u32 i=0; i<size; i++)
    {
        if (buf[i] == 0)
        {
            n+=32;
            continue;
        }
        // count leading zeros in word
        // Note: we dont use __builtin_clz(), because uses more code memory
        for (u32 b=0; b<32; b++)
        {
            if ((buf[i] & (1UL<<b)) != 0)
            {
                break;
            }
            n++;
        }
        break;
    }
    return (n);
}

static TS_CHECK_RETVAL u32 _clear_next_bit(mcounter_t *c)
{   // returns offset in words which should be written
    u32 *buf = c->bits;
    size_t size = (sizeof(c->bits) >> 2); // number of words

    for (u32 i=0; i<size; i++)
    {
        if (buf[i] == 0)
        {
            continue;
        }
        for (u32 b=0; b<32; b++)
        {
            if ((buf[i] & (1UL<<b)) != 0)
            {
                buf[i] &= ~(1UL<<b);
                return (i+1);
            }
        }
    }
    return (0);
}

static TS_CHECK_RETVAL ts_bool _counter_valid(mcounter_t *c)
{
    if (c->base == MCOUNTER_EMPTY_VALUE)
    {
        return TS_FALSE; // counter is not initialized
    }
    return (_check_bit_field(c->bits, sizeof(c->bits)));
}

/**
 * @brief Read FLASH sector without ECC checking
 *
 * Sometimes we have to temporary disable ECC because we were doing bit write operations and ECC is broken.
 *
 * @param addr Sector address
 * @param dest Destination for data
 * @returns TS_TRUE if successfully read
 */
static TS_CHECK_RETVAL ts_bool _flash_read_sector_no_ecc(u32 *dest, u32 addr)
{
    flash_ecc_disable();
    ts_bool result = flash_read_sector(dest, addr);
    flash_ecc_enable();
    return result;
}

static inline TS_CHECK_RETVAL ts_bool _flash_read_counter(mcounter_t *c, u32 addr)
{
    return (_flash_read_sector_no_ecc((u32 *)c, addr));
}

static inline void _flash_write_counter(u32 addr, mcounter_t *c)
{
    flash_erase_sector(addr);
    // TODO[CRITICAL]: when implementing ETR01FW-67, properly handle flash_write_sector() return value!
    TS_IGNORE_RESULT(flash_write_sector(addr, (u32 *)c));
}

static TS_CHECK_RETVAL ts_bool _force_erase_sector(u32 addr)
{
    if (flash_verify_erased(addr) == TS_TRUE)
    {
        return TS_TRUE;
    }
    // erase only in case not already empty
    flash_erase_sector(addr);
    
    // verify erased
    if (flash_verify_erased(addr) == TS_TRUE)
    {
        return TS_TRUE;
    }
    LOG_ERROR_NUM(_MCNT_ERR_ERASE_FAILED);
    return TS_FALSE;
}

static TS_CHECK_RETVAL ts_bool _overwrite_cnt(u32 addr, mcounter_t *c)
{
    u32 value = c->base;

    flash_erase_sector(addr);
    // write correct value
    // dont need to write whole sector, first word is enough (the rest keep erased)
    flash_write_word(addr, value); // write new 'c.base' value

    // verify the sector content
    if (flash_read_sector((u32 *)c, addr) != TS_TRUE)
    {
        return TS_FALSE;
    }
    if ((c->base != value)
     || (_empty((u32 *)c->bits, sizeof(c->bits)) != TS_TRUE))
    {
        return TS_FALSE;
    }
    return TS_TRUE;
}

void mcounter_main_init(void)
{
    mcounter_t c;

    for (mcounter_id_t id = MCOUNTER_ID_MIN; id <= MCOUNTER_ID_MAX; id++)
    {
        u32 addr = MCOUNTER_ADDRESS(id);

        if (_flash_read_counter(&c, addr) != TS_TRUE)
        {
            continue;
        }
        if (_counter_valid(&c) != TS_TRUE)
        {   // counter seems not set
            // check the shadow storage to be sure
            addr = MCOUNTER_ADDRESS_SHADOW(id);
            if (_flash_read_counter(&c, addr) != TS_TRUE)
            {
                continue;
            }

            if ( _counter_valid(&c) != TS_TRUE)
            {
                continue; // nope, shadow also invalid
            }
            
            // try to fix primary counter storage from shadow
            addr = MCOUNTER_ADDRESS(id);
            _flash_write_counter(addr, &c);
            
            // verify the updated value
            if (_flash_read_counter(&c, addr) != TS_TRUE)
            {
                continue;
            }
            if (_counter_valid(&c) != TS_TRUE)
            {
                continue; // this looks like FLASH error, counter unusable
            }
        }

        // ok, there is some value already set
        _id_enable(id); // make this counter enabled
        // zero value is also valid
        LOG_DEBUG("enabled %d", id);
    }
}

mcounter_result_e mcounter_init(mcounter_id_t id, u32 value)
{
    if (_id_valid(id) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    // cant use 0xFFFFFFFF value because it means "empty counter"
    if (value == MCOUNTER_EMPTY_VALUE)
    {
        return MCOUNTER_FAILED;
    }
    // keep shadow sector erased until first rewrite update
    if (_force_erase_sector(MCOUNTER_ADDRESS_SHADOW(id)) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    u32 addr = MCOUNTER_ADDRESS(id);
    if (_force_erase_sector(addr) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    if (flash_write_word_verify(addr, value) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    _id_enable(id);
    return MCOUNTER_OK;
}

mcounter_result_e mcounter_update(mcounter_id_t id)
{
    if (_id_valid(id) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    if (_id_enabled(id) != TS_TRUE)
    {
        return MCOUNTER_COUNTER_INVALID;
    }

    mcounter_t c;
    u32 addr = MCOUNTER_ADDRESS(id);
    if (_flash_read_counter(&c, addr) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    if (_counter_valid(&c) != TS_TRUE)
    {
        // this looks like FLASH error, counter unusable
        _id_disable(id);
        return MCOUNTER_COUNTER_INVALID;
    }
    
    u32 value = c.base - _cnt_cleared_bits(&c);
    if (value == 0)
    {
        return MCOUNTER_UPDATE_ERR; // counter done, cant decrement
    }
    if (value > c.base)
    {
        return MCOUNTER_COUNTER_INVALID; // counter overflow, maybe some HW error
    }

    u32 offset = _clear_next_bit(&c);
    if (offset == 0)
    {   // sector erase needed
        // this is the risky operation which must be managed as 'atomic'
        value--; // new value to be written
        c.base = value; // update only 'base' is sufficient, we will not write anything else

        if (_overwrite_cnt(MCOUNTER_ADDRESS_SHADOW(id), &c) != TS_TRUE)
        {
            return MCOUNTER_FAILED;
        }
        if (_overwrite_cnt(addr, &c) != TS_TRUE)
        {
            return MCOUNTER_FAILED;
        }
    }
    else
    {   // update appropriate part of sector
        // single bit clear is safe operation and cant cause other bit affecting
        flash_ecc_disable();
        ts_bool result = flash_write_word_verify(addr + (offset<<2), c.bits[offset-1]);
        flash_ecc_enable();
        return ((result == TS_TRUE) ? MCOUNTER_OK : MCOUNTER_FAILED);
    }
    return MCOUNTER_OK;
}

mcounter_result_e mcounter_get(u8 *dest, mcounter_id_t id)
{
    if (_id_valid(id) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    if (_id_enabled(id) != TS_TRUE)
    {
        return MCOUNTER_COUNTER_INVALID;
    }

    mcounter_t c;
    u32 addr = MCOUNTER_ADDRESS(id);
    if (_flash_read_counter(&c, addr) != TS_TRUE)
    {
        return MCOUNTER_FAILED;
    }
    if (_counter_valid(&c) != TS_TRUE)
    {
        // this looks like FLASH error, counter unusable
        _id_disable(id);
        return MCOUNTER_COUNTER_INVALID;
    }

    u32 value = c.base;
    value -= _cnt_cleared_bits(&c);
    memcpy(dest, &value, sizeof(u32));
    return MCOUNTER_OK;
}
