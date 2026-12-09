#include "status_bar.h"
#include "clock_text.h"
#include "../graphics/text.h"
#include "../graphics/font_8x8.h"

int status_bar_draw_clock(struct framebuffer *fb, uint8_t hour, uint8_t minute) {

    char text[6];
    int result = clock_text_format(hour, minute, text, sizeof(text));

    if (result != 0) {
        return result; // reject invalid time before drawing
    }

    if (hour < 10U) {
        for (size_t index = 5U; index > 0U; index--) {
            text[index] = text[index - 1U]; // shift the text and its terminator right
        }

        text[0] = ' '; // erase the unused hour cell and keep the time right-aligned
    }

    return text_draw_string(fb, 484U, 20U, &font_8x8, text, 5U); // redraw the complete 40-by-8 clock slot
}
