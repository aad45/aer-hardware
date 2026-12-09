#include "text_pager.h"
#include <errno.h>

/*
Measures what fits on the first page.
Stores references to the text and font, plus the box dimensions and spacing.
Sets offset = 0, meaning “start at the beginning.”
Saves the first page’s dimensions and consumed byte count.
*/

int text_pager_init(struct text_pager *pager, const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t max_height, uint16_t line_gap) { // pagination

    if (pager == NULL) {
        return -EINVAL; // caller must provide a pager
    }

    struct text_page page = {0};
    int result = text_measure_page(font, text, length, max_width, max_height, line_gap, &page);

    if (result != 0) {
        return result;
    }

    *pager = (struct text_pager){
        .font = font, // borrow the font
        .text = text, // borrow the paragraph
        .length = length,
        .max_width = max_width,
        .max_height = max_height,
        .line_gap = line_gap,
        .offset = 0U, // start at the beginning of the paragraph
        .page = page // keep the measured first page
    };


    return 0;
}

int text_pager_next(struct text_pager *pager) {

    if (pager == NULL) {
        return -EINVAL; // missing pager
    }

    if (pager->offset > pager->length) {
        return -EINVAL; // current position must stay within the paragraph
    }

    size_t remaining = pager->length - pager->offset;

    if (pager->page.consumed > remaining) {
        return -EINVAL; // current page cannot consume more than the remaining input
    }

    if (pager->page.consumed == remaining) {
        return 0; // empty input or already on the final page
    }

    if (pager->page.consumed == 0U) {
        return -EINVAL; // a nonempty page must make progress
    }

    size_t next_offset = pager->offset + pager->page.consumed;
    struct text_page next_page = {0};

    int result = text_measure_page(pager->font, pager->text + next_offset, pager->length - next_offset, pager->max_width, pager->max_height, pager->line_gap, &next_page);

    if (result != 0) {
        return result; // keep the current page when the next page is invalid
    }

    pager->offset = next_offset;
    pager->page = next_page; // commit the new position and its measured page together

    return 0;
}

/*
| Argument | Meaning |
|---|---|
| `pager->font` | Use the pager’s font |
| `pager->text + scan_offset` | Start reading at this byte in the paragraph |
| `pager->length - scan_offset` | Number of bytes available from that position |
| `pager->max_width` | Page width |
| `pager->max_height` | Page height |
| `pager->line_gap` | Space between lines |
| `&previous_page` | Where the function writes its result |

For example, with 100 bytes of text and scan_offset = 20:
Skip the first 20 bytes → measure using the remaining 80 bytes.
*/
int text_pager_back(struct text_pager *pager) {

    if (pager == NULL) {
        return -EINVAL; // missing paper
    }

    if (pager->offset == 0U) {
        return 0;
    }

    if (pager->offset >= pager->length) {
        return -EINVAL;
    }

    size_t scan_offset = 0U;

    while (scan_offset < pager->offset) {

        struct text_page previous_page = {0};

        /*
        Page starts:  0 → 20 → 45 → 70
        Current:                    70

        Scan until a page ends at 70.
        That page starts at 45, so move back to 45.     
        */

        int result = text_measure_page(pager->font, pager->text + scan_offset, pager->length - scan_offset, pager->max_width, pager->max_height, pager->line_gap, &previous_page);

        if (result != 0) {
            return result; // preserve the current page on measurement failure
        }

        size_t distance = pager->offset - scan_offset;

        if (previous_page.consumed == 0U || previous_page.consumed > distance) {
            return -EINVAL; // the current offset must match a measured page boundary
        }

        if (previous_page.consumed == distance) {
            pager->offset = scan_offset;
            pager->page = previous_page; // this page ends exactly where the current page begins
            return 0;
        }

        scan_offset += previous_page.consumed; // inspect the following page
    }


    return -EINVAL; // no valid previous page boundary found
}
