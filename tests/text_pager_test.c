/*
Name: aad
Description: pager initialization with actual layout and font modules
*/

#include "text_pager.h"
#include "font_8x8.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) {

    // each test owns its pager
}

void tearDown(void) {

    // no heap allocations
}

static void test_init_stores_borrowed_inputs_and_first_page(void) {

    char text[] = "HELLO WORLD THIS IS GLASS";
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, text, sizeof(text) - 1, 96, 20, 4));
    TEST_ASSERT_EQUAL_PTR(&font_8x8, pager.font);
    TEST_ASSERT_EQUAL_PTR(text, pager.text);
    TEST_ASSERT_EQUAL_size_t(25, pager.length);
    TEST_ASSERT_EQUAL_UINT16(96, pager.max_width);
    TEST_ASSERT_EQUAL_UINT16(20, pager.max_height);
    TEST_ASSERT_EQUAL_UINT16(4, pager.line_gap);
    TEST_ASSERT_EQUAL_size_t(0, pager.offset);
    TEST_ASSERT_EQUAL_size_t(20, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(88, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(20, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(2, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_MEMORY("HELLO WORLD THIS IS GLASS", text, sizeof(text));
}

static void test_init_failure_preserves_existing_pager(void) {

    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A", 1, 8, 8, 0));
    unsigned char before[sizeof(pager)];
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_init(NULL, &font_8x8, "A", 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_init(&pager, NULL, "A", 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_init(&pager, &font_8x8, NULL, 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_pager_init(&pager, &font_8x8, "A", 1, 7, 8, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_pager_init(&pager, &font_8x8, "A", 1, 8, 7, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_pager_init(&pager, &font_8x8, "A\n\r", 3, 8, 16, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    struct bitmap_font font = font_8x8;
    font.buffer_size--;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, text_pager_init(&pager, &font, "A", 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    font = font_8x8;
    font.width = 0;
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_init(&pager, &font, "A", 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
}

static void test_init_empty_and_reinitialization_replace_all_state(void) {

    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A", 1, 8, 8, 0));
    const uint8_t glyph[] = {0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font, NULL, 0, 0, 0, UINT16_MAX));
    TEST_ASSERT_EQUAL_PTR(&font, pager.font);
    TEST_ASSERT_NULL(pager.text);
    TEST_ASSERT_EQUAL_size_t(0, pager.length);
    TEST_ASSERT_EQUAL_size_t(0, pager.offset);
    TEST_ASSERT_EQUAL_UINT16(0, pager.max_width);
    TEST_ASSERT_EQUAL_UINT16(0, pager.max_height);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, pager.line_gap);
    TEST_ASSERT_EQUAL_size_t(0, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, pager.page.metrics.line_count);
    const char text[] = {'A','A','A'};
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font, text, sizeof(text), 2, 1, 0));
    TEST_ASSERT_EQUAL_PTR(text, pager.text);
    TEST_ASSERT_EQUAL_size_t(3, pager.length);
    TEST_ASSERT_EQUAL_size_t(0, pager.offset);
    TEST_ASSERT_EQUAL_UINT16(2, pager.max_width);
    TEST_ASSERT_EQUAL_UINT16(1, pager.max_height);
    TEST_ASSERT_EQUAL_UINT16(0, pager.line_gap);
    TEST_ASSERT_EQUAL_size_t(2, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(2, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
}

static void test_init_respects_length_and_first_page_validation_scope(void) {

    struct text_pager pager;
    const char exact[] = {'A','B'};
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, exact, sizeof(exact), 16, 8, 0));
    TEST_ASSERT_EQUAL_size_t(2, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(16, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\r", 1, 8, 8, 0));
    TEST_ASSERT_EQUAL_size_t(1, pager.length);
    TEST_ASSERT_EQUAL_size_t(1, pager.page.consumed);
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\n\r", 3, 8, 8, 0));
    TEST_ASSERT_EQUAL_size_t(3, pager.length);
    TEST_ASSERT_EQUAL_size_t(2, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
}

static void test_next_advances_and_preserves_configuration(void) {

    char text[] = "HELLO WORLD THIS IS GLASS";
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, text, sizeof(text) - 1, 96, 20, 4));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(20, pager.offset);
    TEST_ASSERT_EQUAL_size_t(5, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(40, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_PTR(text, pager.text);
    TEST_ASSERT_EQUAL_PTR(&font_8x8, pager.font);
    TEST_ASSERT_EQUAL_size_t(25, pager.length);
    TEST_ASSERT_EQUAL_UINT16(96, pager.max_width);
    TEST_ASSERT_EQUAL_UINT16(20, pager.max_height);
    TEST_ASSERT_EQUAL_UINT16(4, pager.line_gap);
    TEST_ASSERT_EQUAL_MEMORY("HELLO WORLD THIS IS GLASS", text, sizeof(text));
    unsigned char before[sizeof(pager)];
    memcpy(before, &pager, sizeof(pager));
    for (unsigned int repeat = 0; repeat < 3; ++repeat) {
        TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
        TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager)); // retain final page, not an empty page past the end
    }
}

static void test_next_empty_single_page_and_blank_page_progress(void) {

    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, NULL, 0, 0, 0, 0));
    unsigned char before[sizeof(pager)];
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "F", 1, 8, 8, 0));
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));

    const char text[] = {'A','B','C','D','E','F','G'};
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, text, sizeof(text), 24, 8, 0));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(3, pager.offset);
    TEST_ASSERT_EQUAL_size_t(3, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(24, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(6, pager.offset);
    TEST_ASSERT_EQUAL_size_t(1, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_MEMORY("ABCDEFG", text, sizeof(text));

    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\n\nB", 4, 8, 8, 0));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(2, pager.offset);
    TEST_ASSERT_EQUAL_size_t(1, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(3, pager.offset);
    TEST_ASSERT_EQUAL_size_t(1, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.width);
}

static void test_next_invalid_next_page_preserves_current_page(void) {

    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\n\r", 3, 8, 8, 0));
    unsigned char before[sizeof(pager)];
    memcpy(before, &pager, sizeof(pager));
    for (unsigned int repeat = 0; repeat < 2; ++repeat) {
        TEST_ASSERT_EQUAL_INT(-ENOENT, text_pager_next(&pager));
        TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    }
    const uint8_t glyph[] = {0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font, "A\nB", 3, 1, 1, 0));
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
}

static void test_next_rejects_invalid_spans_without_mutation(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_next(NULL));
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "AB", 2, 8, 8, 0));
    unsigned char before[sizeof(pager)];
    pager.offset = SIZE_MAX; // deliberate corruption to exercise the explicit span guard
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    pager.offset = 0;
    pager.page.consumed = SIZE_MAX;
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    pager.page.consumed = 0;
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
}

static void test_back_rescans_word_pages_and_restores_configuration(void) {

    char text[] = "HELLO WORLD THIS IS GLASS";
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, text, sizeof(text) - 1, 96, 8, 4));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(12, pager.offset);
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_size_t(20, pager.offset);
    TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_size_t(12, pager.offset);
    TEST_ASSERT_EQUAL_size_t(8, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(56, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_size_t(0, pager.offset);
    TEST_ASSERT_EQUAL_size_t(12, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(88, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_PTR(text, pager.text);
    TEST_ASSERT_EQUAL_PTR(&font_8x8, pager.font);
    TEST_ASSERT_EQUAL_size_t(25, pager.length);
    TEST_ASSERT_EQUAL_UINT16(96, pager.max_width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.max_height);
    TEST_ASSERT_EQUAL_UINT16(4, pager.line_gap);
    TEST_ASSERT_EQUAL_MEMORY("HELLO WORLD THIS IS GLASS", text, sizeof(text));
}

static void test_back_round_trips_long_words_and_blank_pages(void) {

    const char text[] = {'A','B','C','D','E','F','G'};
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, text, sizeof(text), 24, 8, 0));
    for (unsigned int repeat = 0; repeat < 2; ++repeat) {
        TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
        TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
        TEST_ASSERT_EQUAL_size_t(6, pager.offset);
        TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
        TEST_ASSERT_EQUAL_size_t(3, pager.offset);
        TEST_ASSERT_EQUAL_size_t(3, pager.page.consumed);
        TEST_ASSERT_EQUAL_UINT16(24, pager.page.metrics.width);
        TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
        TEST_ASSERT_EQUAL_size_t(0, pager.offset);
        TEST_ASSERT_EQUAL_size_t(3, pager.page.consumed);
    }
    TEST_ASSERT_EQUAL_MEMORY("ABCDEFG", text, sizeof(text));
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\n\nB", 4, 8, 8, 0));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_next(&pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_size_t(2, pager.offset);
    TEST_ASSERT_EQUAL_size_t(1, pager.page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, pager.page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, pager.page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, pager.page.metrics.line_count);
    TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_size_t(0, pager.offset);
    TEST_ASSERT_EQUAL_size_t(2, pager.page.consumed);
}

static void test_back_empty_and_first_page_are_unchanged(void) {

    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, NULL, 0, 0, 0, 0));
    unsigned char before[sizeof(pager)];
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "AB", 2, 8, 8, 0));
    memcpy(before, &pager, sizeof(pager));
    for (unsigned int repeat = 0; repeat < 3; ++repeat) {
        TEST_ASSERT_EQUAL_INT(0, text_pager_back(&pager));
        TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    }
}

static void test_back_invalid_boundaries_and_measurement_error_preserve_state(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_back(NULL));
    struct text_pager pager;
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "ABCDEFG", 7, 24, 8, 0));
    const size_t invalid_offsets[] = {7, SIZE_MAX, 2};
    unsigned char before[sizeof(pager)];
    for (size_t i = 0; i < sizeof(invalid_offsets) / sizeof(invalid_offsets[0]); ++i) {
        pager.offset = invalid_offsets[i]; // deliberately corrupted state for explicit boundary guards
        memcpy(before, &pager, sizeof(pager));
        TEST_ASSERT_EQUAL_INT(-EINVAL, text_pager_back(&pager));
        TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
    }
    TEST_ASSERT_EQUAL_INT(0, text_pager_init(&pager, &font_8x8, "A\n\r", 3, 8, 8, 0));
    pager.offset = 2;
    pager.max_height = 16; // deliberately invalidate saved layout so rescan encounters the bad byte
    memcpy(before, &pager, sizeof(pager));
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_pager_back(&pager));
    TEST_ASSERT_EQUAL_MEMORY(before, &pager, sizeof(pager));
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_init_stores_borrowed_inputs_and_first_page);
    RUN_TEST(test_init_failure_preserves_existing_pager);
    RUN_TEST(test_init_empty_and_reinitialization_replace_all_state);
    RUN_TEST(test_init_respects_length_and_first_page_validation_scope);
    RUN_TEST(test_next_advances_and_preserves_configuration);
    RUN_TEST(test_next_empty_single_page_and_blank_page_progress);
    RUN_TEST(test_next_invalid_next_page_preserves_current_page);
    RUN_TEST(test_next_rejects_invalid_spans_without_mutation);
    RUN_TEST(test_back_rescans_word_pages_and_restores_configuration);
    RUN_TEST(test_back_round_trips_long_words_and_blank_pages);
    RUN_TEST(test_back_empty_and_first_page_are_unchanged);
    RUN_TEST(test_back_invalid_boundaries_and_measurement_error_preserve_state);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
