#ifndef GLASS_TEXT_PAGER_H
#define GLASS_TEXT_PAGER_H

#include <stddef.h>
#include <stdint.h>
#include "../graphics/text_layout.h"

struct text_pager {
    const struct bitmap_font *font; // borrowed font used for every page
    const char *text; // borrowed paragraph
    size_t length; // total input bytes
    uint16_t max_width; // available width for each page
    uint16_t max_height; // available height for each page
    uint16_t line_gap; // vertical pixels between lines
    size_t offset; // current page's starting position in the paragraph
    struct text_page page; // current page dimensions and consumed input
};

int text_pager_init(struct text_pager *pager, const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t max_height, uint16_t line_gap); // initialize the pager at the first page
int text_pager_next(struct text_pager *pager); // advance to the next page when one exists
int text_pager_back(struct text_pager *pager); // return to the previous page when one exists

#endif