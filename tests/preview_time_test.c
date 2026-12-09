/*
Name: aad
Description: host local-time adapter with controlled SDL clock results
*/

#include "preview_time.h"
#include "unity.h"
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct {
    SDL_Time ticks;
    SDL_DateTime date;
    unsigned int reads;
    unsigned int conversions;
    unsigned int errors;
    bool fail_read;
    bool fail_conversion;
    char log[160];
} fake;

void setUp(void) {

    memset(&fake, 0, sizeof(fake));
    fake.ticks = 123456789;
    fake.date.hour = 9;
    fake.date.minute = 41;
}

void tearDown(void) {

    // no dynamic allocations
}

bool SDLCALL SDL_GetCurrentTime(SDL_Time *ticks) {

    TEST_ASSERT_NOT_NULL(ticks);
    ++fake.reads;
    *ticks = fake.ticks; // even a failed call may change its temporary output
    return fake.fail_read == false;
}

bool SDLCALL SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *date, bool local_time) {

    TEST_ASSERT_EQUAL_UINT(fake.conversions + 1U, fake.reads);
    TEST_ASSERT_EQUAL_INT64(fake.ticks, ticks);
    TEST_ASSERT_TRUE(local_time); // use the laptop's zone, not UTC
    TEST_ASSERT_NOT_NULL(date);
    ++fake.conversions;
    *date = fake.date;
    return fake.fail_conversion == false;
}

const char * SDLCALL SDL_GetError(void) {

    ++fake.errors;
    return "injected time failure";
}

void SDLCALL SDL_Log(const char *format, ...) {

    va_list args;
    va_start(args, format);
    vsnprintf(fake.log, sizeof(fake.log), format, args);
    va_end(args);
}

static void test_local_time_rejects_missing_or_shared_outputs(void) {

    uint8_t hour = 0xA5;
    uint8_t minute = 0x5A;
    TEST_ASSERT_FALSE(preview_get_local_time(NULL, &minute));
    TEST_ASSERT_FALSE(preview_get_local_time(&hour, NULL));
    TEST_ASSERT_FALSE(preview_get_local_time(NULL, NULL));
    TEST_ASSERT_FALSE(preview_get_local_time(&hour, &hour));
    TEST_ASSERT_EQUAL_HEX8(0xA5, hour);
    TEST_ASSERT_EQUAL_HEX8(0x5A, minute);
    TEST_ASSERT_EQUAL_UINT(0U, fake.reads);
    TEST_ASSERT_EQUAL_UINT(0U, fake.conversions);
    TEST_ASSERT_EQUAL_UINT(0U, fake.errors);
    TEST_ASSERT_EQUAL_STRING("Local time requires two separate output bytes", fake.log);
}

static void test_local_time_preserves_outputs_on_clock_failure(void) {

    uint8_t hour = 0xA5;
    uint8_t minute = 0x5A;
    fake.fail_read = true;
    TEST_ASSERT_FALSE(preview_get_local_time(&hour, &minute));
    TEST_ASSERT_EQUAL_HEX8(0xA5, hour);
    TEST_ASSERT_EQUAL_HEX8(0x5A, minute);
    TEST_ASSERT_EQUAL_UINT(1U, fake.reads);
    TEST_ASSERT_EQUAL_UINT(0U, fake.conversions);
    TEST_ASSERT_EQUAL_UINT(1U, fake.errors);
    TEST_ASSERT_EQUAL_STRING("Reading system time failed: injected time failure", fake.log);
}

static void test_local_time_preserves_outputs_on_conversion_failure(void) {

    uint8_t hour = 0xA5;
    uint8_t minute = 0x5A;
    fake.fail_conversion = true;
    TEST_ASSERT_FALSE(preview_get_local_time(&hour, &minute));
    TEST_ASSERT_EQUAL_HEX8(0xA5, hour);
    TEST_ASSERT_EQUAL_HEX8(0x5A, minute);
    TEST_ASSERT_EQUAL_UINT(1U, fake.reads);
    TEST_ASSERT_EQUAL_UINT(1U, fake.conversions);
    TEST_ASSERT_EQUAL_UINT(1U, fake.errors);
    TEST_ASSERT_EQUAL_STRING("Converting local time failed: injected time failure", fake.log);
}

static void test_local_time_returns_hours_and_minutes_without_touching_neighbors(void) {

    static const uint8_t samples[][2] = {{0U, 0U}, {9U, 41U}, {23U, 59U}};
    uint8_t output[] = {0xA5, 0xFF, 0xFF, 0x5A};
    for (size_t i = 0U; i < sizeof(samples) / sizeof(samples[0]); ++i) {
        fake.date.hour = samples[i][0];
        fake.date.minute = samples[i][1];
        TEST_ASSERT_TRUE(preview_get_local_time(&output[1], &output[2]));
        TEST_ASSERT_EQUAL_UINT8(samples[i][0], output[1]);
        TEST_ASSERT_EQUAL_UINT8(samples[i][1], output[2]);
        TEST_ASSERT_EQUAL_HEX8(0xA5, output[0]);
        TEST_ASSERT_EQUAL_HEX8(0x5A, output[3]);
    }
    TEST_ASSERT_EQUAL_UINT(3U, fake.reads);
    TEST_ASSERT_EQUAL_UINT(3U, fake.conversions);
    TEST_ASSERT_EQUAL_UINT(0U, fake.errors); // stale diagnostics are irrelevant after success
    TEST_ASSERT_EQUAL_STRING("", fake.log);
}

static void test_local_time_resamples_instead_of_caching_or_rejecting_backward_time(void) {

    uint8_t hour = 0U;
    uint8_t minute = 0U;
    TEST_ASSERT_TRUE(preview_get_local_time(&hour, &minute));
    TEST_ASSERT_EQUAL_UINT8(9U, hour);
    TEST_ASSERT_EQUAL_UINT8(41U, minute);
    fake.ticks = 1; // OS clock corrections may move wall time backward
    fake.date.hour = 8;
    fake.date.minute = 30;
    TEST_ASSERT_TRUE(preview_get_local_time(&hour, &minute));
    TEST_ASSERT_EQUAL_UINT8(8U, hour);
    TEST_ASSERT_EQUAL_UINT8(30U, minute);
    TEST_ASSERT_EQUAL_UINT(2U, fake.reads);
    TEST_ASSERT_EQUAL_UINT(2U, fake.conversions);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_local_time_rejects_missing_or_shared_outputs);
    RUN_TEST(test_local_time_preserves_outputs_on_clock_failure);
    RUN_TEST(test_local_time_preserves_outputs_on_conversion_failure);
    RUN_TEST(test_local_time_returns_hours_and_minutes_without_touching_neighbors);
    RUN_TEST(test_local_time_resamples_instead_of_caching_or_rejecting_backward_time);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
