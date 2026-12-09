/*
Name: aad
Description: fixed-size font lookup contract tests
*/

#include "font.h"
#include "font_8x8.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) {

    // each test owns its font descriptor and output pointer
}

void tearDown(void) {

    // no heap allocations
}

static void test_font_rejects_null_arguments(void) {

    const uint8_t data[1] = {0x80};
    struct bitmap_font font = {data, sizeof(data), 1, 1, 'A', 'A'};
    const uint8_t *glyph = data;
    TEST_ASSERT_EQUAL_INT(-EINVAL, font_get_glyph(&font, 'A', NULL));
    TEST_ASSERT_EQUAL_INT(-EINVAL, font_get_glyph(NULL, 'A', &glyph));
    TEST_ASSERT_NULL(glyph);
    font.pixels = NULL;
    glyph = data;
    TEST_ASSERT_EQUAL_INT(-EINVAL, font_get_glyph(&font, 'A', &glyph));
    TEST_ASSERT_NULL(glyph);
}

static void test_font_rejects_invalid_metadata_and_clears_output(void) {

    const uint8_t data[1] = {0};
    struct bitmap_font cases[] = {
        {data, 1, 0, 1, 'A', 'A'},
        {data, 1, 1, 0, 'A', 'A'},
        {data, 1, 1, 1, 'B', 'A'}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const uint8_t *glyph = data;
        TEST_ASSERT_EQUAL_INT(-EINVAL, font_get_glyph(&cases[i], 'A', &glyph));
        TEST_ASSERT_NULL(glyph);
    }
}

static void test_font_requires_capacity_for_the_entire_declared_range(void) {

    const uint8_t data[16] = {0};
    struct bitmap_font font = {data, sizeof(data) - 1U, 8, 8, 'A', 'B'};
    const uint8_t *glyph = data;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, font_get_glyph(&font, 'A', &glyph)); // A fits, but declared B does not
    TEST_ASSERT_NULL(glyph);
    font.buffer_size = 0;
    glyph = data;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, font_get_glyph(&font, 'A', &glyph));
    TEST_ASSERT_NULL(glyph);
}

static void test_font_returns_borrowed_glyphs_with_row_padding(void) {

    uint8_t data[20]; // three 9x3 glyphs use 18 bytes; two extra bytes are unused
    uint8_t before[20];
    memset(data, 0xA5, sizeof(data));
    memcpy(before, data, sizeof(data));
    struct bitmap_font font = {data, 18, 9, 3, 'A', 'C'};
    for (unsigned int character = 'A'; character <= 'C'; ++character) {
        const uint8_t *glyph = NULL;
        TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, (uint8_t)character, &glyph));
        TEST_ASSERT_EQUAL_PTR(data + (character - 'A') * 6U, glyph);
    }
    font.buffer_size = sizeof(data);
    const uint8_t *glyph = NULL;
    TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, 'C', &glyph));
    TEST_ASSERT_EQUAL_PTR(data + 12, glyph);
    TEST_ASSERT_EQUAL_MEMORY(before, data, sizeof(data));
    TEST_ASSERT_EQUAL_PTR(data, font.pixels);
    TEST_ASSERT_EQUAL_size_t(sizeof(data), font.buffer_size);
    TEST_ASSERT_EQUAL_UINT8(9, font.width);
    TEST_ASSERT_EQUAL_UINT8(3, font.height);
    TEST_ASSERT_EQUAL_UINT8('A', font.first_char);
    TEST_ASSERT_EQUAL_UINT8('C', font.last_char);
}

static void test_font_missing_character_clears_previous_success(void) {

    const uint8_t data[2] = {0};
    struct bitmap_font font = {data, sizeof(data), 1, 1, 'A', 'B'};
    const uint8_t *glyph = NULL;
    TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, 'A', &glyph));
    TEST_ASSERT_EQUAL_PTR(data, glyph);
    TEST_ASSERT_EQUAL_INT(-ENOENT, font_get_glyph(&font, '@', &glyph));
    TEST_ASSERT_NULL(glyph);
    glyph = data;
    TEST_ASSERT_EQUAL_INT(-ENOENT, font_get_glyph(&font, 'C', &glyph));
    TEST_ASSERT_NULL(glyph);
}

static void test_font_supports_all_256_character_codes(void) {

    uint8_t data[256] = {0};
    struct bitmap_font font = {data, sizeof(data), 1, 1, 0, UINT8_MAX};
    for (unsigned int character = 0; character <= UINT8_MAX; ++character) {
        const uint8_t *glyph = NULL;
        TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, (uint8_t)character, &glyph));
        TEST_ASSERT_EQUAL_PTR(data + character, glyph);
    }
}

static void test_font_supports_maximum_dimensions_and_single_character(void) {

    static const uint8_t data[16320] = {0}; // 2 glyphs x 32 row bytes x 255 rows
    struct bitmap_font font = {data, sizeof(data), UINT8_MAX, UINT8_MAX, 254, 255};
    const uint8_t *glyph = NULL;
    TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, 255, &glyph));
    TEST_ASSERT_EQUAL_PTR(data + 8160, glyph);
    font.buffer_size--;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, font_get_glyph(&font, 254, &glyph));
    TEST_ASSERT_NULL(glyph);
    font.first_char = 255;
    font.buffer_size = 8160;
    TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font, 255, &glyph));
    TEST_ASSERT_EQUAL_PTR(data, glyph);
}

static void test_asset_descriptor_and_all_printable_glyph_offsets(void) {

    TEST_ASSERT_EQUAL_UINT8(8, font_8x8.width);
    TEST_ASSERT_EQUAL_UINT8(8, font_8x8.height);
    TEST_ASSERT_EQUAL_UINT8(32, font_8x8.first_char);
    TEST_ASSERT_EQUAL_UINT8(126, font_8x8.last_char);
    TEST_ASSERT_EQUAL_size_t(760, font_8x8.buffer_size);
    TEST_ASSERT_NOT_NULL(font_8x8.pixels);
    for (unsigned int character = 32; character <= 126; ++character) {
        const uint8_t *glyph = NULL;
        TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font_8x8, (uint8_t)character, &glyph));
        TEST_ASSERT_EQUAL_PTR(font_8x8.pixels + (character - 32U) * 8U, glyph);
    }
}

static void test_asset_known_glyphs_are_msb_first(void) {

    const uint8_t characters[] = {' ', 'F', 'a', '~'};
    const uint8_t expected[][8] = {
        {0, 0, 0, 0, 0, 0, 0, 0},
        {0xFE, 0x62, 0x68, 0x78, 0x68, 0x60, 0xF0, 0},
        {0, 0, 0x78, 0x0C, 0x7C, 0xCC, 0x76, 0},
        {0x76, 0xDC, 0, 0, 0, 0, 0, 0}
    };
    for (size_t i = 0; i < sizeof(characters); ++i) {
        const uint8_t *glyph = NULL;
        TEST_ASSERT_EQUAL_INT(0, font_get_glyph(&font_8x8, characters[i], &glyph));
        TEST_ASSERT_EQUAL_MEMORY(expected[i], glyph, 8);
    }
}

static void test_asset_rejects_controls_and_non_ascii(void) {

    const uint8_t unsupported[] = {0, 10, 31, 127, 128, 255};
    for (size_t i = 0; i < sizeof(unsupported); ++i) {
        const uint8_t *glyph = font_8x8.pixels;
        TEST_ASSERT_EQUAL_INT(-ENOENT, font_get_glyph(&font_8x8, unsupported[i], &glyph));
        TEST_ASSERT_NULL(glyph);
    }
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_font_rejects_null_arguments);
    RUN_TEST(test_font_rejects_invalid_metadata_and_clears_output);
    RUN_TEST(test_font_requires_capacity_for_the_entire_declared_range);
    RUN_TEST(test_font_returns_borrowed_glyphs_with_row_padding);
    RUN_TEST(test_font_missing_character_clears_previous_success);
    RUN_TEST(test_font_supports_all_256_character_codes);
    RUN_TEST(test_font_supports_maximum_dimensions_and_single_character);
    RUN_TEST(test_asset_descriptor_and_all_printable_glyph_offsets);
    RUN_TEST(test_asset_known_glyphs_are_msb_first);
    RUN_TEST(test_asset_rejects_controls_and_non_ascii);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
