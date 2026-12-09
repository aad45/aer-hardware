/*
Name: aad
Description: portable clock initialization, synchronization and reading contract tests
*/

#include "clock.h"
#include "unity.h"
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

void setUp(void) {

    // each test owns its clock storage
}

void tearDown(void) {

    // no platform state or heap allocations
}

static void test_clock_init_rejects_null(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_init(NULL));
}

static void test_clock_init_initializes_caller_storage(void) {

    struct {
        uint64_t before;
        struct glass_clock clock;
        uint64_t after;
    } storage;
    storage.before = UINT64_C(0x123456789ABCDEF0);
    storage.after = UINT64_C(0xFEDCBA9876543210);

    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&storage.clock)); // no prior clock values required
    TEST_ASSERT_EQUAL_UINT64(0U, storage.clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(0U, storage.clock.monotonic_ms_at_sync);
    TEST_ASSERT_FALSE(storage.clock.is_set);
    TEST_ASSERT_EQUAL_HEX64(UINT64_C(0x123456789ABCDEF0), storage.before);
    TEST_ASSERT_EQUAL_HEX64(UINT64_C(0xFEDCBA9876543210), storage.after);
}

static void test_clock_reinit_discards_sync_and_is_repeatable(void) {

    struct glass_clock clock = {UINT64_MAX, UINT64_MAX, true};
    struct glass_clock other = {123U, 456U, true};

    for (unsigned int i = 0U; i < 2U; ++i) {
        TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
        TEST_ASSERT_EQUAL_UINT64(0U, clock.unix_seconds_at_sync);
        TEST_ASSERT_EQUAL_UINT64(0U, clock.monotonic_ms_at_sync);
        TEST_ASSERT_FALSE(clock.is_set);
        TEST_ASSERT_EQUAL_UINT64(123U, other.unix_seconds_at_sync);
        TEST_ASSERT_EQUAL_UINT64(456U, other.monotonic_ms_at_sync);
        TEST_ASSERT_TRUE(other.is_set);
    }
}

static void test_clock_set_rejects_null(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_set(NULL, 123U, 456U));
}

static void test_clock_set_stores_full_width_references_and_accepts_zero(void) {

    const uint64_t references[][2] = {
        {0U, 0U},
        {UINT64_C(1700000000), UINT64_C(5000)},
        {UINT64_C(0x123456789ABCDEF0), UINT64_C(0xFEDCBA9876543210)},
        {UINT64_MAX, UINT64_MAX}
    };

    for (size_t i = 0U; i < sizeof(references) / sizeof(references[0]); ++i) {
        struct glass_clock clock;
        TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
        TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, references[i][0], references[i][1]));
        TEST_ASSERT_EQUAL_UINT64(references[i][0], clock.unix_seconds_at_sync);
        TEST_ASSERT_EQUAL_UINT64(references[i][1], clock.monotonic_ms_at_sync);
        TEST_ASSERT_TRUE(clock.is_set); // zero is a supplied time, not an unset sentinel
    }
}

static void test_clock_resync_replaces_reference_and_reset_forgets_it(void) {

    struct glass_clock clock;
    struct glass_clock other;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&other));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&other, 123U, 456U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 2000U, 5000U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 1900U, 6000U)); // wall-clock correction can move backward
    TEST_ASSERT_EQUAL_UINT64(1900U, clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(6000U, clock.monotonic_ms_at_sync);
    TEST_ASSERT_TRUE(clock.is_set);

    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
    TEST_ASSERT_FALSE(clock.is_set);
    TEST_ASSERT_EQUAL_UINT64(0U, clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(0U, clock.monotonic_ms_at_sync);
    TEST_ASSERT_EQUAL_UINT64(123U, other.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(456U, other.monotonic_ms_at_sync);
    TEST_ASSERT_TRUE(other.is_set); // another clock keeps its independent reference
}

static void test_clock_get_rejects_null_arguments_without_writing_output(void) {

    struct glass_clock clock;
    uint64_t output = 789U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 123U, 456U));
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_get(NULL, 456U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_get(&clock, 456U, NULL));
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_get(NULL, 456U, NULL));
    TEST_ASSERT_EQUAL_UINT64(123U, clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(456U, clock.monotonic_ms_at_sync);
    TEST_ASSERT_TRUE(clock.is_set);
}

static void test_clock_get_rejects_unset_clock_and_reads_zero_after_sync(void) {

    struct glass_clock clock;
    uint64_t output = 789U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
    TEST_ASSERT_EQUAL_INT(-ENODATA, glass_clock_get(&clock, 0U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 0U, 0U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, 0U, &output));
    TEST_ASSERT_EQUAL_UINT64(0U, output);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
    output = 789U;
    TEST_ASSERT_EQUAL_INT(-ENODATA, glass_clock_get(&clock, 1000U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
}

static void test_clock_get_counts_whole_seconds_without_moving_reference(void) {

    struct glass_clock clock;
    const uint64_t samples[][2] = {
        {5000U, 100U}, {5500U, 100U}, {5999U, 100U},
        {6000U, 101U}, {6999U, 101U}, {7000U, 102U}, {86405000U, 86500U}
    };
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 100U, 5000U));
    for (size_t i = 0U; i < sizeof(samples) / sizeof(samples[0]); ++i) {
        uint64_t output = UINT64_MAX;
        TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, samples[i][0], &output));
        TEST_ASSERT_EQUAL_UINT64(samples[i][1], output);
        TEST_ASSERT_EQUAL_UINT64(100U, clock.unix_seconds_at_sync);
        TEST_ASSERT_EQUAL_UINT64(5000U, clock.monotonic_ms_at_sync);
        TEST_ASSERT_TRUE(clock.is_set);
    }

    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 50U, 90000000U)); // a new reference replaces the old one
    uint64_t output = UINT64_MAX;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, 90002000U, &output));
    TEST_ASSERT_EQUAL_UINT64(52U, output);
}

static void test_clock_get_rejects_time_before_reference_without_underflow(void) {

    struct glass_clock clock;
    uint64_t output = 789U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 100U, 5000U));
    TEST_ASSERT_EQUAL_INT(-ERANGE, glass_clock_get(&clock, 4999U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
    TEST_ASSERT_EQUAL_INT(-ERANGE, glass_clock_get(&clock, 0U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
    TEST_ASSERT_EQUAL_UINT64(100U, clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(5000U, clock.monotonic_ms_at_sync);
    TEST_ASSERT_TRUE(clock.is_set);
}

static void test_clock_get_checks_addition_overflow_and_full_width_elapsed_time(void) {

    struct glass_clock clock;
    uint64_t output = 789U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, UINT64_MAX - 1U, 5000U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, 6999U, &output));
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, output);
    output = 789U;
    TEST_ASSERT_EQUAL_INT(-EOVERFLOW, glass_clock_get(&clock, 7000U, &output));
    TEST_ASSERT_EQUAL_UINT64(789U, output);
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX - 1U, clock.unix_seconds_at_sync);
    TEST_ASSERT_EQUAL_UINT64(5000U, clock.monotonic_ms_at_sync);
    TEST_ASSERT_TRUE(clock.is_set);

    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 0U, 0U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, UINT64_MAX, &output));
    TEST_ASSERT_EQUAL_UINT64(UINT64_C(18446744073709551), output);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 10U, UINT64_MAX - 1000U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, UINT64_MAX, &output));
    TEST_ASSERT_EQUAL_UINT64(11U, output);
}

static void test_clock_delay_rejects_invalid_arguments_and_unset_clock(void) {

    struct glass_clock clock;
    uint32_t delay = 777U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_init(&clock));
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_ms_until_next_second(NULL, 0U, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_ms_until_next_second(&clock, 0U, NULL));
    TEST_ASSERT_EQUAL_INT(-EINVAL, glass_clock_ms_until_next_second(NULL, 0U, NULL));
    TEST_ASSERT_EQUAL_INT(-ENODATA, glass_clock_ms_until_next_second(&clock, 0U, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
}

static void test_clock_delay_tracks_reference_phase_and_skips_missed_seconds(void) {

    struct glass_clock clock;
    const uint64_t samples[][2] = {
        {5250U, 1000U}, {5251U, 999U}, {5750U, 500U},
        {6249U, 1U}, {6250U, 1000U}, {10250U, 1000U}, {10500U, 750U}
    };
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 100U, 5250U));
    for (size_t i = 0U; i < sizeof(samples) / sizeof(samples[0]); ++i) {
        uint32_t delay = 0U;
        TEST_ASSERT_EQUAL_INT(0, glass_clock_ms_until_next_second(&clock, samples[i][0], &delay));
        TEST_ASSERT_EQUAL_UINT32(samples[i][1], delay);
        uint64_t before = 0U;
        uint64_t at_boundary = 0U;
        TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, samples[i][0] + delay - 1U, &before));
        TEST_ASSERT_EQUAL_INT(0, glass_clock_get(&clock, samples[i][0] + delay, &at_boundary));
        TEST_ASSERT_EQUAL_UINT64(before + 1U, at_boundary);
        TEST_ASSERT_EQUAL_UINT64(100U, clock.unix_seconds_at_sync);
        TEST_ASSERT_EQUAL_UINT64(5250U, clock.monotonic_ms_at_sync);
        TEST_ASSERT_TRUE(clock.is_set);
    }
}

static void test_clock_delay_uses_new_sync_and_rejects_earlier_counter(void) {

    struct glass_clock clock;
    uint32_t delay = 777U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 100U, 5250U));
    TEST_ASSERT_EQUAL_INT(-ERANGE, glass_clock_ms_until_next_second(&clock, 5249U, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 50U, 5800U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_ms_until_next_second(&clock, 6000U, &delay));
    TEST_ASSERT_EQUAL_UINT32(800U, delay);
}

static void test_clock_delay_rejects_unrepresentable_current_or_next_wall_second(void) {

    struct glass_clock clock;
    uint32_t delay = 777U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, UINT64_MAX, 0U));
    TEST_ASSERT_EQUAL_INT(-EOVERFLOW, glass_clock_ms_until_next_second(&clock, 0U, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
    TEST_ASSERT_EQUAL_INT(-EOVERFLOW, glass_clock_ms_until_next_second(&clock, 1000U, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, UINT64_MAX - 1U, 0U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_ms_until_next_second(&clock, 999U, &delay));
    TEST_ASSERT_EQUAL_UINT32(1U, delay); // the final representable wall second is still reachable
}

static void test_clock_delay_checks_future_monotonic_boundary_overflow(void) {

    struct glass_clock clock;
    uint32_t delay = 777U;
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 0U, UINT64_MAX - 1000U));
    TEST_ASSERT_EQUAL_INT(0, glass_clock_ms_until_next_second(&clock, UINT64_MAX - 1U, &delay));
    TEST_ASSERT_EQUAL_UINT32(1U, delay);
    delay = 777U;
    TEST_ASSERT_EQUAL_INT(-EOVERFLOW, glass_clock_ms_until_next_second(&clock, UINT64_MAX, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
    TEST_ASSERT_EQUAL_INT(0, glass_clock_set(&clock, 0U, 0U));
    TEST_ASSERT_EQUAL_INT(-EOVERFLOW, glass_clock_ms_until_next_second(&clock, UINT64_MAX, &delay));
    TEST_ASSERT_EQUAL_UINT32(777U, delay);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_clock_init_rejects_null);
    RUN_TEST(test_clock_init_initializes_caller_storage);
    RUN_TEST(test_clock_reinit_discards_sync_and_is_repeatable);
    RUN_TEST(test_clock_set_rejects_null);
    RUN_TEST(test_clock_set_stores_full_width_references_and_accepts_zero);
    RUN_TEST(test_clock_resync_replaces_reference_and_reset_forgets_it);
    RUN_TEST(test_clock_get_rejects_null_arguments_without_writing_output);
    RUN_TEST(test_clock_get_rejects_unset_clock_and_reads_zero_after_sync);
    RUN_TEST(test_clock_get_counts_whole_seconds_without_moving_reference);
    RUN_TEST(test_clock_get_rejects_time_before_reference_without_underflow);
    RUN_TEST(test_clock_get_checks_addition_overflow_and_full_width_elapsed_time);
    RUN_TEST(test_clock_delay_rejects_invalid_arguments_and_unset_clock);
    RUN_TEST(test_clock_delay_tracks_reference_phase_and_skips_missed_seconds);
    RUN_TEST(test_clock_delay_uses_new_sync_and_rejects_earlier_counter);
    RUN_TEST(test_clock_delay_rejects_unrepresentable_current_or_next_wall_second);
    RUN_TEST(test_clock_delay_checks_future_monotonic_boundary_overflow);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
