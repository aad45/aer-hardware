#include "text.h"
#include "framebuffer.h"
#include "font.h"
#include <errno.h>

int text_draw_char(struct framebuffer *fb, uint16_t x, uint16_t y, const struct bitmap_font *font, uint8_t character) {

    if (fb == NULL || fb->pixels == NULL) {
        return -EINVAL; // invalid destination framebuffer
    }

    const uint8_t *glyph = NULL; // borrowed pointer to the character's bitmap
    int result = font_get_glyph(font, character, &glyph);

    if (result != 0) {
        return result; // invalid font or unsupported character
    }

    size_t stride = ((size_t) font->width + 7U) / 8U; // bytes per glyph row
    size_t glyph_size = stride * font->height;

    return framebuffer_draw_bitmap(fb, x, y, glyph, glyph_size, font->width, font->height); // draw the glyph and return its result
}

int text_measure_string(const struct bitmap_font *font, const char *text, size_t length, struct text_metrics *metrics) {

    if (metrics == NULL) {
        return -EINVAL;
    }

    metrics->width = 0U;
    metrics->height = 0U;
    
    if (font == NULL || (text == NULL && length != 0U)) {
        return -EINVAL;
    }

    const uint8_t *glyph = NULL;
    int result = font_get_glyph(font, font->first_char, &glyph); // validate the font before using its dimension

    if (result != 0) {
        return result;
    }

    if (length == 0U) {
        return 0;
    }

    if (length > (size_t) UINT16_MAX / font->width) {
        return -ERANGE;
    }

    for (size_t index = 0U; index < length; index++) {
        
        uint8_t character = (uint8_t) text[index]; // interpret the character as an unsigned byte

        if (character < 32U || character > 126U) {
            return -ENOENT; // only printable ASCII is suported
        }

        result = font_get_glyph(font, character, &glyph);

        if (result != 0) {
            return result; // every character must exist
        }
    }

    metrics->width = (uint16_t)(length * font->width); // fixed width cells
    metrics->height = font->height;

    return 0;
}

int text_draw_string(struct framebuffer *fb, uint16_t x, uint16_t y, const struct bitmap_font *font, const char *text, size_t length) {

    if (fb == NULL || fb->pixels == NULL) {
        return -EINVAL; // invalid destination framebuffer
    }

    struct text_metrics metrics = {0};
    int result = text_measure_string(font, text, length, &metrics); // validate every character before drawing

    if (result != 0) {
        return result;
    }

    if (length == 0U) {
        return 0; // empty text needs no destination area
    }

    if (x >= fb->width || y >= fb->height) {
        return -ERANGE; // starting pixel outside the screen
    }

    if (metrics.width > fb->width - x || metrics.height > fb->height - y) {
        return -ERANGE; // the entire line must fit
    }

    size_t required_bytes = (size_t) fb->stride * fb->height;

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC; // check destination storage before drawing any character
    }

    for (size_t index = 0U; index < length; index++) {

        size_t character_x = (size_t) x + index * font->width; // advance by one font cell

        result = text_draw_char(fb, (uint16_t) character_x, y, font, (uint8_t) text[index]);

        if (result != 0) {
            return result; // propagate a drawing error
        }
    }

    return 0;
}