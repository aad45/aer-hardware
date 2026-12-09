/*
Name: aad
Description: bounded line breaking with actual font validation
*/

#include "text_layout.h"
#include "font.h"
#include "framebuffer.h"
#include "font_8x8.h"
#include "unity.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) {

    // each case owns its input and output
}

void tearDown(void) {

    // no heap allocations
}

static void expect_line(const char *text, size_t length, uint16_t width, size_t offset, size_t visible, size_t consumed) {

    struct text_line line = {99, 99, 99};
    TEST_ASSERT_EQUAL_INT(0, text_next_line(&font_8x8, text, length, width, &line));
    TEST_ASSERT_EQUAL_size_t(offset, line.offset);
    TEST_ASSERT_EQUAL_size_t(visible, line.length);
    TEST_ASSERT_EQUAL_size_t(consumed, line.consumed);
}

static void expect_error(int error, const struct bitmap_font *font, const char *text, size_t length, uint16_t width) {

    struct text_line line = {99, 99, 99};
    TEST_ASSERT_EQUAL_INT(error, text_next_line(font, text, length, width, &line));
    TEST_ASSERT_EQUAL_size_t(0, line.offset);
    TEST_ASSERT_EQUAL_size_t(0, line.length);
    TEST_ASSERT_EQUAL_size_t(0, line.consumed);
}

static void test_line_invalid_arguments_and_font_errors(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_next_line(&font_8x8, "A", 1, 8, NULL));
    expect_error(-EINVAL, NULL, "A", 1, 8);
    expect_error(-EINVAL, &font_8x8, NULL, 1, 8);
    struct bitmap_font font = font_8x8;
    font.pixels = NULL;
    expect_error(-EINVAL, &font, "A", 1, 8);
    font = font_8x8;
    font.width = 0;
    expect_error(-EINVAL, &font, "A", 1, 8);
    font = font_8x8;
    font.height = 0;
    expect_error(-EINVAL, &font, "A", 1, 8);
    font = font_8x8;
    font.first_char = 127;
    expect_error(-EINVAL, &font, "A", 1, 8);
    font = font_8x8;
    font.buffer_size--;
    expect_error(-ENOSPC, &font, "A", 1, 8);
}

static void test_line_empty_and_minimum_width(void) {

    expect_line(NULL, 0, 0, 0, 0, 0);
    expect_line("", 0, 0, 0, 0, 0);
    expect_error(-EINVAL, NULL, NULL, 0, 0);
    expect_error(-ERANGE, &font_8x8, "A", 1, 0);
    expect_error(-ERANGE, &font_8x8, "A", 1, 7);
    expect_error(-ERANGE, &font_8x8, "\n", 1, 7);
    expect_line("A", 1, 8, 0, 1, 1);
    expect_line("AB", 2, 15, 0, 1, 1);
    expect_line("AB", 2, 16, 0, 2, 2);
}

static void test_line_word_boundaries_and_long_words(void) {

    expect_line("HELLO WORLD", 11, 48, 0, 5, 6);
    expect_line("AB CDEF", 7, 40, 0, 2, 3); // move the unfinished second word
    expect_line("ABCDEFG", 7, 48, 0, 6, 6);
    expect_line("ABCDEF", 6, 48, 0, 6, 6);
    expect_line("ABCDEF G", 8, 48, 0, 6, 7); // consume the boundary separator
    expect_line("AB CD", 5, 40, 0, 5, 5); // internal space remains visible
}

static void test_line_spaces_and_explicit_newlines(void) {

    expect_line("  HI\nNEXT", 9, 48, 2, 2, 5);
    expect_line("   ", 3, 8, 3, 0, 3);
    expect_line("HI  ", 4, 48, 0, 2, 4);
    expect_line("A  BCDE", 7, 40, 0, 1, 3);
    expect_line("\nNEXT", 5, 48, 0, 0, 1);
    expect_line(" \n", 2, 48, 1, 0, 2);
    expect_line("ABCDEF\n", 7, 48, 0, 6, 7);
    expect_line("A\n\nB", 4, 48, 0, 1, 2);
    expect_line("\nB", 2, 48, 0, 0, 1);
}

static void test_line_bounded_input_and_lookahead(void) {

    char text[] = {'A', 'B', 'C'}; // exact storage, no terminator
    expect_line(text, sizeof(text), 24, 0, 3, 3);
    TEST_ASSERT_EQUAL_MEMORY("ABC", text, sizeof(text));
    expect_line("AB\r", 2, 16, 0, 2, 2); // excluded suffix must not be examined
    expect_error(-ENOENT, &font_8x8, "AB\r", 3, 16); // invalid lookahead
    expect_line("ABC\r", 4, 16, 0, 2, 2); // bytes beyond lookahead belong to later calls
    expect_line("A\n\r", 3, 16, 0, 1, 2); // stop at the explicit break
}

static void test_line_character_policy_and_narrow_font(void) {

    for (unsigned int code = 0; code <= 255; ++code) {
        unsigned char text[] = {(unsigned char)code};
        if (code == '\n') {
            expect_line((const char *)text, 1, 8, 0, 0, 1);
        } else if (code == ' ') {
            expect_line((const char *)text, 1, 8, 1, 0, 1);
        } else if (code >= 33 && code <= 126) {
            expect_line((const char *)text, 1, 8, 0, 1, 1);
        } else {
            expect_error(-ENOENT, &font_8x8, (const char *)text, 1, 8);
        }
    }
    const uint8_t data[] = {0};
    const struct bitmap_font font = {data, sizeof(data), 1, 1, 'A', 'A'};
    expect_error(-ENOENT, &font, " A", 2, 8); // skipped space must exist
    expect_error(-ENOENT, &font, "AB", 2, 8);
    struct text_line line;
    TEST_ASSERT_EQUAL_INT(0, text_next_line(&font, "AA\n", 3, 2, &line));
    TEST_ASSERT_EQUAL_size_t(2, line.length);
    TEST_ASSERT_EQUAL_size_t(3, line.consumed); // newline needs no glyph
}

static void test_line_iteration_and_progress(void) {

    const char text[] = "  HELLO WORLD\n\nABCDEFGHI  END";
    const char *expected[] = {"HELLO", "WORLD", "", "ABCDEF", "GHI", "END"};
    size_t offset = 0;
    for (size_t index = 0; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        struct text_line line;
        size_t remaining = sizeof(text) - 1 - offset;
        TEST_ASSERT_EQUAL_INT(0, text_next_line(&font_8x8, text + offset, remaining, 48, &line));
        TEST_ASSERT_TRUE(line.consumed > 0 && line.consumed <= remaining);
        TEST_ASSERT_EQUAL_size_t(strlen(expected[index]), line.length);
        if (line.length != 0) {
            TEST_ASSERT_EQUAL_MEMORY(expected[index], text + offset + line.offset, line.length);
        }
        offset += line.consumed;
    }
    TEST_ASSERT_EQUAL_size_t(sizeof(text) - 1, offset);
    expect_line(text + offset, 0, 48, 0, 0, 0);
}

static void test_line_maximum_width_and_leading_space_span(void) {

    char text[8192];
    memset(text, 'A', sizeof(text));
    expect_line(text, sizeof(text), UINT16_MAX, 0, 8191, 8191);
    memset(text, ' ', sizeof(text));
    text[8191] = 'A';
    expect_line(text, sizeof(text), 8, 8191, 1, 8192);
    TEST_ASSERT_EACH_EQUAL_HEX8(' ', text, 8191);
    TEST_ASSERT_EQUAL_CHAR('A', text[8191]);
}

static void expect_wrapped(const char *text, size_t length, uint16_t max_width, uint16_t gap, uint16_t width, uint16_t height, uint16_t count) {

    struct text_wrapped_metrics metrics = {99, 99, 99};
    TEST_ASSERT_EQUAL_INT(0, text_measure_wrapped(&font_8x8, text, length, max_width, gap, &metrics));
    TEST_ASSERT_EQUAL_UINT16(width, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(height, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(count, metrics.line_count);
}

static void expect_wrapped_error(int error, const struct bitmap_font *font, const char *text, size_t length, uint16_t width, uint16_t gap) {

    struct text_wrapped_metrics metrics = {99, 99, 99};
    TEST_ASSERT_EQUAL_INT(error, text_measure_wrapped(font, text, length, width, gap, &metrics));
    TEST_ASSERT_EQUAL_UINT16(0, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, metrics.line_count);
}

static void test_wrapped_errors_clear_all_output_fields(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_measure_wrapped(&font_8x8, "A", 1, 8, 0, NULL));
    expect_wrapped_error(-EINVAL, NULL, "A", 1, 8, 0);
    expect_wrapped_error(-EINVAL, &font_8x8, NULL, 1, 8, 0);
    expect_wrapped_error(-ERANGE, &font_8x8, "A", 1, 7, 0);
    struct bitmap_font font = font_8x8;
    font.width = 0;
    expect_wrapped_error(-EINVAL, &font, "A", 1, 8, 0);
    font = font_8x8;
    font.buffer_size--;
    expect_wrapped_error(-ENOSPC, &font, "A", 1, 8, 0);
    expect_wrapped_error(-ENOENT, &font_8x8, "A\nB\n\r", 5, 8, 0); // failure after two valid lines
    const uint8_t glyph[] = {0};
    const struct bitmap_font narrow = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    expect_wrapped_error(-ENOENT, &narrow, "A\nB", 3, 1, 0);
}

static void test_wrapped_empty_spaces_and_newlines(void) {

    expect_wrapped(NULL, 0, 0, UINT16_MAX, 0, 0, 0);
    expect_wrapped("", 0, 0, 0, 0, 0, 0);
    expect_wrapped_error(-EINVAL, NULL, NULL, 0, 0, 0);
    expect_wrapped("   ", 3, 8, 2, 0, 8, 1);
    expect_wrapped("\n", 1, 8, 2, 0, 8, 1);
    expect_wrapped("\n\n", 2, 8, 2, 0, 18, 2);
    expect_wrapped("A\n", 2, 8, 2, 8, 8, 1); // no synthetic final line
    expect_wrapped("A\n\nB", 4, 8, 2, 8, 28, 3);
}

static void test_wrapped_word_width_spacing_and_explicit_length(void) {

    char text[] = {'H', 'E', 'L', 'L', 'O', ' ', 'W', 'O', 'R', 'L', 'D'};
    expect_wrapped(text, sizeof(text), 48, 2, 40, 18, 2);
    TEST_ASSERT_EQUAL_MEMORY("HELLO WORLD", text, sizeof(text));
    expect_wrapped("HELLO WORLD", 11, 88, UINT16_MAX, 88, 8, 1); // single line has no gap
    expect_wrapped("ABCDEFG", 7, 24, 1, 24, 26, 3);
    expect_wrapped("A\nBCD\nEF", 8, 80, 0, 24, 24, 3);
    expect_wrapped("AB\r", 2, 16, 0, 16, 8, 1); // do not read the excluded suffix
    expect_wrapped("  HI  ", 6, 48, 2, 16, 8, 1);
    const uint8_t glyph[] = {0, 0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 3, 2, 'A', 'A'};
    struct text_wrapped_metrics metrics;
    TEST_ASSERT_EQUAL_INT(0, text_measure_wrapped(&font, "AAA", 3, 6, 3, &metrics));
    TEST_ASSERT_EQUAL_UINT16(6, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(7, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(2, metrics.line_count);
}

static void test_wrapped_height_boundary_and_large_gap(void) {

    expect_wrapped("A\nB", 3, 8, 65519, 8, UINT16_MAX, 2);
    expect_wrapped_error(-ERANGE, &font_8x8, "A\nB", 3, 8, 65520);
    expect_wrapped_error(-ERANGE, &font_8x8, "A\nB", 3, 8, UINT16_MAX);
    expect_wrapped("A", 1, 8, UINT16_MAX, 8, 8, 1);
}

static void test_wrapped_maximum_line_count_and_width(void) {

    static char text[65536]; // host-only boundary fixture
    memset(text, '\n', sizeof(text));
    const uint8_t glyph[] = {0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    struct text_wrapped_metrics metrics;
    TEST_ASSERT_EQUAL_INT(0, text_measure_wrapped(&font, text, 65535, 1, 0, &metrics));
    TEST_ASSERT_EQUAL_UINT16(0, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, metrics.line_count);
    expect_wrapped_error(-ERANGE, &font, text, sizeof(text), 1, 0);
    memset(text, 'A', sizeof(text));
    TEST_ASSERT_EQUAL_INT(0, text_measure_wrapped(&font, text, 65535, UINT16_MAX, 0, &metrics));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(1, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, metrics.line_count);
    TEST_ASSERT_EQUAL_INT(0, text_measure_wrapped(&font, text, sizeof(text), UINT16_MAX, 0, &metrics));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, metrics.width);
    TEST_ASSERT_EQUAL_UINT16(2, metrics.height);
    TEST_ASSERT_EQUAL_UINT16(2, metrics.line_count);
    TEST_ASSERT_EACH_EQUAL_HEX8('A', text, sizeof(text));
}

static void expect_draw_error(int error, struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text, size_t length, uint16_t gap, const uint8_t *storage, size_t size) {

    TEST_ASSERT_EQUAL_INT(error, text_draw_wrapped(fb, box, font, text, length, gap, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, storage, size); // no earlier line may have been drawn
}

static void test_draw_wrapped_validation_preserves_all_pixels(void) {

    uint8_t pixels[64];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 32, 16, 4};
    struct framebuffer missing = {0};
    const struct text_box box = {0, 0, 16, 16};
    expect_draw_error(-EINVAL, NULL, &box, &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
    expect_draw_error(-EINVAL, &missing, &box, &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
    expect_draw_error(-EINVAL, &fb, NULL, &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
    const struct text_box bad[] = {{0,0,0,1}, {0,0,1,0}, {32,0,1,1}, {0,16,1,1}, {31,0,2,1}, {0,15,1,2}};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        expect_draw_error(i < 2 ? -EINVAL : -ERANGE, &fb, &bad[i], &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
    }
    expect_draw_error(-EINVAL, &fb, &box, NULL, "A", 1, 0, pixels, sizeof(pixels));
    expect_draw_error(-EINVAL, &fb, &box, &font_8x8, NULL, 1, 0, pixels, sizeof(pixels));
    expect_draw_error(-ENOENT, &fb, &box, &font_8x8, "A\nB\r", 4, 0, pixels, sizeof(pixels));
    expect_draw_error(-ERANGE, &fb, &box, &font_8x8, "A\nB", 3, 1, pixels, sizeof(pixels));
    expect_draw_error(-ERANGE, &fb, &box, &font_8x8, "A\nB", 3, UINT16_MAX, pixels, sizeof(pixels));
    const struct text_box narrow = {0, 0, 7, 16};
    expect_draw_error(-ERANGE, &fb, &narrow, &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
    struct bitmap_font font = font_8x8;
    font.buffer_size--;
    expect_draw_error(-ENOSPC, &fb, &box, &font, "A", 1, 0, pixels, sizeof(pixels));
    fb.buffer_size--;
    expect_draw_error(-ENOSPC, &fb, &box, &font_8x8, "A", 1, 0, pixels, sizeof(pixels));
}

static void test_draw_wrapped_empty_and_blank_lines_leave_pixels_unchanged(void) {

    uint8_t pixels[32];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 16, 2};
    const struct text_box box = {0, 0, 16, 16};
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, NULL, 0, 0, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, "", 0, 0, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, "   ", 3, 0, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, "\n\n", 2, 0, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    expect_draw_error(-EINVAL, &fb, &box, NULL, NULL, 0, 0, pixels, sizeof(pixels));
    fb.buffer_size--;
    expect_draw_error(-ENOSPC, &fb, &box, &font_8x8, NULL, 0, 0, pixels, sizeof(pixels));
}

static void test_draw_wrapped_odd_glyphs_all_alignments_and_gap_preservation(void) {

    uint8_t glyphs[] = {0xBF, 0x5F, 0xDF, 0x3F}; // A=101/010, B=110/001; padding set
    const uint8_t original[] = {0xBF, 0x5F, 0xDF, 0x3F};
    struct bitmap_font font = {glyphs, sizeof(glyphs), 3, 2, 'A', 'B'};
    char text[] = {'A', 'B', '\n', 'B'};
    const uint8_t first[2][6] = {{1,0,1,1,1,0}, {0,1,0,0,0,1}};
    const uint8_t second[2][3] = {{1,1,0}, {0,0,1}};
    for (uint16_t x = 0; x < 8; ++x) {
        uint8_t storage[20];
        memset(storage, 0xA5, sizeof(storage));
        struct framebuffer fb = {storage + 1, 18, 16, 6, 3};
        const struct text_box box = {x, 1, 6, 5};
        for (unsigned int repeat = 0; repeat < 2; ++repeat) {
            TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font, text, sizeof(text), 1, TEXT_ALIGN_LEFT));
            for (size_t row = 0; row < 6; ++row) {
                for (size_t column = 0; column < 24; ++column) {
                    unsigned int expected = (0xA5U >> (7U - column % 8U)) & 1U;
                    if (row >= 1 && row <= 2 && column >= x && column < (size_t)x + 6) {
                        expected = first[row - 1][column - x];
                    } else if (row >= 4 && column >= x && column < (size_t)x + 3) {
                        expected = second[row - 4][column - x];
                    }
                    unsigned int actual = (fb.pixels[row * 3 + column / 8] >> (7U - column % 8U)) & 1U;
                    TEST_ASSERT_EQUAL_UINT(expected, actual);
                }
            }
            TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
            TEST_ASSERT_EQUAL_HEX8(0xA5, storage[19]);
        }
        TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
        TEST_ASSERT_EQUAL_size_t(18, fb.buffer_size);
        TEST_ASSERT_EQUAL_UINT16(16, fb.width);
        TEST_ASSERT_EQUAL_UINT16(6, fb.height);
        TEST_ASSERT_EQUAL_UINT16(3, fb.stride);
        TEST_ASSERT_EQUAL_UINT16(x, box.x);
        TEST_ASSERT_EQUAL_UINT16(1, box.y);
        TEST_ASSERT_EQUAL_UINT16(6, box.width);
        TEST_ASSERT_EQUAL_UINT16(5, box.height);
    }
    TEST_ASSERT_EQUAL_MEMORY(original, glyphs, sizeof(glyphs));
    TEST_ASSERT_EQUAL_MEMORY("AB\nB", text, sizeof(text));
    TEST_ASSERT_EQUAL_PTR(glyphs, font.pixels);
    TEST_ASSERT_EQUAL_size_t(4, font.buffer_size);
    TEST_ASSERT_EQUAL_UINT8(3, font.width);
    TEST_ASSERT_EQUAL_UINT8(2, font.height);
    TEST_ASSERT_EQUAL_UINT8('A', font.first_char);
    TEST_ASSERT_EQUAL_UINT8('B', font.last_char);
}

static void test_draw_wrapped_real_font_word_wrap_and_internal_space(void) {

    uint8_t pixels[32];
    memset(pixels, 0xFF, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 16, 2};
    const struct text_box box = {0, 0, 16, 16};
    const uint8_t f[] = {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0};
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, "F F\r", 3, 0, TEXT_ALIGN_LEFT));
    for (size_t row = 0; row < 16; ++row) {
        TEST_ASSERT_EQUAL_HEX8(f[row % 8], pixels[row * 2]);
        TEST_ASSERT_EQUAL_HEX8(0xFF, pixels[row * 2 + 1]); // trailing space and unused box area are untouched
    }
    uint8_t wide[24];
    memset(wide, 0xFF, sizeof(wide));
    struct framebuffer wide_fb = {wide, sizeof(wide), 24, 8, 3};
    const struct text_box wide_box = {0, 0, 24, 8};
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&wide_fb, &wide_box, &font_8x8, "F F", 3, 0, TEXT_ALIGN_LEFT));
    for (size_t row = 0; row < 8; ++row) {
        TEST_ASSERT_EQUAL_HEX8(f[row], wide[row * 3]);
        TEST_ASSERT_EQUAL_HEX8(0, wide[row * 3 + 1]); // internal space is drawn and erased
        TEST_ASSERT_EQUAL_HEX8(f[row], wide[row * 3 + 2]);
    }
}

static void test_draw_wrapped_maximum_y_and_no_final_gap(void) {

    static uint8_t pixels[65535];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 8, UINT16_MAX, 1};
    const struct text_box box = {0, 65527, 8, 8};
    const uint8_t f[] = {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0};
    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font_8x8, "F", 1, UINT16_MAX, TEXT_ALIGN_LEFT));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, 65527);
    TEST_ASSERT_EQUAL_MEMORY(f, pixels + 65527, sizeof(f));
}

static void test_alignment_rejects_invalid_modes_without_writes(void) {

    uint8_t pixels[8];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 8, 8, 1};
    const struct text_box box = {0, 0, 8, 8};
    const enum text_alignment invalid[] = {(enum text_alignment)-1, (enum text_alignment)3};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_wrapped(&fb, &box, &font_8x8, "F", 1, 0, invalid[i]));
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
        TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_wrapped(&fb, &box, &font_8x8, NULL, 0, 0, invalid[i]));
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    }
}

static void test_alignment_mixed_lines_odd_space_and_all_bit_offsets(void) {

    const uint8_t glyphs[] = {0xBF, 0x5F, 0xDF, 0x3F};
    const struct bitmap_font font = {glyphs, sizeof(glyphs), 3, 2, 'A', 'B'};
    const enum text_alignment modes[] = {TEXT_ALIGN_LEFT, TEXT_ALIGN_CENTER, TEXT_ALIGN_RIGHT};
    const uint8_t shifts[3][4][2] = {
        {{0,0}, {0,0}, {0,0}, {0,0}},
        {{0,1}, {0,2}, {1,2}, {1,3}},
        {{0,3}, {1,4}, {2,5}, {3,6}}
    }; // hand-calculated offsets for 6/7/8/9-pixel boxes and 6/3-pixel lines
    const uint8_t first[2][6] = {{1,0,1,1,1,0}, {0,1,0,0,0,1}};
    const uint8_t second[2][3] = {{1,1,0}, {0,0,1}};
    for (size_t mode = 0; mode < 3; ++mode) {
        for (uint16_t width = 6; width <= 9; ++width) {
            for (uint16_t x = 0; x < 8; ++x) {
                uint8_t storage[26];
                memset(storage, 0xA5, sizeof(storage));
                struct framebuffer fb = {storage + 1, 24, 24, 6, 4};
                const struct text_box box = {x, 1, width, 5};
                size_t first_x = x + shifts[mode][width - 6][0];
                size_t second_x = x + shifts[mode][width - 6][1];
                for (unsigned int repeat = 0; repeat < 2; ++repeat) {
                    TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font, "AB\nB", 4, 1, modes[mode]));
                    for (size_t row = 0; row < 6; ++row) {
                        for (size_t column = 0; column < 32; ++column) {
                            unsigned int expected = (0xA5U >> (7U - column % 8U)) & 1U;
                            if (row >= 1 && row <= 2 && column >= first_x && column < first_x + 6) {
                                expected = first[row - 1][column - first_x];
                            } else if (row >= 4 && column >= second_x && column < second_x + 3) {
                                expected = second[row - 4][column - second_x];
                            }
                            unsigned int actual = (fb.pixels[row * 4 + column / 8] >> (7U - column % 8U)) & 1U;
                            TEST_ASSERT_EQUAL_UINT(expected, actual);
                        }
                    }
                    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
                    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[25]);
                }
            }
        }
    }
}

static void test_alignment_exact_fit_at_maximum_x(void) {

    uint8_t pixels[8192];
    const uint8_t glyph[] = {0xA0}; // 101
    const struct bitmap_font font = {glyph, sizeof(glyph), 3, 1, 'A', 'A'};
    struct framebuffer fb = {pixels, sizeof(pixels), UINT16_MAX, 1, 8192};
    const struct text_box box = {65532, 0, 3, 1};
    const enum text_alignment modes[] = {TEXT_ALIGN_LEFT, TEXT_ALIGN_CENTER, TEXT_ALIGN_RIGHT};
    for (size_t mode = 0; mode < 3; ++mode) {
        memset(pixels, 0xA5, sizeof(pixels));
        TEST_ASSERT_EQUAL_INT(0, text_draw_wrapped(&fb, &box, &font, "A", 1, 0, modes[mode]));
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, 8191);
        TEST_ASSERT_EQUAL_HEX8(0xAB, pixels[8191]); // glyph bits changed, final padding bit preserved
    }
}

static void expect_page(const char *text, size_t length, uint16_t width, uint16_t height, uint16_t gap, size_t consumed, uint16_t visible_width, uint16_t used_height, uint16_t lines) {

    struct text_page page = {99, {99, 99, 99}};
    TEST_ASSERT_EQUAL_INT(0, text_measure_page(&font_8x8, text, length, width, height, gap, &page));
    TEST_ASSERT_EQUAL_size_t(consumed, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(visible_width, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(used_height, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(lines, page.metrics.line_count);
}

static void expect_page_error(int error, const struct bitmap_font *font, const char *text, size_t length, uint16_t width, uint16_t height) {

    struct text_page page = {99, {99, 99, 99}};
    TEST_ASSERT_EQUAL_INT(error, text_measure_page(font, text, length, width, height, 0, &page));
    TEST_ASSERT_EQUAL_size_t(0, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.line_count);
}

static void test_page_invalid_inputs_and_empty_semantics(void) {

    TEST_ASSERT_EQUAL_INT(-EINVAL, text_measure_page(&font_8x8, "A", 1, 8, 8, 0, NULL));
    expect_page_error(-EINVAL, NULL, "A", 1, 8, 8);
    expect_page_error(-EINVAL, &font_8x8, NULL, 1, 8, 8);
    struct bitmap_font font = font_8x8;
    font.width = 0;
    expect_page_error(-EINVAL, &font, "A", 1, 8, 8);
    font = font_8x8;
    font.buffer_size--;
    expect_page_error(-ENOSPC, &font, "A", 1, 8, 8);
    expect_page_error(-ERANGE, &font_8x8, "A", 1, 7, 8);
    expect_page_error(-ERANGE, &font_8x8, "A", 1, 8, 7);
    expect_page(NULL, 0, 0, 0, UINT16_MAX, 0, 0, 0, 0);
    expect_page("", 0, 0, 0, 0, 0, 0, 0, 0);
    expect_page_error(-EINVAL, NULL, NULL, 0, 0, 0);
}

static void test_page_exact_fit_spacing_and_continuation(void) {

    const char text[] = "HELLO WORLD THIS IS GLASS";
    expect_page(text, sizeof(text) - 1, 96, 20, 4, 20, 88, 20, 2);
    expect_page(text + 20, 5, 96, 20, 4, 5, 40, 8, 1);
    expect_page(text, sizeof(text) - 1, 96, 19, 4, 12, 88, 8, 1);
    expect_page(text, sizeof(text) - 1, 96, 32, 4, 25, 88, 32, 3);
    expect_page("A\nB", 3, 8, UINT16_MAX, UINT16_MAX, 2, 8, 8, 1);
    expect_page("A\nB", 3, 8, UINT16_MAX, 65519, 3, 8, UINT16_MAX, 2);
    expect_page("A\nB", 3, 8, UINT16_MAX, 65520, 2, 8, 8, 1);
}

static void test_page_spaces_blank_lines_and_long_word_progress(void) {

    expect_page("   ", 3, 8, 8, 0, 3, 0, 8, 1);
    expect_page("\n\nA", 3, 8, 16, 0, 2, 0, 16, 2);
    expect_page("A\n", 2, 8, 16, 0, 2, 8, 8, 1);
    char text[] = {'A','B','C','D','E','F','G'};
    size_t offset = 0;
    const size_t expected_consumed[] = {3,3,1};
    for (size_t i = 0; i < 3; ++i) {
        struct text_page page;
        TEST_ASSERT_EQUAL_INT(0, text_measure_page(&font_8x8, text + offset, sizeof(text) - offset, 24, 8, 0, &page));
        TEST_ASSERT_EQUAL_size_t(expected_consumed[i], page.consumed);
        TEST_ASSERT_EQUAL_UINT16(expected_consumed[i] * 8, page.metrics.width);
        TEST_ASSERT_EQUAL_UINT16(8, page.metrics.height);
        TEST_ASSERT_EQUAL_UINT16(1, page.metrics.line_count);
        offset += page.consumed;
    }
    TEST_ASSERT_EQUAL_size_t(sizeof(text), offset);
    TEST_ASSERT_EQUAL_MEMORY("ABCDEFG", text, sizeof(text));
}

static void test_page_validation_scope_and_late_errors(void) {

    expect_page("A\n\r", 3, 8, 8, 0, 2, 8, 8, 1); // next page is not scanned
    expect_page_error(-ENOENT, &font_8x8, "A\n\r", 3, 8, 16);
    expect_page_error(-ENOENT, &font_8x8, "A\r", 2, 8, 8); // horizontal lookahead is examined
    expect_page("AB\r", 3, 8, 8, 0, 1, 8, 8, 1);
    expect_page("A\r", 1, 8, 8, 0, 1, 8, 8, 1); // excluded suffix
    const uint8_t glyph[] = {0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    expect_page_error(-ENOENT, &font, "A\nB", 3, 1, 2);
}

static void test_page_maximum_dimensions_and_line_count(void) {

    static char text[65536];
    memset(text, '\n', sizeof(text));
    const uint8_t glyph[] = {0};
    const struct bitmap_font font = {glyph, sizeof(glyph), 1, 1, 'A', 'A'};
    struct text_page page;
    TEST_ASSERT_EQUAL_INT(0, text_measure_page(&font, text, sizeof(text), 1, UINT16_MAX, 0, &page));
    TEST_ASSERT_EQUAL_size_t(65535, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, page.metrics.line_count);
    memset(text, 'A', sizeof(text));
    TEST_ASSERT_EQUAL_INT(0, text_measure_page(&font, text, sizeof(text), UINT16_MAX, 1, 0, &page));
    TEST_ASSERT_EQUAL_size_t(65535, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(1, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, page.metrics.line_count);
    TEST_ASSERT_EACH_EQUAL_HEX8('A', text, sizeof(text));
}

static void expect_page_draw_error(int error, struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font,
    const char *text, size_t length, enum text_alignment alignment, const uint8_t *pixels, size_t size) {

    struct text_page page = {99, {99, 99, 99}};
    TEST_ASSERT_EQUAL_INT(error, text_draw_page(fb, box, font, text, length, 0, alignment, &page));
    TEST_ASSERT_EQUAL_size_t(0, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.line_count);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, size);
}

static void test_page_draw_errors_preserve_pixels_and_clear_result(void) {

    uint8_t pixels[32];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 16, 2};
    struct framebuffer missing = {0};
    const struct text_box box = {0, 0, 8, 16};
    TEST_ASSERT_EQUAL_INT(-EINVAL, text_draw_page(&fb, &box, &font_8x8, "F", 1, 0, TEXT_ALIGN_LEFT, NULL));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, NULL, &box, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, &missing, &box, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, &fb, NULL, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, &fb, &box, NULL, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, &fb, &box, &font_8x8, NULL, 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    expect_page_draw_error(-EINVAL, &fb, &box, &font_8x8, "F", 1, (enum text_alignment)3, pixels, sizeof(pixels));
    expect_page_draw_error(-ENOENT, &fb, &box, &font_8x8, "F\n\r", 3, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    const struct text_box outside = {9, 0, 8, 16};
    expect_page_draw_error(-ERANGE, &fb, &outside, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    const struct text_box short_box = {0, 0, 8, 7};
    expect_page_draw_error(-ERANGE, &fb, &short_box, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    struct bitmap_font font = font_8x8;
    font.buffer_size--;
    expect_page_draw_error(-ENOSPC, &fb, &box, &font, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
    fb.buffer_size--;
    expect_page_draw_error(-ENOSPC, &fb, &box, &font_8x8, "F", 1, TEXT_ALIGN_LEFT, pixels, sizeof(pixels));
}

static void test_page_draw_real_font_continuation_and_opaque_replacement(void) {

    uint8_t storage[10];
    memset(storage, 0xA5, sizeof(storage));
    struct framebuffer fb = {storage + 1, 8, 8, 8, 1};
    const struct text_box box = {0, 0, 8, 8};
    char text[] = {'F', ' ', 'A'};
    const uint8_t f[] = {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0};
    const uint8_t a[] = {0x30,0x78,0xCC,0xCC,0xFC,0xCC,0xCC,0};
    struct text_page page;
    TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font_8x8, text, sizeof(text), 4, TEXT_ALIGN_LEFT, &page));
    TEST_ASSERT_EQUAL_size_t(2, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(8, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, page.metrics.line_count);
    TEST_ASSERT_EQUAL_MEMORY(f, fb.pixels, 8);
    size_t offset = page.consumed;
    TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font_8x8, text + offset, sizeof(text) - offset, 4, TEXT_ALIGN_LEFT, &page));
    TEST_ASSERT_EQUAL_size_t(1, page.consumed);
    TEST_ASSERT_EQUAL_MEMORY(a, fb.pixels, 8);
    TEST_ASSERT_EQUAL_MEMORY("F A", text, sizeof(text));
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[9]);
    TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
    TEST_ASSERT_EQUAL_size_t(8, fb.buffer_size);
}

static void test_page_draw_alignment_and_partial_last_byte(void) {

    const uint8_t glyph[] = {0xA0}; // 3 pixels:101
    const struct bitmap_font font = {glyph, sizeof(glyph), 3, 1, 'A', 'A'};
    const enum text_alignment modes[] = {TEXT_ALIGN_LEFT, TEXT_ALIGN_CENTER, TEXT_ALIGN_RIGHT};
    const uint8_t expected[3][2] = {{0xFB,0xFF}, {0xFD,0xFF}, {0xFF,0x7F}};
    for (size_t mode = 0; mode < 3; ++mode) {
        uint8_t storage[] = {0xA5,0xFF,0xFF,0x5A};
        struct framebuffer fb = {storage + 1, 2, 16, 1, 2};
        const struct text_box box = {4, 0, 6, 1};
        struct text_page page;
        // Force a one-glyph line with LF so spare space depends on selected alignment.
        TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font, "A\nA", 3, 0, modes[mode], &page));
        TEST_ASSERT_EQUAL_size_t(2, page.consumed);
        TEST_ASSERT_EQUAL_UINT16(3, page.metrics.width);
        TEST_ASSERT_EQUAL_UINT16(1, page.metrics.height);
        TEST_ASSERT_EQUAL_UINT16(1, page.metrics.line_count);
        TEST_ASSERT_EQUAL_MEMORY(expected[mode], fb.pixels, 2);
        TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
        TEST_ASSERT_EQUAL_HEX8(0x5A, storage[3]);
    }
}

static void test_page_draw_empty_and_future_invalid_input(void) {

    uint8_t pixels[8];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 8, 8, 1};
    const struct text_box box = {0, 0, 8, 8};
    struct text_page page = {99, {99,99,99}};
    TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font_8x8, NULL, 0, 0, TEXT_ALIGN_CENTER, &page));
    TEST_ASSERT_EQUAL_size_t(0, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.line_count);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font_8x8, "\n\r", 2, 0, TEXT_ALIGN_CENTER, &page));
    TEST_ASSERT_EQUAL_size_t(1, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(8, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(1, page.metrics.line_count);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    expect_page_draw_error(-ENOENT, &fb, &box, &font_8x8, "\r", 1, TEXT_ALIGN_CENTER, pixels, sizeof(pixels));
}

static void test_page_draw_multiline_page_preserves_gaps_and_unused_area(void) {

    uint8_t pixels[48];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 24, 2};
    const struct text_box box = {0, 0, 16, 20};
    struct text_page page;
    const uint8_t f[] = {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0};
    TEST_ASSERT_EQUAL_INT(0, text_draw_page(&fb, &box, &font_8x8, "F\nF\nF", 5, 4, TEXT_ALIGN_LEFT, &page));
    TEST_ASSERT_EQUAL_size_t(4, page.consumed);
    TEST_ASSERT_EQUAL_UINT16(8, page.metrics.width);
    TEST_ASSERT_EQUAL_UINT16(20, page.metrics.height);
    TEST_ASSERT_EQUAL_UINT16(2, page.metrics.line_count);
    for (size_t row = 0; row < 24; ++row) {
        uint8_t expected = 0xA5;
        if (row < 8) {
            expected = f[row];
        } else if (row >= 12 && row < 20) {
            expected = f[row - 12];
        }
        TEST_ASSERT_EQUAL_HEX8(expected, pixels[row * 2]);
        TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[row * 2 + 1]);
    }
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_line_invalid_arguments_and_font_errors);
    RUN_TEST(test_line_empty_and_minimum_width);
    RUN_TEST(test_line_word_boundaries_and_long_words);
    RUN_TEST(test_line_spaces_and_explicit_newlines);
    RUN_TEST(test_line_bounded_input_and_lookahead);
    RUN_TEST(test_line_character_policy_and_narrow_font);
    RUN_TEST(test_line_iteration_and_progress);
    RUN_TEST(test_line_maximum_width_and_leading_space_span);
    RUN_TEST(test_wrapped_errors_clear_all_output_fields);
    RUN_TEST(test_wrapped_empty_spaces_and_newlines);
    RUN_TEST(test_wrapped_word_width_spacing_and_explicit_length);
    RUN_TEST(test_wrapped_height_boundary_and_large_gap);
    RUN_TEST(test_wrapped_maximum_line_count_and_width);
    RUN_TEST(test_draw_wrapped_validation_preserves_all_pixels);
    RUN_TEST(test_draw_wrapped_empty_and_blank_lines_leave_pixels_unchanged);
    RUN_TEST(test_draw_wrapped_odd_glyphs_all_alignments_and_gap_preservation);
    RUN_TEST(test_draw_wrapped_real_font_word_wrap_and_internal_space);
    RUN_TEST(test_draw_wrapped_maximum_y_and_no_final_gap);
    RUN_TEST(test_alignment_rejects_invalid_modes_without_writes);
    RUN_TEST(test_alignment_mixed_lines_odd_space_and_all_bit_offsets);
    RUN_TEST(test_alignment_exact_fit_at_maximum_x);
    RUN_TEST(test_page_invalid_inputs_and_empty_semantics);
    RUN_TEST(test_page_exact_fit_spacing_and_continuation);
    RUN_TEST(test_page_spaces_blank_lines_and_long_word_progress);
    RUN_TEST(test_page_validation_scope_and_late_errors);
    RUN_TEST(test_page_maximum_dimensions_and_line_count);
    RUN_TEST(test_page_draw_errors_preserve_pixels_and_clear_result);
    RUN_TEST(test_page_draw_real_font_continuation_and_opaque_replacement);
    RUN_TEST(test_page_draw_alignment_and_partial_last_byte);
    RUN_TEST(test_page_draw_empty_and_future_invalid_input);
    RUN_TEST(test_page_draw_multiline_page_preserves_gaps_and_unused_area);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
