/*
Name: aad
Date: Sep2/26
Description: this header describes a framebuffer and announces the methods other files can call
File num 1
*/

#ifndef GLASS_FRAMEBUFFER_H
#define GLASS_FRAMEBUFFER_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

struct framebuffer {
    uint8_t *pixels;
    size_t buffer_size;
    uint16_t width;
    uint16_t height;
    uint16_t stride; // number of bytes for row of pixels
};

size_t framebuffer_required_bytes(uint16_t width, uint16_t height);
int framebuffer_init(struct framebuffer *fb, uint8_t* pixels, size_t buffer_size, uint16_t width, uint16_t height); // declares framebuffer setup using caller-owned pixel memory
int framebuffer_clear(struct framebuffer *fb); // clears the framebuffer pixels
int framebuffer_set_pixel(struct framebuffer *fb, uint16_t x, uint16_t y, bool on); // set pixel on or off (determine what byte too)
int framebuffer_draw_hline(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t length, bool on); // draw or erase horizontal line
int framebuffer_draw_vline(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t length, bool on); // draw or erase vertical line
int framebuffer_draw_rect(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool on); // draw or erase a complete rectangle
int framebuffer_fill_rect(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool on); // draw or erase a complete rectangle filled
int framebuffer_draw_bitmap(struct framebuffer *fb, uint16_t x, uint16_t y, const uint8_t *bitmap, size_t bitmap_size, uint16_t width, uint16_t height); // copy a packed monochrome image
#endif