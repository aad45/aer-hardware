#ifndef GLASS_TEXT_LAYOUT_H
#define GLASS_TEXT_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

struct bitmap_font;
struct framebuffer;

struct text_line {
    size_t offset; // first visible character relative to the supplied text
    size_t length; // number of visible characters in this line
    size_t consumed; // input bytes to advance before finding the next line
};

struct text_box {
    uint16_t x; // left edge
    uint16_t y; // top edge
    uint16_t width; // available horizontal pixels
    uint16_t height; // available vertixal pixels
};

enum text_alignment {
    TEXT_ALIGN_LEFT,
    TEXT_ALIGN_CENTER,
    TEXT_ALIGN_RIGHT
};

struct text_wrapped_metrics {
    uint16_t width; // width of widest line
    uint16_t height; // height
    uint16_t line_count; // line count wrpa
};

struct text_page {
    size_t consumed; // input bytes included in this page, including consumed separators
    struct text_wrapped_metrics metrics; // visible width, total height and line count
};

int text_next_line(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, struct text_line *line); // find the next line that fits
int text_measure_wrapped(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t line_gap, struct text_wrapped_metrics *metrics); //measure wrapped text
int text_draw_wrapped(struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text, size_t length, uint16_t line_gap, enum text_alignment alignment); // draw aligned text inside a bounded box
int text_measure_page(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t max_height, uint16_t line_gap, struct text_page *page); // measure the next complete page
int text_draw_page(struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text, size_t length, uint16_t line_gap, enum text_alignment alignment, struct text_page *page); // draw one page and return its consumed input

#endif