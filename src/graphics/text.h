#ifndef GLASS_TEXT_H
#define GLASS_TEXT_H

#include <stdint.h>
#include <stddef.h>

struct framebuffer;
struct bitmap_font;

struct text_metrics {
    uint16_t width;
    uint16_t height;
};

int text_measure_string(const struct bitmap_font *font, const char *text, size_t length, struct text_metrics *metrics); // measure one line of text
int text_draw_char(struct framebuffer *fb, uint16_t x, uint16_t y, const struct bitmap_font *font, uint8_t character); // draw one character from a bitmap font
int text_draw_string(struct framebuffer *fb, uint16_t x, uint16_t y, const struct bitmap_font *font, const char *text, size_t length); // draw one line of text

#endif