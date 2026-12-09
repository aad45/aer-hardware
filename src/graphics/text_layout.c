#include "text_layout.h"
#include "font.h"
#include <errno.h>
#include "framebuffer.h"
#include "text.h"

int text_next_line(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, struct text_line *line) {

    if (line == NULL) {
        return -EINVAL; // caller must provide somewhere to store the line
    }

    *line = (struct text_line){0}; // keep the result empty on failure

    if (font == NULL || (text == NULL && length != 0U)) {
        return -EINVAL; // nonempty input needs readable storage
    }

    const uint8_t *glyph = NULL;
    int result = font_get_glyph(font, font->first_char, &glyph); // validate the font

    if (result != 0) {
        return result;
    }

    if (length == 0U) {
        return 0; // no input to consume
    }

    size_t capacity = (size_t) max_width / font->width; // complete character cells that fit

    if (capacity == 0U) {
        return -ERANGE; // even one character cannot fit
    }

    size_t start = 0U;

    while (start < length && text[start] == ' ') {
        start++; // skip leading spaces without copying text
    }

    if (start != 0U) {
        result = font_get_glyph(font, ' ', &glyph);

        if (result != 0) {
            return result; // skipped spaces must also be supported
        }
    }

    size_t visible = 0U; // visible length excluding trailing spaces
    size_t break_at = 0U; // input position after the most recent space
    size_t break_length = 0U; // visible length before that space
    size_t cursor = start;

    while (cursor < length) {

        uint8_t character = (uint8_t) text[cursor];

        if (character == '\n') {
            cursor++; // consume the explicit line break
            break;
        }

        if (character < 32U || character > 126U) {
            return -ENOENT; // other control characters and non-ASCII bytes are unsupported
        }

        result = font_get_glyph(font, character, &glyph);

        if (result != 0) {
            return result; // every examined printable character must exist
        }

        if (cursor - start == capacity) {

            if (character == ' ') {
                cursor++; // a separator immediately after a full line belongs to this break
            }
            else if (break_at != 0U) {
                cursor = break_at; // move the unfinished word to the next line
                visible = break_length;
            }

            break; // without a space, split the long word at the cell limit
        }

        if (character == ' ') {
            break_at = cursor + 1U; // remember a possible word boundary
            break_length = visible;
        }
        else {
            visible = cursor - start + 1U; // internal spaces remain part of the visible span
        }

        cursor++;
    }

    line->offset = start;
    line->length = visible;
    line->consumed = cursor; // includes skipped spaces and any consumed separator

    return 0;
}

int text_measure_wrapped(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t line_gap, struct text_wrapped_metrics *metrics) {

    if (metrics == NULL) {
        return -EINVAL;
    }

    *metrics = (struct text_wrapped_metrics){0}; // keep the output

    struct text_wrapped_metrics measured = {0};
    const char *cursor = text; // borrow the remaining input
    size_t remaining = length;

    do {

        struct text_line line = {0};
        int result = text_next_line(font, cursor, remaining, max_width, &line);

        if (result != 0U) {
            return result;
        }

        if (remaining == 0U) {
            break;
        }

        size_t added_height = font->height;

        if (measured.line_count != 0U) {
            added_height += line_gap; // add a gap before every line
        }

        if (added_height > (size_t) UINT16_MAX - measured.height) {
            return -ERANGE; // check before adding to height
        }

        size_t line_width = line.length * font->width; // bext_line already bounded

        if (line_width > measured.width) {
            measured.width = (uint16_t) line_width;
        }

        measured.height = (uint16_t)(measured.height + added_height);
        measured.line_count += 1; // each line adds at least one pixel of height

        cursor += line.consumed; // advance past this line and its consumed separators
        remaining -= line.consumed;

    } while (remaining != 0U); // keep going until remiaing chars is 0
   
    *metrics = measured;
    return 0;
}

int text_draw_wrapped(struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text, size_t length, uint16_t line_gap, enum text_alignment alignment) {

    if (fb == NULL || fb->pixels == NULL || box == NULL) {
        return -EINVAL;
    }

    if (alignment != TEXT_ALIGN_LEFT && alignment != TEXT_ALIGN_CENTER && alignment != TEXT_ALIGN_RIGHT) {
        return -EINVAL; // reject unsupported alignment before drawing
    }

    if (box->width == 0U || box->height == 0U) {
        return -EINVAL; // the box must have a drawable area
    }

    if (box->x >= fb->width || box->y >= fb->height) {
        return -ERANGE; // starting pixel outside the screen
    }

    if (box->width > fb->width - box->x || box->height > fb->height - box->y) {
        return -ERANGE; // the entire box must fit
    }

    struct text_wrapped_metrics metrics = {0};
    int result = text_measure_wrapped(font, text, length, box->width, line_gap, &metrics);

    if (result != 0) {
        return result; // validate the paragraph before changing pixels
    }

    if (metrics.height > box->height) {
        return -ERANGE;
    }

    size_t required_bytes = (size_t) fb->stride * fb->height;

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC;
    }

    const char *cursor = text;
    size_t remaining = length;
    size_t line_y = box->y;

    while (remaining != 0U) {

        struct text_line line = {0};
        result = text_next_line(font, cursor, remaining, box->width, &line);

        if (result != 0) {
            return result;
        }

        if (line.length != 0U) {

            size_t line_width = line.length * font->width;
            size_t spare = (size_t) box->width - line_width; // unused horizontal space
            size_t line_x = box->x;

            if (alignment == TEXT_ALIGN_CENTER) {
                line_x += spare / 2U; // split the unused space between both sides
            }
            else if (alignment == TEXT_ALIGN_RIGHT) {
                line_x += spare; // place all unused space before the line
            }

            result = text_draw_string(fb, (uint16_t) line_x, (uint16_t) line_y, font, cursor + line.offset, line.length);

            if (result != 0) {
                return result;
            }
        }

        cursor += line.consumed;
        remaining -= line.consumed;

        if (remaining != 0U) {
            line_y += (size_t) font->height + line_gap;
        }
    }

    return 0;
}

int text_measure_page(const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t max_height, uint16_t line_gap, struct text_page *page) { // measure the next complete page

    if (page == NULL) {
        return -EINVAL;
    }

    *page = (struct text_page){0}; // keep the result empty on failutre

    if (font == NULL || (text == NULL && length != 0U)) {
        return -EINVAL;
    }

    const uint8_t *glyph = NULL;
    int result = font_get_glyph(font, font->first_char, &glyph); // validate ig bro

    if (result != 0) {
        return result;
    }

    if (length == 0U) {
        return 0;
    }

    if (max_width < font->width || max_height < font->height) {
        return -ERANGE; // at least one character cell
    }

    struct text_page measured = {0};
    const char *cursor = text;
    size_t remaining = length;

     while (remaining != 0U) {

        size_t added_height = font->height;

        if (measured.metrics.line_count != 0U) {
            added_height += line_gap; // add a gap before every line except the first
        }

        if (added_height > (size_t) max_height - measured.metrics.height) {
            break; // page is full; leave the next line for another page
        }

        struct text_line line = {0};
        result = text_next_line(font, cursor, remaining, max_width, &line);

        if (result != 0) {
            return result; // reject invalid text examined while finding this line
        }

        size_t line_width = line.length * font->width;

        if (line_width > measured.metrics.width) {
            measured.metrics.width = (uint16_t) line_width;
        }

        measured.metrics.height = (uint16_t)(measured.metrics.height + added_height);
        measured.metrics.line_count++;
        measured.consumed += line.consumed; // include skipped spaces and consumed separators

        cursor += line.consumed;
        remaining -= line.consumed;
    }

    *page = measured; // publish the complete result only after success    
    return 0;
}

int text_draw_page(struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text, size_t length, uint16_t line_gap, enum text_alignment alignment, struct text_page *page) {

    if (page == NULL) {
        return -EINVAL; // called must provide somewhere to store result
    }

    *page = (struct text_page){0}; // keep the result empty on failure

    if (fb == NULL || fb->pixels == NULL || box == NULL) {
        return -EINVAL; // invalid destination or missing box
    }

    struct text_page measured = {0};
    int result = text_measure_page(font, text, length, box->width, box->height, line_gap, &measured);

    if (result != 0) {
        return result; // reject errors while selecting the page
    }

    result = text_draw_wrapped(fb, box, font, text, measured.consumed, line_gap, alignment);

    if (result != 0) {
        return result; // wrapped drawing validates the destination before writing
    }

    *page = measured; // publish the continuation position
    return 0;
}