/*
Name: aad
Description: bounded HUD clock text formatting tests
*/

#include "clock_text.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) {

    // each test owns its output buffer
}

void tearDown(void) {

    // no allocations or platform state
}

static void test_clock_text_rejects_null_and_invalid_time_without_writes(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, clock_text_format(9U, 41U, NULL, 6U));
    const uint8_t invalid[][2] = {{24U, 0U}, {255U, 59U}, {0U, 60U}, {23U, 255U}};
    for (size_t i = 0U; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        char buffer[6] = {'k', 'e', 'e', 'p', '!', '\0'};
        TEST_ASSERT_EQUAL_INT(-ERANGE, clock_text_format(invalid[i][0], invalid[i][1], buffer, sizeof(buffer)));
        TEST_ASSERT_EQUAL_MEMORY("keep!", buffer, sizeof(buffer));
    }
}

static void test_clock_text_formats_status_time_without_leading_hour_zero(void) {

    const struct {
        uint8_t hour;
        uint8_t minute;
        const char *expected;
    } cases[] = {
        {0U, 0U, "0:00"}, {0U, 59U, "0:59"}, {1U, 1U, "1:01"},
        {9U, 41U, "9:41"}, {10U, 0U, "10:00"}, {12U, 5U, "12:05"},
        {13U, 9U, "13:09"}, {23U, 59U, "23:59"}
    };
    for (size_t i = 0U; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        char buffer[6];
        memset(buffer, 'X', sizeof(buffer));
        TEST_ASSERT_EQUAL_INT(0, clock_text_format(cases[i].hour, cases[i].minute, buffer, sizeof(buffer)));
        TEST_ASSERT_EQUAL_STRING(cases[i].expected, buffer);
    }
}

static void test_clock_text_rejects_insufficient_capacity_without_partial_output(void) {

    const uint8_t hours[] = {9U, 23U};
    const size_t required[] = {5U, 6U};
    for (size_t i = 0U; i < 2U; ++i) {
        for (size_t capacity = 0U; capacity < required[i]; ++capacity) {
            char buffer[6] = {'k', 'e', 'e', 'p', '!', '\0'};
            TEST_ASSERT_EQUAL_INT(-ENOSPC, clock_text_format(hours[i], 41U, buffer, capacity));
            TEST_ASSERT_EQUAL_MEMORY("keep!", buffer, sizeof(buffer));
        }
    }
}

static void test_clock_text_exact_capacity_guards_and_shorter_replacement(void) {

    char storage[8];
    memset(storage, 'X', sizeof(storage));
    TEST_ASSERT_EQUAL_INT(0, clock_text_format(9U, 41U, storage + 1, 5U));
    TEST_ASSERT_EQUAL_MEMORY("X9:41\0XX", storage, sizeof(storage));

    memset(storage, 'X', sizeof(storage));
    TEST_ASSERT_EQUAL_INT(0, clock_text_format(23U, 59U, storage + 1, 6U));
    TEST_ASSERT_EQUAL_MEMORY("X23:59\0X", storage, sizeof(storage));
    TEST_ASSERT_EQUAL_INT(0, clock_text_format(9U, 7U, storage + 1, 6U));
    TEST_ASSERT_EQUAL_STRING("9:07", storage + 1); // shorter text has its own terminator
    TEST_ASSERT_EQUAL_CHAR('X', storage[0]);
    TEST_ASSERT_EQUAL_CHAR('X', storage[7]);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_clock_text_rejects_null_and_invalid_time_without_writes);
    RUN_TEST(test_clock_text_formats_status_time_without_leading_hour_zero);
    RUN_TEST(test_clock_text_rejects_insufficient_capacity_without_partial_output);
    RUN_TEST(test_clock_text_exact_capacity_guards_and_shorter_replacement);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
