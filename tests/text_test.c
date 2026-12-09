/*
Name: aad
Description: character drawing with actual font and framebuffer modules
*/

#include "text.h"
#include "font.h"
#include "font_8x8.h"
#include "framebuffer.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t glyphs[] = {0xB2, 0x4D, 0x81, 0x18}; // two 8x2 glyphs, A then B

void setUp(void) {

    // fixtures belong to each test
}

void tearDown(void) {

    // no heap allocations
}

static void test_char_rejects_missing_destination(void) {

    const struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    struct framebuffer missing = {0};
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_char(NULL, 0, 0, &font, 'A'));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_char(&missing, 0, 0, &font, 'A'));
}

static void test_char_propagates_font_errors_without_drawing(void) {

    uint8_t pixels[8];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 4, 2};
    struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_char(&fb, 0, 0, NULL, 'A'));
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_draw_char(&fb, 0, 0, &font, 'C'));
    font.buffer_size = 3;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, text_draw_char(&fb, 0, 0, &font, 'A'));
    font.width = 0;
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_char(&fb, 0, 0, &font, 'A'));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
}

static void test_char_propagates_destination_errors_without_drawing(void) {

    uint8_t pixels[8];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 4, 2};
    const struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_char(&fb, 16, 0, &font, 'A'));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_char(&fb, 0, 4, &font, 'A'));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_char(&fb, 9, 0, &font, 'A'));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_char(&fb, 0, 3, &font, 'A'));
    fb.buffer_size = 7;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, text_draw_char(&fb, 0, 0, &font, 'A'));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
}

static void test_char_selects_second_glyph_and_preserves_neighbors_and_padding(void) {

    uint8_t storage[14];
    memset(storage, 0xFF, sizeof(storage));
    storage[0] = 0xA5;
    storage[13] = 0x5A;
    struct framebuffer fb = {storage + 1, 12, 16, 4, 3};
    uint8_t font_bytes[sizeof(glyphs)];
    memcpy(font_bytes, glyphs, sizeof(glyphs));
    struct bitmap_font font = {font_bytes, sizeof(font_bytes), 8, 2, 'A', 'B'};
    const uint8_t expected[] = {0xA5, 0xFF, 0xFF, 0xFF, 0xF0, 0x3F, 0xFF, 0xE3, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0x5A};
    for (unsigned int repeat = 0; repeat < 2; ++repeat) {
        TEST_ASSERT_EQUAL_INT(0, text_draw_char(&fb, 3, 1, &font, 'B'));
        TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
        TEST_ASSERT_EQUAL_MEMORY(glyphs, font_bytes, sizeof(glyphs));
    }
    TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
    TEST_ASSERT_EQUAL_size_t(12, fb.buffer_size);
    TEST_ASSERT_EQUAL_UINT16(16, fb.width);
    TEST_ASSERT_EQUAL_UINT16(4, fb.height);
    TEST_ASSERT_EQUAL_UINT16(3, fb.stride);
    TEST_ASSERT_EQUAL_PTR(font_bytes, font.pixels);
    TEST_ASSERT_EQUAL_size_t(4, font.buffer_size);
    TEST_ASSERT_EQUAL_UINT8(8, font.width);
    TEST_ASSERT_EQUAL_UINT8(2, font.height);
    TEST_ASSERT_EQUAL_UINT8('A', font.first_char);
    TEST_ASSERT_EQUAL_UINT8('B', font.last_char);
}

static void test_char_odd_width_glyph_ignores_padding_and_clears_at_screen_edge(void) {

    const uint8_t data[] = {0x00, 0x7F, 0x00, 0x7F}; // blank 9x2 glyph; source padding is deliberately on
    const struct bitmap_font font = {data, sizeof(data), 9, 2, ' ', ' '};
    uint8_t storage[] = {0xA5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x5A};
    struct framebuffer fb = {storage + 1, 6, 16, 3, 2};
    const uint8_t expected[] = {0xA5, 0xFF, 0xFF, 0xFE, 0x00, 0xFE, 0x00, 0x5A};
    TEST_ASSERT_EQUAL_INT(0, text_draw_char(&fb, 7, 1, &font, ' '));
    TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
}

static void test_char_draws_real_font_asset_and_space_erases_it(void) {

    uint8_t storage[10];
    memset(storage, 0xFF, sizeof(storage));
    storage[0] = 0xA5;
    storage[9] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 8, 8, 8));
    TEST_ASSERT_EQUAL_INT(0, text_draw_char(&fb, 0, 0, &font_8x8, 'F'));
    const uint8_t expected[] = {0xA5, 0xFE, 0x62, 0x68, 0x78, 0x68, 0x60, 0xF0, 0, 0x5A};
    TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
    TEST_ASSERT_EQUAL_INT(0, text_draw_char(&fb, 0, 0, &font_8x8, ' '));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, storage + 1, 8);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[9]);
}

static void assert_measure_error(int error, const struct bitmap_font *font, const char *text, size_t length) {

    struct text_metrics metrics = {123, 456};
    TEST_ASSERT_EQUAL_INT(error, text_measure_string(font, text, length, &metrics));
    TEST_ASSERT_EQUAL_UINT16(0, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, metrics.height);
}

static void test_measure_rejects_invalid_arguments_and_fonts(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_measure_string(&font_8x8, "A", 1, NULL));
    assert_measure_error(-EINVAL, NULL, "A", 1);
    assert_measure_error(-EINVAL, &font_8x8, NULL, 1);
    struct bitmap_font font = font_8x8;
    font.pixels = NULL;
    assert_measure_error(-EINVAL, &font, "A", 1);
    font = font_8x8;
    font.width = 0;
    assert_measure_error(-EINVAL, &font, "A", 1);
    font = font_8x8;
    font.height = 0;
    assert_measure_error(-EINVAL, &font, "A", 1);
    font = font_8x8;
    font.first_char = 127;
    assert_measure_error(-EINVAL, &font, "A", 1);
    font = font_8x8;
    font.buffer_size--;
    assert_measure_error(-ENOSPC, &font, "A", 1);
}

static void test_measure_empty_requires_valid_font_and_returns_zero(void) {

    struct text_metrics metrics = {123, 456};
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, NULL, 0, &metrics));
    TEST_ASSERT_EQUAL_UINT16(0, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, metrics.height);
    metrics = (struct text_metrics){123, 456};
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, "", 0, &metrics));
    TEST_ASSERT_EQUAL_UINT16(0, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, metrics.height);
    assert_measure_error(-EINVAL, NULL, NULL, 0);
    struct bitmap_font font = font_8x8;
    font.buffer_size = 0;
    assert_measure_error(-ENOSPC, &font, NULL, 0);
}

static void test_measure_uses_explicit_length_and_preserves_input(void) {

    char text[] = {'H', 'E', 'L', 'L', 'O'}; // exactly five bytes, no terminator
    struct text_metrics metrics;
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, text, sizeof(text), &metrics));
    TEST_ASSERT_EQUAL_UINT16(40, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, metrics.height);
    TEST_ASSERT_EQUAL_MEMORY("HELLO", text, sizeof(text));
    const char prefix[] = {'A', ' ', 'B', '\n'};
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, prefix, 3, &metrics));
    TEST_ASSERT_EQUAL_UINT16(24, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, metrics.height);
    const struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font, "AB", 2, &metrics));
    TEST_ASSERT_EQUAL_UINT16(16, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(2, metrics.height);
}

static void test_measure_validates_every_character_and_font_coverage(void) {

    struct text_metrics metrics;
    for (unsigned int code = 0; code <= 255; ++code) {
        unsigned char bytes[] = {'A', (unsigned char)code};
        if (code >= 32 && code <= 126) {
            TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, (const char *)bytes, 2, &metrics));
            TEST_ASSERT_EQUAL_UINT16(16, metrics.width);
            TEST_ASSERT_EQUAL_UINT16(8, metrics.height);
        } else {
            assert_measure_error(-ENOENT, &font_8x8, (const char *)bytes, 2);
        }
    }
    const struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    assert_measure_error(-ENOENT, &font, "ABC", 3);
}

static void test_measure_width_limit_and_overflow_rejection(void) {

    char text[8192];
    memset(text, 'A', sizeof(text));
    struct text_metrics metrics;
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&font_8x8, text, 8191, &metrics));
    TEST_ASSERT_EQUAL_UINT16(65528, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, metrics.height);
    assert_measure_error(-ERANGE, &font_8x8, text, sizeof(text));
    assert_measure_error(-ERANGE, &font_8x8, text, SIZE_MAX); // rejected before reading the advertised span

    const uint8_t wide_glyph[32] = {0};
    const struct bitmap_font wide_font = {wide_glyph, sizeof(wide_glyph), 255, 1, 'A', 'A'};
    TEST_ASSERT_EQUAL_INT(0, text_measure_string(&wide_font, text, 257, &metrics));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(1, metrics.height);
    assert_measure_error(-ERANGE, &wide_font, text, 258);
}

static void test_string_rejects_invalid_calls_without_partial_drawing(void) {

    uint8_t pixels[32];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 32, 8, 4};
    struct framebuffer missing = {0};
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_string(NULL, 0, 0, &font_8x8, "A", 1));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_string(&missing, 0, 0, &font_8x8, "A", 1));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_string(&fb, 0, 0, NULL, "A", 1));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_string(&fb, 0, 0, &font_8x8, NULL, 1));
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_draw_string(&fb, 0, 0, &font_8x8, "AB\n", 3));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    struct bitmap_font font = {glyphs, sizeof(glyphs), 8, 2, 'A', 'B'};
    TEST_ASSERT_EQUAL_INT(-ENOENT, text_draw_string(&fb, 0, 0, &font, "ABC", 3));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    font.buffer_size--;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, text_draw_string(&fb, 0, 0, &font, "AB", 2));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_string(&fb, 0, 0, &font_8x8, "A", SIZE_MAX));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_string(&fb, 32, 0, &font_8x8, "AB", 2));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_string(&fb, 0, 8, &font_8x8, "AB", 2));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_string(&fb, 17, 0, &font_8x8, "AB", 2));
    TEST_ASSERT_EQUAL_INT(-ERANGE, text_draw_string(&fb, 0, 1, &font_8x8, "AB", 2));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    fb.buffer_size--;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, text_draw_string(&fb, 0, 0, &font_8x8, "AB", 2));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
}

static void test_string_empty_does_not_draw_or_require_coordinates(void) {

    uint8_t pixels[] = {0xA5};
    struct framebuffer fb = {pixels, 0, 8, 1, 1};
    TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, UINT16_MAX, UINT16_MAX, &font_8x8, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, UINT16_MAX, UINT16_MAX, &font_8x8, "", 0));
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_string(&fb, 0, 0, NULL, NULL, 0));
    TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
}

static void test_string_odd_cells_all_bit_alignments_preserve_surroundings(void) {

    uint8_t data[] = {0xBF, 0x5F, 0xDF, 0x3F}; // 3x2 A=101/010, B=110/001; padding set
    const uint8_t original[] = {0xBF, 0x5F, 0xDF, 0x3F};
    struct bitmap_font font = {data, sizeof(data), 3, 2, 'A', 'B'};
    const uint8_t expected_bits[2][6] = {{1, 0, 1, 1, 1, 0}, {0, 1, 0, 0, 0, 1}};
    char text[] = {'A', 'B'}; // no terminator
    for (uint16_t x = 0; x < 8; ++x) {
        uint8_t storage[14];
        memset(storage, 0xA5, sizeof(storage));
        struct framebuffer fb = {storage + 1, 12, 16, 4, 3};
        for (unsigned int repeat = 0; repeat < 2; ++repeat) {
            TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, x, 1, &font, text, sizeof(text)));
            for (size_t row = 0; row < 4; ++row) {
                for (size_t column = 0; column < 24; ++column) {
                    unsigned int expected = (0xA5U >> (7U - column % 8U)) & 1U;
                    if (row >= 1 && row < 3 && column >= x && column < (size_t)x + 6U) {
                        expected = expected_bits[row - 1][column - x];
                    }
                    unsigned int actual = (fb.pixels[row * 3 + column / 8] >> (7U - column % 8U)) & 1U;
                    TEST_ASSERT_EQUAL_UINT(expected, actual);
                }
            }
            TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
            TEST_ASSERT_EQUAL_HEX8(0xA5, storage[13]);
        }
        TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
        TEST_ASSERT_EQUAL_size_t(12, fb.buffer_size);
        TEST_ASSERT_EQUAL_UINT16(16, fb.width);
        TEST_ASSERT_EQUAL_UINT16(4, fb.height);
        TEST_ASSERT_EQUAL_UINT16(3, fb.stride);
    }
    TEST_ASSERT_EQUAL_MEMORY(original, data, sizeof(data));
    TEST_ASSERT_EQUAL_MEMORY("AB", text, sizeof(text));
    TEST_ASSERT_EQUAL_PTR(data, font.pixels);
    TEST_ASSERT_EQUAL_size_t(4, font.buffer_size);
    TEST_ASSERT_EQUAL_UINT8(3, font.width);
    TEST_ASSERT_EQUAL_UINT8(2, font.height);
    TEST_ASSERT_EQUAL_UINT8('A', font.first_char);
    TEST_ASSERT_EQUAL_UINT8('B', font.last_char);
}

static void test_string_real_font_spaces_and_exact_bottom_right_fit(void) {

    uint8_t pixels[24];
    memset(pixels, 0xFF, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 24, 8, 3};
    const uint8_t expected_f[] = {0xFE, 0x62, 0x68, 0x78, 0x68, 0x60, 0xF0, 0};
    TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, 0, 0, &font_8x8, "F F\n", 3));
    for (size_t row = 0; row < 8; ++row) {
        TEST_ASSERT_EQUAL_HEX8(expected_f[row], pixels[row * 3]);
        TEST_ASSERT_EQUAL_HEX8(0, pixels[row * 3 + 1]);
        TEST_ASSERT_EQUAL_HEX8(expected_f[row], pixels[row * 3 + 2]);
    }
    TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, 0, 0, &font_8x8, "   ", 3));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, pixels, sizeof(pixels));
}

static void test_string_maximum_width_preserves_padding_and_guards(void) {

    uint8_t storage[8194];
    memset(storage, 0xFF, sizeof(storage));
    struct framebuffer fb = {storage + 1, 8192, UINT16_MAX, 1, 8192};
    const uint8_t data[32] = {0};
    const struct bitmap_font font = {data, sizeof(data), 255, 1, 'A', 'A'};
    char text[257];
    memset(text, 'A', sizeof(text));
    TEST_ASSERT_EQUAL_INT(0, text_draw_string(&fb, 0, 0, &font, text, sizeof(text)));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, fb.pixels, 8191);
    TEST_ASSERT_EQUAL_HEX8(1, fb.pixels[8191]); // unused final bit stays set
    TEST_ASSERT_EQUAL_HEX8(0xFF, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, storage[8193]);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_char_rejects_missing_destination);
    RUN_TEST(test_char_propagates_font_errors_without_drawing);
    RUN_TEST(test_char_propagates_destination_errors_without_drawing);
    RUN_TEST(test_char_selects_second_glyph_and_preserves_neighbors_and_padding);
    RUN_TEST(test_char_odd_width_glyph_ignores_padding_and_clears_at_screen_edge);
    RUN_TEST(test_char_draws_real_font_asset_and_space_erases_it);
    RUN_TEST(test_measure_rejects_invalid_arguments_and_fonts);
    RUN_TEST(test_measure_empty_requires_valid_font_and_returns_zero);
    RUN_TEST(test_measure_uses_explicit_length_and_preserves_input);
    RUN_TEST(test_measure_validates_every_character_and_font_coverage);
    RUN_TEST(test_measure_width_limit_and_overflow_rejection);
    RUN_TEST(test_string_rejects_invalid_calls_without_partial_drawing);
    RUN_TEST(test_string_empty_does_not_draw_or_require_coordinates);
    RUN_TEST(test_string_odd_cells_all_bit_alignments_preserve_surroundings);
    RUN_TEST(test_string_real_font_spaces_and_exact_bottom_right_fit);
    RUN_TEST(test_string_maximum_width_preserves_padding_and_guards);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
