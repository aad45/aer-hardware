/*
Name: aad
Description: fixed status clock rendering with real text/font/framebuffer modules
*/

#include "status_bar.h"
#include "framebuffer.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static uint8_t storage[28002];
static struct framebuffer fb;

// Frozen 8x8 font fixtures at x484: six affected bytes, with neighboring nibbles excluded.
static const uint8_t nine[8][6] = {
    {0x00, 0x07, 0x80, 0x01, 0xC3, 0x00},
    {0x00, 0x0C, 0xC3, 0x03, 0xC7, 0x00},
    {0x00, 0x0C, 0xC3, 0x06, 0xC3, 0x00},
    {0x00, 0x07, 0xC0, 0x0C, 0xC3, 0x00},
    {0x00, 0x00, 0xC0, 0x0F, 0xE3, 0x00},
    {0x00, 0x01, 0x83, 0x00, 0xC3, 0x00},
    {0x00, 0x07, 0x03, 0x01, 0xEF, 0xC0},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

static const uint8_t late[8][6] = {
    {0x07, 0x87, 0x80, 0x0F, 0xC7, 0x80},
    {0x0C, 0xCC, 0xC3, 0x0C, 0x0C, 0xC0},
    {0x00, 0xC0, 0xC3, 0x0F, 0x8C, 0xC0},
    {0x03, 0x83, 0x80, 0x00, 0xC7, 0xC0},
    {0x06, 0x00, 0xC0, 0x00, 0xC0, 0xC0},
    {0x0C, 0xCC, 0xC3, 0x0C, 0xC1, 0x80},
    {0x0F, 0xC7, 0x83, 0x07, 0x87, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

static const uint8_t midnight[8][6] = {
    {0x00, 0x07, 0xC0, 0x07, 0xC7, 0xC0},
    {0x00, 0x0C, 0x63, 0x0C, 0x6C, 0x60},
    {0x00, 0x0C, 0xE3, 0x0C, 0xEC, 0xE0},
    {0x00, 0x0D, 0xE0, 0x0D, 0xED, 0xE0},
    {0x00, 0x0F, 0x60, 0x0F, 0x6F, 0x60},
    {0x00, 0x0E, 0x63, 0x0E, 0x6E, 0x60},
    {0x00, 0x07, 0xC3, 0x07, 0xC7, 0xC0},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

void setUp(void) {

    memset(storage, 0xA5, sizeof(storage));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 28000U, 640U, 350U));
}

void tearDown(void) {

    // no dynamic allocations
}

static void assert_unchanged(void) {

    for (size_t i = 0U; i < sizeof(storage); ++i) {
        TEST_ASSERT_EQUAL_HEX8(0xA5, storage[i]);
    }
}

static void assert_clock_pixels(const uint8_t expected[8][6]) {

    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[28001]);
    TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
    TEST_ASSERT_EQUAL_size_t(28000U, fb.buffer_size);
    TEST_ASSERT_EQUAL_UINT16(640U, fb.width);
    TEST_ASSERT_EQUAL_UINT16(350U, fb.height);
    TEST_ASSERT_EQUAL_UINT16(80U, fb.stride);
    for (size_t i = 0U; i < 28000U; ++i) {
        size_t row = i / 80U;
        size_t column = i % 80U;
        uint8_t value = 0xA5;
        if (row >= 20U && row < 28U && column >= 60U && column < 66U) {
            value = expected[row - 20U][column - 60U];
            if (column == 60U) {
                value |= 0xA0; // preserve four pixels left of the slot
            }
            if (column == 65U) {
                value |= 0x05; // preserve four pixels right of the slot
            }
        }
        TEST_ASSERT_EQUAL_HEX8(value, storage[i + 1U]);
    }
}

static void test_status_clock_rejects_invalid_time_before_drawing(void) {

    TEST_ASSERT_EQUAL_INT(-ERANGE, status_bar_draw_clock(&fb, 24U, 0U));
    assert_unchanged();
    TEST_ASSERT_EQUAL_INT(-ERANGE, status_bar_draw_clock(&fb, 9U, 60U));
    assert_unchanged();
}

static void test_status_clock_rejects_invalid_destination_before_drawing(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, status_bar_draw_clock(NULL, 9U, 41U));
    struct framebuffer invalid = fb;
    invalid.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, status_bar_draw_clock(&invalid, 9U, 41U));
    invalid = fb;
    invalid.width = 523U;
    TEST_ASSERT_EQUAL_INT(-ERANGE, status_bar_draw_clock(&invalid, 9U, 41U));
    invalid = fb;
    invalid.height = 27U;
    TEST_ASSERT_EQUAL_INT(-ERANGE, status_bar_draw_clock(&invalid, 9U, 41U));
    invalid = fb;
    invalid.buffer_size = 27999U;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, status_bar_draw_clock(&invalid, 9U, 41U));
    assert_unchanged();
}

static void test_status_clock_draws_reference_time_and_preserves_other_pixels(void) {

    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 9U, 41U));
    assert_clock_pixels(nine);
}

static void test_status_clock_draws_two_digit_hour_in_same_slot(void) {

    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 23U, 59U));
    assert_clock_pixels(late);
}

static void test_status_clock_shorter_time_erases_old_digit_and_is_repeatable(void) {

    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 23U, 59U));
    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 0U, 0U));
    assert_clock_pixels(midnight);
    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 9U, 41U));
    assert_clock_pixels(nine);
    TEST_ASSERT_EQUAL_INT(0, status_bar_draw_clock(&fb, 9U, 41U));
    assert_clock_pixels(nine);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_status_clock_rejects_invalid_time_before_drawing);
    RUN_TEST(test_status_clock_rejects_invalid_destination_before_drawing);
    RUN_TEST(test_status_clock_draws_reference_time_and_preserves_other_pixels);
    RUN_TEST(test_status_clock_draws_two_digit_hour_in_same_slot);
    RUN_TEST(test_status_clock_shorter_time_erases_old_digit_and_is_repeatable);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
