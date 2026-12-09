#ifndef GLASS_STATUS_BAR_H
#define GLASS_STATUS_BAR_H

#include <stdint.h>

struct framebuffer;

int status_bar_draw_clock(struct framebuffer *fb, uint8_t hour, uint8_t minute); // draw the clock in its fixed status-row slot

#endif
