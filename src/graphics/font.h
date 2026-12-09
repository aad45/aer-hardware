/*
Name: aad
Date: Sep2/26
Description: this header describes a framebuffer and announces the methods other files can call
File num 1
*/

#ifndef GLASS_FONT_H
#define GLASS_FONT_H

#include <stddef.h>
#include <stdint.h>

struct bitmap_font {
    const uint8_t *pixels; // consecutive glyph bitmaps
    size_t buffer_size; // available bytes in the font data
    uint8_t width; // pixel width of every glyph
    uint8_t height; // pixel height of every glyph
    uint8_t first_char; // first supported character code
    uint8_t last_char; // last supported character code, included
};

int font_get_glyph(const struct bitmap_font *font, uint8_t character, const uint8_t **glyph); // find a characters bitmap without copying

#endif