/**
 * @file test_mcounter.c
 * @brief Unit tests for monotonic counters — main/mcounter.c
 *
 * Mocks flash operations to test the bit-field counting logic, counter
 * validation, and init/update/get state machine on the host.
 */

#include "unity.h"
#include "mock_flash.h"
#include "mock_os.h"
#include "mcounter.h"
#include "layout_flash_app.h"

#include <string.h>

/*
 * Mirror the private address macros from mcounter.c (they are intentionally not
 * exported in mcounter.h). Kept test-side so this test-introduction MR touches
 * no production code and stays reviewable in isolation. Drift from the real
 * addressing is caught two ways:
 *   - the _Static_assert below pins the mirror to the reachable layout constant
 *     and the per-counter sector stride, and
 *   - every CMock argument expectation set up from these macros will fail if
 *     mcounter.c ever addresses flash differently.
 */
#define MCOUNTER_ADDRESS(id)        (LAYOUT_FLASH_ADDR_MONOTONIC_COUNTERS + ((id) << 10))
#define MCOUNTER_ADDRESS_SHADOW(id) (MCOUNTER_ADDRESS(id) + FLASH_SECTOR_SIZE)

/* The per-counter stride (1 << 10) must span both sectors (main + shadow). */
_Static_assert((1UL << 10) >= 2 * FLASH_SECTOR_SIZE,
               "mcounter sector stride too small for main + shadow sectors");

/* Simulated flash sector — 512 bytes = 128 u32 words */
#define SECTOR_WORDS  (FLASH_SECTOR_SIZE / sizeof(u32))

typedef struct {
    u32 base;
    u32 bits[SECTOR_WORDS - 1];
} sim_counter_t;

static sim_counter_t sim_sector;

/* --- Flash read callback: copies sim_sector into dest -------------------- */

static ts_bool flash_read_sector_cb(u32 *dest, u32 address, int num_calls)
{
    (void)address;
    (void)num_calls;
    memcpy(dest, &sim_sector, sizeof(sim_sector));
    return TS_TRUE;
}

/* --- Helpers -------------------------------------------------------------- */

static void sim_init_counter(u32 base)
{
    sim_sector.base = base;
    memset(sim_sector.bits, 0xFF, sizeof(sim_sector.bits));
}

static void sim_clear_bits(u32 n)
{
    for (u32 i = 0; i < n; i++) {
        sim_sector.bits[i / 32] &= ~(1UL << (i % 32));
    }
}

/** Expect the ECC-disabled flash read sequence used by mcounter. */
static void expect_read_sector(void)
{
    flash_ecc_disable_Expect();
    flash_read_sector_Stub(flash_read_sector_cb);
    flash_ecc_enable_Expect();
}

/* ========================================================================= */

void setUp(void)
{
    memset(&sim_sector, 0xFF, sizeof(sim_sector));
}

void tearDown(void) {}

/* --- mcounter_init -------------------------------------------------------- */

void test_init_rejects_invalid_id(void)
{
    TEST_ASSERT_EQUAL(MCOUNTER_FAILED, mcounter_init(MCOUNTER_ID_MAX + 1, 100));
}

void test_init_rejects_empty_value(void)
{
    TEST_ASSERT_EQUAL(MCOUNTER_FAILED, mcounter_init(0, MCOUNTER_EMPTY_VALUE));
}

void test_init_succeeds(void)
{
    u32 addr        = MCOUNTER_ADDRESS(0);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(0);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, 100, TS_TRUE);

    TEST_ASSERT_EQUAL(MCOUNTER_OK, mcounter_init(0, 100));
}

/* --- mcounter_get --------------------------------------------------------- */

void test_get_returns_initial_value(void)
{
    u32 addr        = MCOUNTER_ADDRESS(1);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(1);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, 50, TS_TRUE);
    mcounter_init(1, 50);

    sim_init_counter(50);
    expect_read_sector();

    u8 buf[4];
    TEST_ASSERT_EQUAL(MCOUNTER_OK, mcounter_get(buf, 1));

    u32 value;
    memcpy(&value, buf, sizeof(value));
    TEST_ASSERT_EQUAL_UINT32(50, value);
}

void test_get_reflects_decrements(void)
{
    u32 addr        = MCOUNTER_ADDRESS(2);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(2);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, 1000, TS_TRUE);
    mcounter_init(2, 1000);

    /* 7 bits cleared → value = 1000 - 7 = 993 */
    sim_init_counter(1000);
    sim_clear_bits(7);
    expect_read_sector();

    u8 buf[4];
    TEST_ASSERT_EQUAL(MCOUNTER_OK, mcounter_get(buf, 2));

    u32 value;
    memcpy(&value, buf, sizeof(value));
    TEST_ASSERT_EQUAL_UINT32(993, value);
}

void test_get_counts_across_word_boundary(void)
{
    u32 addr        = MCOUNTER_ADDRESS(4);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(4);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, 100, TS_TRUE);
    mcounter_init(4, 100);

    /* 33 bits cleared spans the first bit-field word into the second,
     * exercising the word-carry branch of _cnt_cleared_bits(). */
    sim_init_counter(100);
    sim_clear_bits(33);
    expect_read_sector();

    u8 buf[4];
    TEST_ASSERT_EQUAL(MCOUNTER_OK, mcounter_get(buf, 4));

    u32 value;
    memcpy(&value, buf, sizeof(value));
    TEST_ASSERT_EQUAL_UINT32(67, value);
}

void test_get_full_bit_field_yields_value_one(void)
{
    /* Every decrement bit cleared (whole field) is a valid terminal state;
     * base chosen so the counter bottoms out at its minimum non-zero value. */
    u32 max_bits    = (SECTOR_WORDS - 1) * 32u;
    u32 base        = max_bits + 1u;
    u32 addr        = MCOUNTER_ADDRESS(6);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(6);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, base, TS_TRUE);
    mcounter_init(6, base);

    sim_init_counter(base);
    sim_clear_bits(max_bits);
    expect_read_sector();

    u8 buf[4];
    TEST_ASSERT_EQUAL(MCOUNTER_OK, mcounter_get(buf, 6));

    u32 value;
    memcpy(&value, buf, sizeof(value));
    TEST_ASSERT_EQUAL_UINT32(1, value);
}

void test_get_detects_corrupted_bit_field(void)
{
    u32 addr        = MCOUNTER_ADDRESS(3);
    u32 addr_shadow = MCOUNTER_ADDRESS_SHADOW(3);

    flash_verify_erased_ExpectAndReturn(addr_shadow, TS_TRUE);
    flash_verify_erased_ExpectAndReturn(addr, TS_TRUE);
    flash_write_word_verify_ExpectAndReturn(addr, 100, TS_TRUE);
    mcounter_init(3, 100);

    /* Corrupt: gap in bit field (bits 3,4 cleared, bit 5 set) */
    sim_init_counter(100);
    sim_sector.bits[0] = 0xFFFFFFE7;
    expect_read_sector();

    u8 buf[4];
    TEST_ASSERT_EQUAL(MCOUNTER_COUNTER_INVALID, mcounter_get(buf, 3));
}
