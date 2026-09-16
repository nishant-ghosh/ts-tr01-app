/**
 * @file test_secchnl.c
 * @brief Unit tests for the secure channel context handling — main/secchnl.c
 *
 * Two things are covered here:
 *
 * 1. The clearing specified by the FCP - secchnl_done() erases the plaintext L3 command
 *    and response from the data buffer once the command finishes, and secchnl_reset()
 *    destroys the whole context when the session ends.
 *
 * 2. The state the clearing has to leave behind. secchnl_reset() erases with
 *    memerase_safe(), i.e. with a random pattern, and then restores the control fields
 *    explicitly - because data_len and result_len are what bound every access to the
 *    data buffer. The tests below pin both halves: that the fields come back to their
 *    defined values, and that the accessors really refuse to touch the buffer while
 *    they are zero.
 *
 * The CPB and the SCB are suspended between L3 commands, so their registers cannot be
 * written without waking them first. project.yml sets :enforce_strict_ordering: true,
 * so setting the wake-up expectation before the register one is what asserts that
 * ordering. :fail_on_unexpected_calls: true turns "does not touch the SCB" into an
 * assertion by simply not expecting the call.
 *
 * secchnl_handshake() is not covered - it needs the whole SPECT/SCB handshake sequence
 * mocked, which is worth its own test rather than a corner of this one.
 */

#include "unity.h"
/* Before the mocks: the stub defines __PACK, used by the packed structs in the
   driver headers the mocks pull in. */
#include "common.h"
#include "mock_cpb.h"
#include "mock_ptrng.h"
#include "mock_scb.h"
#include "mock_session.h"
#include "mock_spect.h"
#include "mock_tls.h"
#include "mock_util.h"
#include "secchnl.h"
#include "ts_l2_defs.h"   /* TS_L2_RESP_GEN_ERR */

/* Smallest request the secure channel accepts: one byte of padding plus the TAG. */
#define MIN_REQUEST_LEN   (SECCHNL_PADDING_SIZE + SCB_TAG_SIZE)

/* A request length used by the tests, comfortably above the minimum. */
#define REQUEST_LEN       (100)

/* Captured arguments of memerase_safe(), see erase_stub(). */
static void  *erased_ptr;
static size_t erased_size;
static u32    erase_calls;

static void erase_stub(void *dest, size_t size, int num_calls)
{
    (void)num_calls;
    erased_ptr = dest;
    erased_size = size;
    erase_calls++;
}

/**
 * @brief Same, and fills the region the way memerase_safe() would.
 *
 * The real memerase_safe() overwrites with a random pattern; mocked away it writes
 * nothing, which would let "secchnl_reset() restores the control fields" pass even if
 * the restore was deleted. Filling with 0xFF puts every field at a value the accessors
 * must refuse, so the assertions that follow only hold if the restore really ran.
 */
static void erase_fill_stub(void *dest, size_t size, int num_calls)
{
    erase_stub(dest, size, num_calls);
    memset(dest, 0xFF, size);
}

void setUp(void)
{
    erased_ptr = NULL;
    erased_size = 0;
    erase_calls = 0;
}

void tearDown(void)
{
    memerase_safe_Stub(NULL);
}

/* --- Helpers -------------------------------------------------------------- */

/**
 * @brief Expect the whole secchnl_reset() sequence.
 *
 * The order is the assertion: each block is woken before its registers are written and
 * suspended afterwards. Both were silently dropped before ETR01FW-320, because the
 * blocks are gated when an L2 request arrives.
 */
static void expect_secchnl_reset_registers(void)
{
    cpb_wakeup_Expect();
    cpb_result_reset_Expect();
    cpb_suspend_Expect();

    scb_wakeup_Expect();
    scb_nonce_clear_Expect();
    scb_suspend_Expect();
}

static void expect_secchnl_reset(void)
{
    memerase_safe_ExpectAnyArgs();      // secchnl_erase() destroys the whole context
    expect_secchnl_reset_registers();
}

/**
 * @brief Bring the context into the state a reset leaves behind.
 */
static void given_a_reset_context(void)
{
    expect_secchnl_reset();
    secchnl_reset();
}

/**
 * @brief Bring the context into the state after a request of @p len bytes was received.
 */
static void given_a_received_request(size_t len)
{
    given_a_reset_context();

    session_wakeup_Expect();
    TEST_ASSERT_EQUAL_HEX8(TS_TRUE, secchnl_init(len));
}

/* --- secchnl_reset -------------------------------------------------------- */

void test_secchnl_reset_wakes_each_block_before_touching_its_registers(void)
{
    expect_secchnl_reset();

    secchnl_reset();
}

void test_secchnl_reset_leaves_the_context_fail_closed(void)
{   // the erase fills every field with 0xFF, so these only hold if the control fields
    // were restored explicitly afterwards
    memerase_safe_Stub(erase_fill_stub);
    expect_secchnl_reset_registers();

    secchnl_reset();

    TEST_ASSERT_EQUAL_UINT32(1, erase_calls);

    // nothing received, nothing to send - the two lengths which bound every access
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_get_data_len());
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_result_len());
    TEST_ASSERT_NULL(secchnl_get_data_ptr());

    // no command is being processed, the generated L3 command IDs start at 0x01
    TEST_ASSERT_EQUAL_HEX8(0, secchnl_get_cmd());

    // and the error code reported until some path sets a more specific one
    TEST_ASSERT_EQUAL_HEX8(TS_L2_RESP_GEN_ERR, secchnl_get_err_code());
}

/* --- the guards those defined values exist for ---------------------------- */

void test_secchnl_detect_access_refuses_a_context_which_was_never_initialized(void)
{
    given_a_reset_context();

    // returns before waking the CPB or touching the SCB - not expecting those calls
    // is the assertion, no decryption is started on a zero length request
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_detect_access());
}

void test_secchnl_decrypt_refuses_a_context_which_was_never_initialized(void)
{
    given_a_reset_context();

    // data_len == 0 is what stops secchnl_decrypt() deriving an unbounded
    // ciphertext_len and running scb_decrypt_data() over the whole buffer
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_decrypt());
}

void test_secchnl_result_read_is_bounded_by_the_prepared_result_length(void)
{
    u8 dest[8] = {0};

    given_a_reset_context();

    // result_len == 0, so every read is refused - this is what keeps the host from
    // reading back a buffer no command has filled
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_result_read(dest, 0, 1));
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_result_read(dest, 0, sizeof(dest)));
}

/* --- secchnl_init --------------------------------------------------------- */

void test_secchnl_init_refuses_a_length_which_does_not_fit_the_buffer(void)
{
    given_a_reset_context();

    // no session_wakeup() expected - both are refused before the session is woken
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_init(0));
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_init(SECCHNL_MAX_DATA_LEN + SCB_TAG_SIZE + 1));

    // and the context stays fail closed
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_get_data_len());
    TEST_ASSERT_NULL(secchnl_get_data_ptr());
}

void test_secchnl_init_records_the_request_length_without_the_tag(void)
{
    given_a_received_request(REQUEST_LEN);

    TEST_ASSERT_EQUAL_UINT32(REQUEST_LEN - SCB_TAG_SIZE, (u32)secchnl_get_data_len());
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_result_len());
    TEST_ASSERT_NOT_NULL(secchnl_get_data_ptr());
}

void test_secchnl_init_reports_no_data_for_a_request_holding_only_a_tag(void)
{
    given_a_reset_context();

    session_wakeup_Expect();
    TEST_ASSERT_EQUAL_HEX8(TS_TRUE, secchnl_init(SCB_TAG_SIZE));

    // accepted as a length, but there is no payload behind the TAG
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_get_data_len());
    TEST_ASSERT_NULL(secchnl_get_data_ptr());
    TEST_ASSERT_EQUAL_HEX8(TS_FALSE, secchnl_decrypt());
}

/* --- secchnl_done --------------------------------------------------------- */

void test_secchnl_done_erases_the_data_buffer_and_finalizes_the_command(void)
{
    given_a_received_request(REQUEST_LEN);

    memerase_safe_ExpectAnyArgs();      // the plaintext command and response
    scb_nonce_increment_Expect();
    cpb_result_reset_Expect();
    cpb_suspend_Expect();
    session_suspend_Expect();

    secchnl_done();

    // back to the fail closed state, ready for the next command of the same session
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_get_data_len());
    TEST_ASSERT_EQUAL_UINT32(0, (u32)secchnl_result_len());
    TEST_ASSERT_NULL(secchnl_get_data_ptr());
}

void test_secchnl_done_erases_the_part_of_the_buffer_which_was_used(void)
{   // erasing only max(data_len, result_len) instead of the whole buffer is the
    // optimization documented at _secchnl_clear_data()
    given_a_received_request(REQUEST_LEN);

    u8 *buf = secchnl_get_data_ptr();   // the data buffer, while a request is still in it
    TEST_ASSERT_NOT_NULL(buf);

    TEST_ASSERT_EQUAL_HEX8(TS_TRUE, secchnl_result_data(NULL, REQUEST_LEN / 2));

    memerase_safe_Stub(erase_stub);
    scb_nonce_increment_Expect();
    cpb_result_reset_Expect();
    cpb_suspend_Expect();
    session_suspend_Expect();

    secchnl_done();

    TEST_ASSERT_EQUAL_UINT32(1, erase_calls);
    TEST_ASSERT_EQUAL_PTR(buf, erased_ptr);
    TEST_ASSERT_EQUAL_UINT32(REQUEST_LEN, (u32)erased_size);   // the longer of the two
}
