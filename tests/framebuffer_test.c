/*
Name: aad
Date: Sep11/26
Description: tests for framebuffer methods
*/

#include "framebuffer.h"
#include "unity.h"

#include <stdlib.h>
#include <errno.h>
#include <string.h>

void setUp(void) {

    // each test owns its descriptor and storage
}

void tearDown(void) {

    // no test-owned heap allocations need cleanup
}

static void test_framebuffer_required_bytes(void) {

    TEST_ASSERT_EQUAL_size_t(0U, framebuffer_required_bytes(0U, 0U)); // both dimensions empty
    TEST_ASSERT_EQUAL_size_t(0U, framebuffer_required_bytes(0U, 1U)); // zero width needs no storage
    TEST_ASSERT_EQUAL_size_t(0U, framebuffer_required_bytes(1U, 0U)); // zero height needs no storage

    TEST_ASSERT_EQUAL_size_t(1U, framebuffer_required_bytes(1U, 1U)); // one pixel still needs one byte
    TEST_ASSERT_EQUAL_size_t(1U, framebuffer_required_bytes(8U, 1U)); // eight pixels fit exactly
    TEST_ASSERT_EQUAL_size_t(2U, framebuffer_required_bytes(9U, 1U)); // ninth pixel needs another byte
    TEST_ASSERT_EQUAL_size_t(4U, framebuffer_required_bytes(9U, 2U)); // each row needs two bytes

    TEST_ASSERT_EQUAL_size_t(28000U, framebuffer_required_bytes(640U, 350U)); // our screen size
    TEST_ASSERT_EQUAL_size_t(536862720U, framebuffer_required_bytes(UINT16_MAX, UINT16_MAX)); // largest supported dimensions
}

static void assert_descriptor_equal(const struct framebuffer *expected, const struct framebuffer *actual) {

    TEST_ASSERT_EQUAL_PTR(expected->pixels, actual->pixels);
    TEST_ASSERT_EQUAL_size_t(expected->buffer_size, actual->buffer_size);
    TEST_ASSERT_EQUAL_UINT16(expected->width, actual->width);
    TEST_ASSERT_EQUAL_UINT16(expected->height, actual->height);
    TEST_ASSERT_EQUAL_UINT16(expected->stride, actual->stride);
}

static void test_init_rejects_null_pointers(void) {

    uint8_t pixels[4] = {0xA5, 0xA5, 0xA5, 0xA5};
    struct framebuffer fb = {pixels, sizeof(pixels), 8U, 4U, 1U};
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_init(NULL, pixels, sizeof(pixels), 9U, 2U));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_init(&fb, NULL, sizeof(pixels), 9U, 2U));
    assert_descriptor_equal(&before, &fb);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
}

static void test_init_rejects_zero_dimensions_without_mutation(void) {

    uint8_t pixels[4] = {0xA5, 0xA5, 0xA5, 0xA5};
    const uint16_t dimensions[][2] = {{0U, 0U}, {0U, 1U}, {1U, 0U}};
    struct framebuffer fb = {pixels, sizeof(pixels), 8U, 4U, 1U};
    struct framebuffer before = fb;

    for (size_t i = 0U; i < sizeof(dimensions) / sizeof(dimensions[0]); ++i) {
        TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_init(&fb, pixels, sizeof(pixels), dimensions[i][0], dimensions[i][1]));
        assert_descriptor_equal(&before, &fb);
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    }
}

static void test_init_rejects_short_capacity_without_mutation(void) {

    uint8_t pixels[4] = {0xA5, 0xA5, 0xA5, 0xA5};
    struct framebuffer fb = {pixels, sizeof(pixels), 8U, 4U, 1U};
    struct framebuffer before = fb;

    for (size_t capacity = 0U; capacity < 4U; ++capacity) {
        TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_init(&fb, pixels, capacity, 9U, 2U));
        assert_descriptor_equal(&before, &fb);
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    }
}

static void test_init_accepts_exact_and_extra_capacity(void) {

    uint8_t pixels[6];
    memset(pixels, 0xA5, sizeof(pixels));

    for (size_t capacity = 4U; capacity <= sizeof(pixels); ++capacity) {
        struct framebuffer fb = {0};
        struct framebuffer expected = {pixels, capacity, 9U, 2U, 2U};
        TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels, capacity, 9U, 2U));
        assert_descriptor_equal(&expected, &fb);
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels)); // setup must not clear pixels
    }
}

static void test_init_handles_minimum_and_maximum_width(void) {

    uint8_t pixels[8192]; // maximum uint16 width needs 8192 bytes for one row
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {0};
    struct framebuffer minimum = {pixels, 1U, 1U, 1U, 1U};
    struct framebuffer maximum = {pixels, sizeof(pixels), UINT16_MAX, 1U, 8192U};

    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels, 1U, 1U, 1U));
    assert_descriptor_equal(&minimum, &fb);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels, sizeof(pixels), UINT16_MAX, 1U));
    assert_descriptor_equal(&maximum, &fb);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
}

static void test_init_rebinds_to_new_caller_storage(void) {

    uint8_t old_pixels[1] = {0xA5};
    uint8_t new_pixels[4] = {0x5A, 0x5A, 0x5A, 0x5A};
    struct framebuffer fb = {old_pixels, sizeof(old_pixels), 1U, 1U, 1U};
    struct framebuffer expected = {new_pixels, sizeof(new_pixels), 9U, 2U, 2U};

    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, new_pixels, sizeof(new_pixels), 9U, 2U));
    assert_descriptor_equal(&expected, &fb);
    TEST_ASSERT_EQUAL_HEX8(0xA5, old_pixels[0]);
    TEST_ASSERT_EACH_EQUAL_HEX8(0x5A, new_pixels, sizeof(new_pixels));
}

static void test_clear_rejects_null_pointers(void) {

    struct framebuffer fb = {NULL, 4U, 9U, 2U, 2U};
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_clear(NULL));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_clear(&fb));
    assert_descriptor_equal(&before, &fb);
}

static void test_clear_rejects_short_capacity_without_writing(void) {

    uint8_t pixels[6];
    memset(pixels, 0xA5, sizeof(pixels));

    for (size_t capacity = 0U; capacity < 4U; ++capacity) {
        struct framebuffer fb = {pixels + 1, capacity, 9U, 2U, 2U};
        struct framebuffer before = fb;
        TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_clear(&fb));
        assert_descriptor_equal(&before, &fb);
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
    }
}

static void test_clear_clears_row_padding_and_preserves_guards(void) {

    uint8_t pixels[6];
    memset(pixels, 0xFF, sizeof(pixels));
    struct framebuffer fb = {pixels + 1, 4U, 9U, 2U, 2U};
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb));
    TEST_ASSERT_EQUAL_HEX8(0xFF, pixels[0]);
    TEST_ASSERT_EACH_EQUAL_HEX8(0U, pixels + 1, 4U); // includes unused bits in each row
    TEST_ASSERT_EQUAL_HEX8(0xFF, pixels[5]);
    assert_descriptor_equal(&before, &fb);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb)); // repeated clear remains safe
    TEST_ASSERT_EACH_EQUAL_HEX8(0U, pixels + 1, 4U);
    TEST_ASSERT_EQUAL_HEX8(0xFF, pixels[0]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, pixels[5]);
}

static void test_clear_preserves_extra_screen_capacity(void) {

    uint8_t pixels[32002];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {pixels + 1, 32000U, 640U, 350U, 80U};
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb));
    TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
    TEST_ASSERT_EACH_EQUAL_HEX8(0U, pixels + 1, 28000U);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels + 28001, 4001U); // extra capacity and final guard
    assert_descriptor_equal(&before, &fb);
}

static void test_clear_handles_single_pixel(void) {

    uint8_t pixels[3] = {0xA5, 0xFF, 0x5A};
    struct framebuffer fb = {pixels + 1, 1U, 1U, 1U, 1U};
    const uint8_t expected[3] = {0xA5, 0U, 0x5A};

    TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, pixels, sizeof(pixels));
}

static void test_pixel_rejects_null_pointers(void) {

    struct framebuffer fb = {NULL, 4U, 9U, 2U, 2U};
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_set_pixel(NULL, 0U, 0U, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_set_pixel(&fb, 0U, 0U, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_set_pixel(&fb, 0U, 0U, false));
    assert_descriptor_equal(&before, &fb);
}

static void test_pixel_rejects_outside_coordinates_without_writing(void) {

    uint8_t pixels[6];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 4U, 9U, 2U));
    struct framebuffer before = fb;
    const uint16_t positions[][2] = {{9U, 0U}, {0U, 2U}, {9U, 2U}, {UINT16_MAX, 0U}, {0U, UINT16_MAX}};

    for (size_t i = 0U; i < sizeof(positions) / sizeof(positions[0]); ++i) {
        TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_set_pixel(&fb, positions[i][0], positions[i][1], true));
        TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_set_pixel(&fb, positions[i][0], positions[i][1], false));
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
        assert_descriptor_equal(&before, &fb);
    }
}

static void test_pixel_rejects_short_full_frame_capacity(void) {

    uint8_t pixels[6];
    memset(pixels, 0xA5, sizeof(pixels));
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 4U, 9U, 2U));

    for (size_t capacity = 0U; capacity < 4U; ++capacity) {
        fb.buffer_size = capacity; // simulate insufficient declared storage
        struct framebuffer before = fb;
        TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_set_pixel(&fb, 0U, 0U, true));
        TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_set_pixel(&fb, 8U, 1U, false));
        TEST_ASSERT_EACH_EQUAL_HEX8(0xA5, pixels, sizeof(pixels));
        assert_descriptor_equal(&before, &fb);
    }
}

static void test_pixel_sets_each_bit_msb_first_and_is_repeatable(void) {

    const uint8_t expected[] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};
    uint8_t pixels[3] = {0xA5, 0U, 0x5A};
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 1U, 8U, 1U));

    for (uint16_t x = 0U; x < 8U; ++x) {
        pixels[1] = 0U;
        TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, x, 0U, true));
        TEST_ASSERT_EQUAL_HEX8(expected[x], pixels[1]);
        TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, x, 0U, true));
        TEST_ASSERT_EQUAL_HEX8(expected[x], pixels[1]); // setting again must not toggle it
        TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
        TEST_ASSERT_EQUAL_HEX8(0x5A, pixels[2]);
    }
}

static void test_pixel_clears_each_bit_and_preserves_neighbors(void) {

    const uint8_t expected[] = {0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE};
    uint8_t pixels[3] = {0xA5, 0xFF, 0x5A};
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 1U, 8U, 1U));

    for (uint16_t x = 0U; x < 8U; ++x) {
        pixels[1] = 0xFF;
        TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, x, 0U, false));
        TEST_ASSERT_EQUAL_HEX8(expected[x], pixels[1]);
        TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, x, 0U, false));
        TEST_ASSERT_EQUAL_HEX8(expected[x], pixels[1]);
        TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
        TEST_ASSERT_EQUAL_HEX8(0x5A, pixels[2]);
    }
}

static void test_pixel_preserves_odd_row_padding_extra_capacity_and_metadata(void) {

    uint8_t pixels[] = {0xA5, 0x12, 0x34, 0x56, 0x7F, 0x9A, 0x5A};
    const uint8_t expected_on[] = {0xA5, 0x12, 0x34, 0x56, 0xFF, 0x9A, 0x5A};
    const uint8_t expected_off[] = {0xA5, 0x12, 0x34, 0x56, 0x7F, 0x9A, 0x5A};
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 5U, 9U, 2U));
    struct framebuffer before = fb;

    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 8U, 1U, true));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_on, pixels, sizeof(pixels));
    assert_descriptor_equal(&before, &fb);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 8U, 1U, false));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_off, pixels, sizeof(pixels));
    assert_descriptor_equal(&before, &fb);
}

static void test_pixel_sets_screen_corners_without_touching_other_bytes(void) {

    uint8_t pixels[28002] = {0};
    pixels[0] = 0xA5;
    pixels[28001] = 0x5A;
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 28000U, 640U, 350U));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 0U, 0U, true));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 639U, 0U, true));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 0U, 349U, true));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 639U, 349U, true));

    for (size_t i = 1U; i <= 28000U; ++i) {
        uint8_t expected = 0U;
        if (i == 1U || i == 27921U) {
            expected = 0x80;
        } else if (i == 80U || i == 28000U) {
            expected = 0x01;
        }
        TEST_ASSERT_EQUAL_HEX8(expected, pixels[i]);
    }

    TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, pixels[28001]);
}

static void test_pixel_handles_maximum_width_and_preserves_last_padding_bit(void) {

    uint8_t pixels[8194] = {0};
    pixels[0] = 0xA5;
    pixels[8193] = 0x5A;
    struct framebuffer fb = {0};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, pixels + 1, 8192U, UINT16_MAX, 1U));

    TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, 65534U, 0U, true));
    TEST_ASSERT_EQUAL_HEX8(0x02, pixels[8192]); // final valid pixel; bit zero is padding
    TEST_ASSERT_EACH_EQUAL_HEX8(0U, pixels + 1, 8191U);
    TEST_ASSERT_EQUAL_HEX8(0xA5, pixels[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, pixels[8193]);
}

static void test_hline_rejects_invalid_calls_without_writes(void) {

    uint8_t pixels[8];
    uint8_t before[8];
    memset(pixels, 0xA5, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 17, 2, 3};
    struct framebuffer missing = fb;
    missing.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_hline(NULL, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_hline(&missing, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_hline(&fb, 0, 0, 0, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_hline(&fb, 17, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_hline(&fb, 0, 2, 1, false));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_hline(&fb, 16, 1, 2, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_hline(&fb, 1, 0, UINT16_MAX, true));
    fb.buffer_size = 5;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_draw_hline(&fb, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_MEMORY(before, pixels, sizeof(pixels));
}

static void test_hline_all_small_spans_preserve_neighbors_padding_and_metadata(void) {

    const uint8_t weights[] = {128, 64, 32, 16, 8, 4, 2, 1};
    for (uint16_t x = 0; x < 17; ++x) {
        for (uint16_t length = 1; length <= 17 - x; ++length) {
            for (unsigned int on = 0; on < 2; ++on) {
                uint8_t storage[16]; // guards, three padded rows and extra capacity
                uint8_t expected[16];
                memset(storage, 0xA5, sizeof(storage));
                memcpy(expected, storage, sizeof(storage));
                struct framebuffer fb = {storage + 1, 14, 17, 3, 4};
                for (size_t column = x; column < (size_t)x + length; ++column) {
                    size_t index = 5U + column / 8U; // second row, including leading guard
                    uint8_t bit = weights[column % 8U];
                    // Independent arithmetic oracle: replace one binary digit.
                    if ((expected[index] / bit) % 2U != on) {
                        expected[index] = on ? (uint8_t)(expected[index] + bit) : (uint8_t)(expected[index] - bit);
                    }
                }
                TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_hline(&fb, x, 1, length, on != 0));
                TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
                TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_hline(&fb, x, 1, length, on != 0));
                TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage)); // idempotent
                TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
                TEST_ASSERT_EQUAL_size_t(14, fb.buffer_size);
                TEST_ASSERT_EQUAL_UINT16(17, fb.width);
                TEST_ASSERT_EQUAL_UINT16(3, fb.height);
                TEST_ASSERT_EQUAL_UINT16(4, fb.stride);
            }
        }
    }
}

static void test_hline_draws_full_bottom_screen_row(void) {

    uint8_t storage[28002] = {0};
    storage[0] = 0xA5;
    storage[28001] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 28000, 640, 350));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_hline(&fb, 0, 349, 640, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, storage + 1, 27920);
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, storage + 27921, 80);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[28001]);
}

static void test_hline_maximum_width_preserves_final_padding_bit(void) {

    uint8_t storage[8194] = {0};
    storage[0] = 0xA5;
    storage[8193] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 8192, UINT16_MAX, 1));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_hline(&fb, 0, 0, UINT16_MAX, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, storage + 1, 8191);
    TEST_ASSERT_EQUAL_HEX8(0xFE, storage[8192]);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_hline(&fb, 65534, 0, 1, false));
    TEST_ASSERT_EQUAL_HEX8(0xFC, storage[8192]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[8193]);
}

static void test_vline_rejects_invalid_calls_without_writes(void) {

    uint8_t pixels[8];
    uint8_t before[8];
    memset(pixels, 0xA5, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 9, 3, 2};
    struct framebuffer missing = fb;
    missing.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_vline(NULL, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_vline(&missing, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_vline(&fb, 0, 0, 0, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_vline(&fb, 9, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_vline(&fb, 0, 3, 1, false));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_vline(&fb, 8, 2, 2, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_vline(&fb, 0, 1, UINT16_MAX, true));
    fb.buffer_size = 5;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_draw_vline(&fb, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_MEMORY(before, pixels, sizeof(pixels));
}

static void test_rect_rejects_invalid_calls_without_writes(void) {

    uint8_t pixels[8];
    uint8_t before[8];
    memset(pixels, 0xA5, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 9, 3, 2};
    struct framebuffer missing = fb;
    missing.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_rect(NULL, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_rect(&missing, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_rect(&fb, 0, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_rect(&fb, 0, 0, 1, 0, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 9, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 0, 3, 1, 1, false));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 8, 0, 2, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 0, 2, 1, 2, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 1, 0, UINT16_MAX, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_rect(&fb, 0, 1, 1, UINT16_MAX, true));
    fb.buffer_size = 5;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_draw_rect(&fb, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_MEMORY(before, pixels, sizeof(pixels));
}

static void check_small_shape(uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool on, unsigned int shape) {

    uint8_t storage[20]; // guard, five padded rows, extra capacity and guard
    uint8_t expected[20];
    const uint8_t weights[] = {128, 64, 32, 16, 8, 4, 2, 1};
    memset(storage, 0xA5, sizeof(storage));
    memcpy(expected, storage, sizeof(storage));
    struct framebuffer fb = {storage + 1, 18, 9, 5, 3};
    // Independent geometric oracle; never call production drawing helpers here.
    for (size_t py = 0; py < 5; ++py) {
        for (size_t px = 0; px < 9; ++px) {
            bool inside = px >= x && px < (size_t)x + width && py >= y && py < (size_t)y + height;
            bool edge = px == x || px + 1U == (size_t)x + width || py == y || py + 1U == (size_t)y + height;
            if (inside && (shape == 2U || edge)) {
                size_t index = 1U + py * 3U + px / 8U;
                uint8_t bit = weights[px % 8U];
                if (((expected[index] / bit) % 2U != 0U) != on) {
                    expected[index] = on ? (uint8_t)(expected[index] + bit) : (uint8_t)(expected[index] - bit);
                }
            }
        }
    }
    for (unsigned int repeat = 0; repeat < 2; ++repeat) {
        int result = shape == 2U ? framebuffer_fill_rect(&fb, x, y, width, height, on) : shape == 1U ? framebuffer_draw_rect(&fb, x, y, width, height, on) : framebuffer_draw_vline(&fb, x, y, height, on);
        TEST_ASSERT_EQUAL_INT(0, result);
        TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
        TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
        TEST_ASSERT_EQUAL_size_t(18, fb.buffer_size);
        TEST_ASSERT_EQUAL_UINT16(9, fb.width);
        TEST_ASSERT_EQUAL_UINT16(5, fb.height);
        TEST_ASSERT_EQUAL_UINT16(3, fb.stride);
    }
}

static void test_vline_all_small_spans_preserve_neighbors_and_padding(void) {

    for (uint16_t x = 0; x < 9; ++x) {
        for (uint16_t y = 0; y < 5; ++y) {
            for (uint16_t height = 1; height <= 5 - y; ++height) {
                check_small_shape(x, y, 1, height, false, 0U);
                check_small_shape(x, y, 1, height, true, 0U);
            }
        }
    }
}

static void test_rect_all_small_shapes_preserve_interior_neighbors_and_padding(void) {

    for (uint16_t x = 0; x < 9; ++x) {
        for (uint16_t y = 0; y < 5; ++y) {
            for (uint16_t width = 1; width <= 9 - x; ++width) {
                for (uint16_t height = 1; height <= 5 - y; ++height) {
                    check_small_shape(x, y, width, height, false, 1U);
                    check_small_shape(x, y, width, height, true, 1U);
                }
            }
        }
    }
}

static void test_vline_and_rect_support_maximum_height(void) {

    static uint8_t storage[65537]; // test-only storage, avoids a large automatic array
    memset(storage, 0, sizeof(storage));
    storage[0] = 0xA5;
    storage[65536] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 65535, 1, UINT16_MAX));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_vline(&fb, 0, 0, UINT16_MAX, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0x80, storage + 1, 65535);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 0, 0, 1, UINT16_MAX, false));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, storage + 1, 65535);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 0, 65534, 1, 1, true));
    TEST_ASSERT_EQUAL_HEX8(0x80, storage[65535]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[65536]);
}

static void test_rect_supports_maximum_width_and_preserves_padding(void) {

    uint8_t storage[8194] = {0};
    storage[0] = 0xA5;
    storage[8193] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 8192, UINT16_MAX, 1));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 0, 0, UINT16_MAX, 1, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, storage + 1, 8191);
    TEST_ASSERT_EQUAL_HEX8(0xFE, storage[8192]);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 65534, 0, 1, 1, false));
    TEST_ASSERT_EQUAL_HEX8(0xFC, storage[8192]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[8193]);
}

static void test_rect_draws_and_erases_full_screen_border(void) {

    uint8_t storage[28002] = {0};
    storage[0] = 0xA5;
    storage[28001] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 28000, 640, 350));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 0, 0, 640, 350, true));
    for (size_t row = 0; row < 350; ++row) {
        for (size_t byte = 0; byte < 80; ++byte) {
            uint8_t expected = row == 0 || row == 349 ? 0xFF : byte == 0 ? 0x80 : byte == 79 ? 0x01 : 0;
            TEST_ASSERT_EQUAL_HEX8(expected, storage[1U + row * 80U + byte]);
        }
    }
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_rect(&fb, 0, 0, 640, 350, false));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, storage + 1, 28000);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[28001]);
}

static void test_fill_rejects_invalid_calls_without_writes(void) {

    uint8_t pixels[8];
    uint8_t before[8];
    memset(pixels, 0xA5, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 9, 3, 2};
    struct framebuffer missing = fb;
    missing.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_fill_rect(NULL, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_fill_rect(&missing, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_fill_rect(&fb, 0, 0, 0, 1, true));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_fill_rect(&fb, 0, 0, 1, 0, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 9, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 0, 3, 1, 1, false));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 8, 0, 2, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 0, 2, 1, 2, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 1, 0, UINT16_MAX, 1, true));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_fill_rect(&fb, 0, 1, 1, UINT16_MAX, true));
    fb.buffer_size = 5;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_fill_rect(&fb, 0, 0, 1, 1, true));
    TEST_ASSERT_EQUAL_MEMORY(before, pixels, sizeof(pixels));
}

static void test_fill_all_small_shapes_preserve_outside_pixels_and_padding(void) {

    for (uint16_t x = 0; x < 9; ++x) {
        for (uint16_t y = 0; y < 5; ++y) {
            for (uint16_t width = 1; width <= 9 - x; ++width) {
                for (uint16_t height = 1; height <= 5 - y; ++height) {
                    check_small_shape(x, y, width, height, false, 2U);
                    check_small_shape(x, y, width, height, true, 2U);
                }
            }
        }
    }
}

static void test_fill_handles_maximum_dimensions_and_padding(void) {

    static uint8_t storage[65537]; // host-only, reused between dimension cases
    memset(storage, 0, sizeof(storage));
    storage[0] = 0xA5;
    storage[65536] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 65535, 1, UINT16_MAX));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 0, 0, 1, UINT16_MAX, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0x80, storage + 1, 65535);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 0, 65534, 1, 1, false));
    TEST_ASSERT_EQUAL_HEX8(0, storage[65535]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[65536]);

    memset(storage, 0, sizeof(storage));
    storage[0] = 0xA5;
    storage[8193] = 0x5A;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 8192, UINT16_MAX, 1));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 0, 0, UINT16_MAX, 1, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, storage + 1, 8191);
    TEST_ASSERT_EQUAL_HEX8(0xFE, storage[8192]);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 65534, 0, 1, 1, false));
    TEST_ASSERT_EQUAL_HEX8(0xFC, storage[8192]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[8193]);
}

static void test_fill_draws_and_erases_entire_screen(void) {

    uint8_t storage[28002] = {0};
    storage[0] = 0xA5;
    storage[28001] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, storage + 1, 28000, 640, 350));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 0, 0, 640, 350, true));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, storage + 1, 28000);
    TEST_ASSERT_EQUAL_INT(0, framebuffer_fill_rect(&fb, 0, 0, 640, 350, false));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, storage + 1, 28000);
    TEST_ASSERT_EQUAL_HEX8(0xA5, storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, storage[28001]);
}

static void test_bitmap_rejects_invalid_inputs_without_writes(void) {

    const uint8_t source[4] = {0xA5, 0xFF, 0x5A, 0x80};
    uint8_t pixels[8];
    uint8_t before[8];
    memset(pixels, 0xA5, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    struct framebuffer fb = {pixels, sizeof(pixels), 9, 3, 2};
    struct framebuffer missing = fb;
    missing.pixels = NULL;
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_bitmap(NULL, 0, 0, source, 4, 9, 2));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_bitmap(&missing, 0, 0, source, 4, 9, 2));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_bitmap(&fb, 0, 0, NULL, 4, 9, 2));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_bitmap(&fb, 0, 0, source, 4, 0, 2));
    TEST_ASSERT_EQUAL_INT(-EINVAL, framebuffer_draw_bitmap(&fb, 0, 0, source, 4, 9, 0));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 9, 0, source, 4, 1, 1));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 0, 3, source, 4, 1, 1));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 8, 0, source, 4, 2, 1));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 0, 2, source, 4, 1, 2));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 1, 0, source, 4, UINT16_MAX, 1));
    TEST_ASSERT_EQUAL_INT(-ERANGE, framebuffer_draw_bitmap(&fb, 0, 1, source, 4, 1, UINT16_MAX));
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_draw_bitmap(&fb, 0, 0, source, 3, 9, 2));
    fb.buffer_size = 5;
    TEST_ASSERT_EQUAL_INT(-ENOSPC, framebuffer_draw_bitmap(&fb, 0, 0, source, 4, 1, 1));
    TEST_ASSERT_EQUAL_MEMORY(before, pixels, sizeof(pixels));
}

static void test_bitmap_known_unaligned_copy_sets_and_clears(void) {

    const uint8_t source[] = {0xB2}; // 10110010, copied to screen pixels 3 through 10
    uint8_t pixels[] = {0xFF, 0xFF};
    struct framebuffer fb = {pixels, sizeof(pixels), 16, 1, 2};
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_bitmap(&fb, 3, 0, source, sizeof(source), 8, 1));
    const uint8_t expected[] = {0xF6, 0x5F}; // 111 + 10110010 + 11111
    TEST_ASSERT_EQUAL_MEMORY(expected, pixels, sizeof(pixels));
}

static void test_bitmap_alignments_preserve_source_padding_and_outside_pixels(void) {

    const uint8_t weights[] = {128, 64, 32, 16, 8, 4, 2, 1};
    for (uint16_t x = 0; x < 8; ++x) {
        for (uint16_t width = 1; width <= 17; ++width) {
            uint8_t source[11];
            uint8_t source_before[11];
            uint8_t storage[23]; // one guard, four padded rows, spare capacity and guard
            uint8_t expected[23];
            for (size_t i = 0; i < sizeof(source); ++i) {
                source[i] = (uint8_t)(i * 37U + 0xB2U);
            }
            memcpy(source_before, source, sizeof(source));
            memset(storage, 0xA5, sizeof(storage));
            memcpy(expected, storage, sizeof(storage));
            size_t stride = ((size_t)width + 7U) / 8U;
            struct framebuffer fb = {storage + 1, 21, 25, 4, 5};
            for (size_t row = 0; row < 3; ++row) {
                for (size_t column = 0; column < width; ++column) {
                    bool on = (source[1U + row * stride + column / 8U] / weights[column % 8U]) % 2U != 0U;
                    size_t px = x + column;
                    size_t index = 1U + (row + 1U) * 5U + px / 8U;
                    uint8_t bit = weights[px % 8U];
                    if (((expected[index] / bit) % 2U != 0U) != on) {
                        expected[index] = on ? (uint8_t)(expected[index] + bit) : (uint8_t)(expected[index] - bit);
                    }
                }
            }
            for (unsigned int repeat = 0; repeat < 2; ++repeat) {
                TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_bitmap(&fb, x, 1, source + 1, stride * 3U, width, 3));
                TEST_ASSERT_EQUAL_MEMORY(expected, storage, sizeof(storage));
                TEST_ASSERT_EQUAL_MEMORY(source_before, source, sizeof(source));
                TEST_ASSERT_EQUAL_PTR(storage + 1, fb.pixels);
                TEST_ASSERT_EQUAL_size_t(21, fb.buffer_size);
                TEST_ASSERT_EQUAL_UINT16(25, fb.width);
                TEST_ASSERT_EQUAL_UINT16(4, fb.height);
                TEST_ASSERT_EQUAL_UINT16(5, fb.stride);
            }
        }
    }
}

static void test_bitmap_maximum_dimensions_and_opaque_rewrite(void) {

    static uint8_t source[65535];
    static uint8_t destination[65537];
    memset(source, 0xFF, sizeof(source));
    memset(destination, 0, sizeof(destination));
    destination[0] = 0xA5;
    destination[65536] = 0x5A;
    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, destination + 1, 65535, 1, UINT16_MAX));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_bitmap(&fb, 0, 0, source, sizeof(source), 1, UINT16_MAX));
    TEST_ASSERT_EACH_EQUAL_HEX8(0x80, destination + 1, 65535);
    memset(source, 0, sizeof(source));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_bitmap(&fb, 0, 0, source, sizeof(source), 1, UINT16_MAX));
    TEST_ASSERT_EACH_EQUAL_HEX8(0, destination + 1, 65535);
    TEST_ASSERT_EQUAL_HEX8(0xA5, destination[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, destination[65536]);

    memset(source, 0xFF, sizeof(source));
    destination[8193] = 0x5A;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, destination + 1, 8192, UINT16_MAX, 1));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_draw_bitmap(&fb, 0, 0, source, 8192, UINT16_MAX, 1));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, destination + 1, 8191);
    TEST_ASSERT_EQUAL_HEX8(0xFE, destination[8192]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, destination[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, destination[8193]);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_framebuffer_required_bytes);
    RUN_TEST(test_init_rejects_null_pointers);
    RUN_TEST(test_init_rejects_zero_dimensions_without_mutation);
    RUN_TEST(test_init_rejects_short_capacity_without_mutation);
    RUN_TEST(test_init_accepts_exact_and_extra_capacity);
    RUN_TEST(test_init_handles_minimum_and_maximum_width);
    RUN_TEST(test_init_rebinds_to_new_caller_storage);
    RUN_TEST(test_clear_rejects_null_pointers);
    RUN_TEST(test_clear_rejects_short_capacity_without_writing);
    RUN_TEST(test_clear_clears_row_padding_and_preserves_guards);
    RUN_TEST(test_clear_preserves_extra_screen_capacity);
    RUN_TEST(test_clear_handles_single_pixel);
    RUN_TEST(test_pixel_rejects_null_pointers);
    RUN_TEST(test_pixel_rejects_outside_coordinates_without_writing);
    RUN_TEST(test_pixel_rejects_short_full_frame_capacity);
    RUN_TEST(test_pixel_sets_each_bit_msb_first_and_is_repeatable);
    RUN_TEST(test_pixel_clears_each_bit_and_preserves_neighbors);
    RUN_TEST(test_pixel_preserves_odd_row_padding_extra_capacity_and_metadata);
    RUN_TEST(test_pixel_sets_screen_corners_without_touching_other_bytes);
    RUN_TEST(test_pixel_handles_maximum_width_and_preserves_last_padding_bit);

    RUN_TEST(test_hline_rejects_invalid_calls_without_writes);
    RUN_TEST(test_hline_all_small_spans_preserve_neighbors_padding_and_metadata);
    RUN_TEST(test_hline_draws_full_bottom_screen_row);
    RUN_TEST(test_hline_maximum_width_preserves_final_padding_bit);

    RUN_TEST(test_vline_rejects_invalid_calls_without_writes);
    RUN_TEST(test_rect_rejects_invalid_calls_without_writes);
    RUN_TEST(test_vline_all_small_spans_preserve_neighbors_and_padding);
    RUN_TEST(test_rect_all_small_shapes_preserve_interior_neighbors_and_padding);
    RUN_TEST(test_vline_and_rect_support_maximum_height);
    RUN_TEST(test_rect_supports_maximum_width_and_preserves_padding);
    RUN_TEST(test_rect_draws_and_erases_full_screen_border);

    RUN_TEST(test_fill_rejects_invalid_calls_without_writes);
    RUN_TEST(test_fill_all_small_shapes_preserve_outside_pixels_and_padding);
    RUN_TEST(test_fill_handles_maximum_dimensions_and_padding);
    RUN_TEST(test_fill_draws_and_erases_entire_screen);

    RUN_TEST(test_bitmap_rejects_invalid_inputs_without_writes);
    RUN_TEST(test_bitmap_known_unaligned_copy_sets_and_clears);
    RUN_TEST(test_bitmap_alignments_preserve_source_padding_and_outside_pixels);
    RUN_TEST(test_bitmap_maximum_dimensions_and_opaque_rewrite);

    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
