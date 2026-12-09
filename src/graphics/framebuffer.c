/*
Name: aad
Date: Sep2/26
Description: framebuffer implementation
File num 2
*/

#include "framebuffer.h"
#include <string.h> // for memset
#include <errno.h>

size_t framebuffer_required_bytes(uint16_t width, uint16_t height) {

    size_t stride = ((size_t)width + 7U) / 8U; // u for unsigned, + 7 /8 lets rounding up

    return stride * height; // stride is the size of row, bytes per row, of the screen (num of pixels, basically width but for size)
}

int framebuffer_init(struct framebuffer *fb, uint8_t* pixels, size_t buffer_size, uint16_t width, uint16_t height) {

    if (fb == NULL || pixels == NULL || width == 0U || height == 0U) {
        return -EINVAL; // invalid pointer or dimensions
    }

    size_t required_bytes = framebuffer_required_bytes(width, height); // bytes needed for all rows

    if (buffer_size < required_bytes) {
        return -ENOSPC; // supplied buffer is too small
    }

    fb->pixels = pixels; // address of the pixel memory the caller provides
    fb->buffer_size = buffer_size; // total available bytes in that memory
    fb->width = width; // width in pixels
    fb->height = height; // height in pixels
    fb->stride = (uint16_t)(((size_t)width + 7U) / 8U); // bytes per row, rounded up

    return 0; // framebuffer setup succeeded
}

int framebuffer_clear(struct framebuffer *fb) { // clears the framebuffer pixels

    if (fb == NULL || fb->pixels == NULL) {
        return -EINVAL; // invalid framebuffer (alr empty)
    }

    size_t required_bytes = (size_t) fb->stride * fb->height; // bytes used

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC;
    }

    memset(fb->pixels, 0, required_bytes); // clear all pixels

    return 0; // framebuffer clear

}

int framebuffer_set_pixel(struct framebuffer *fb, uint16_t x, uint16_t y, bool on) {

    if (fb == NULL || fb->pixels == NULL) {
        return -EINVAL;
    }

    if (x >= fb->width || y >= fb->height) {
        return -ERANGE;
    }

    size_t required_bytes = (size_t) fb->stride * fb->height; // stride is size ofpx per row

    if (fb->buffer_size < required_bytes) { // not enough space left
        return -ENOSPC;
    }

    size_t index = (size_t) y * fb->stride + (x / 8U); // round up , y * size
    uint8_t mask = (uint8_t) (0x80U >> (x % 8U)); // select the bit , >> shifts the bits x places to the riht

    if (on == true) {
        fb->pixels[index] |= mask; // |= is bitwise or, store the results back, fb->pixels[index] = fb->pixels[index] | mask;
    }
    else {
        fb->pixels[index] &= (uint8_t)~mask; // bitwise NOT, 
    }

    return 0;

}

int framebuffer_draw_hline(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t length, bool on) {

    if (fb == NULL || fb->pixels == NULL || length == 0U) {
        return -EINVAL;
    }

     if (x >= fb->width || y >= fb->height) {
        return -ERANGE; // starting pixel is outside the screen
    }

    if (length > fb->width - x) {
        return -ERANGE; // entire line must fit in the remaining row
    }

    size_t required_bytes = (size_t) fb->stride * fb->height; // required size


    if (fb->buffer_size < required_bytes) {
        return -ENOSPC; // supplied storage is too small
    }

    size_t row = (size_t) y * fb->stride; // byte index where row begins
    size_t end = (size_t) x + length; // first pixel AFTER line

    for (size_t column = x; column < end; column++) {

        size_t index = row + column / 8U; // byte containing the pixel
        uint8_t mask = (uint8_t)(0x80U >> (column % 8U)); // bit inside the byt (% for remainder for bit, move it right that many times)

        if (on == true) {
            fb->pixels[index] |= mask; // turn on pixel
        }
        else {
            fb->pixels[index] &= (uint8_t)~mask; // turn pixel off
        }
    }

    return 0;
}

int framebuffer_draw_vline(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t length, bool on) {

    if (fb == NULL || fb->pixels == NULL || length == 0U) {
        return -EINVAL;
    }

     if (x >= fb->width || y >= fb->height) {
        return -ERANGE; // starting pixel is outside the screen
    }

    if (length > fb->height - y) {
        return -ERANGE; // entire line must fit in the remaining row
    }

    size_t required_bytes = (size_t) fb->stride * fb->height; // required size

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC; // supplied storage is too small
    }

    uint8_t mask = (uint8_t)(0x80U >> (x % 8U)); // same bit position in every row
    size_t end = (size_t) y + length; // first row after the line

    for (size_t row = y; row < end; row++) {
        
        size_t index = row * fb->stride + x / 8U; // byte containing this row's pixel

        if (on == true) {
            fb->pixels[index] |= mask; // turn on pixel
        }
        else {
            fb->pixels[index] &= (uint8_t)~mask; // turn off pixel
        }
    }

    return 0;
}

int framebuffer_draw_rect(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool on) {

    if (fb == NULL || fb->pixels == NULL || width == 0U || height == 0U) {
        return -EINVAL;
    }

    if (x >= fb->width || y >= fb->height) {
        return -ERANGE;
    }

    if (width > fb->width - x || height > fb->height - y) {
        return -ERANGE; // entire rectangle does not fit
    }

    size_t required_bytes = (size_t) fb->stride * fb->height;

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC; // check storage before drawing any edge
    }

    int result = framebuffer_draw_hline(fb, x, y, width, on); // top edge

    if (result != 0) {
        return result;
    }

    if (height > 1U) {
        
        result = framebuffer_draw_hline(fb, x, (uint16_t)((size_t)y + height - 1U), width, on);

        if (result != 0) {
            return result;
        }
    }

    if (height > 2U) {
        
        result = framebuffer_draw_vline(fb, x, (uint16_t)(y + 1U), (uint16_t)(height - 2U), on); // left edge between corners , not including corners, vertical lines take them

        if (result != 0) {
            return result;
        }

        if (width > 1U) {
            
            result = framebuffer_draw_vline(fb, (uint16_t)((size_t)x + width - 1U), (uint16_t)(y + 1U), (uint16_t)(height - 2U), on);

            if (result != 0) {
                return result;
            }
        }

    }

    return 0;
}

int framebuffer_fill_rect(struct framebuffer *fb, uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool on) {

    if (fb == NULL || fb->pixels == NULL || width == 0U || height == 0U) {
        return -EINVAL; // invalid fb or empty rect
    }

    if (x >= fb->width || y >= fb->height) {
        return -ERANGE; // starting pixel is outside the screen
    }

    if (width > fb->width - x || height > fb->height - y) {
        return -ERANGE; // entire rect fit
    }

    size_t required_bytes = (size_t) fb->stride * fb->height;

    if (fb->buffer_size < required_bytes) {
        return -ENOSPC;
    }

    size_t end = (size_t) y + height; // first row after the rectangle

    for (size_t row = y; row < end; row++) {
        
        int result = framebuffer_draw_hline(fb, x, (uint16_t) row, width, on); // fill the row on loop

        if (result != 0) {
            return result;
        }

    }

    return 0;
}

int framebuffer_draw_bitmap (struct framebuffer *fb, uint16_t x, uint16_t y, const uint8_t * bitmap, size_t bitmap_size, uint16_t width, uint16_t height) {

    if (fb == NULL || fb->pixels == NULL || bitmap == NULL || width == 0U || height == 0U) {
        return -EINVAL;
    }

    if (x >= fb->width || y >= fb->height) {
        return -ERANGE; // starting pixel outside screen
    }

     if (width > fb->width - x || height > fb->height - y) {
        return -ERANGE; // entire image must fit
    }

    size_t source_stride = ((size_t) width + 7U) / 8U; // bytes per img row
    size_t source_required = source_stride * height;
    size_t destination_required = (size_t) fb->stride * fb->height;

      if (bitmap_size < source_required || fb->buffer_size < destination_required) {
        return -ENOSPC; // check both buffers before writing
    }

    for (size_t row = 0U; row < height; row++) {
        
        size_t source_row = row * source_stride;
        size_t destination_row = ((size_t) y + row) * fb->stride;

        for (size_t column = 0U; column < width; column++) {
            
            size_t source_index = source_row + column / 8U;
            uint8_t source_mask = (uint8_t)(0x80U >> (column % 8U));

            size_t destination_x = (size_t) x + column;
            size_t destination_index = destination_row + destination_x / 8U;
            uint8_t destination_mask = (uint8_t)(0x80 >> (destination_x % 8U));

            if ((bitmap[source_index] & source_mask) != 0U) {
                fb->pixels[destination_index] |= destination_mask; // copy an on pixel
            }
            else {
                fb->pixels[destination_index] &= (uint8_t)~destination_mask; // copy an off pixel 
            }
        }
    }

    return 0;
}
