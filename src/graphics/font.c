/*
Name: aad
Date: Sep2/26
Description: font
*/

#include "font.h"
#include <errno.h>

// const uint8_t *glyph = NULL;
// font_get_glyph(..., &glyph) will set glyph to the character's bytes

int font_get_glyph(const struct bitmap_font *font, uint8_t character, const uint8_t **glyph) {

    if (glyph == NULL) {
        return -EINVAL; // caller must provide somewhere to store the pointer
    }

    *glyph = NULL; // no valid bitmap returned on failure

    if (font == NULL || font->pixels == NULL || font->width == 0U || font->height == 0U) {
        return -EINVAL; // invalid font data or dimensions
    }

    if (font->first_char > font->last_char) {
        return -EINVAL; // character range is reversed
    }

    size_t stride = ((size_t) font->width + 7U) / 8U; // bytes per glyph row
    size_t glyph_size = stride * font->height; // bytes per glyph
    size_t glyph_count = (size_t) font->last_char - font->first_char + 1U;

    if (glyph_count > font->buffer_size / glyph_size) {
        return -ENOSPC; // storage must contain every declared glyph
    }

    if (character < font->first_char || character > font->last_char) {
        return -ENOENT; // requested character is not in this font
    }

    size_t index = (size_t) character - font->first_char;

    *glyph = font->pixels + index * glyph_size; // point to the requested bitmap

    return 0;
}