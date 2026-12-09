/*
Name: aad
Date: Sep9/26
Description: laptop preview state and setup declaration
File num 3
*/

#ifndef GLASS_PREVIEW_H
#define GLASS_PREVIEW_H

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>
#include "../../src/input/input.h"

#define PREVIEW_WIDTH 640
#define PREVIEW_HEIGHT 350

struct preview {
    SDL_Window *window; // the laptop window
    SDL_Renderer *renderer; // draws into that window
    SDL_Texture *texture; // image the renderer will display
};

struct framebuffer;

bool preview_init(struct preview *preview); // creates the laptop window and renderer and texture
void preview_shutdown(struct preview *preview); // releases the laptop preview resources
bool preview_poll_events(enum input_action *action, bool *has_action); // receive one action or a close request
bool preview_present_blank(struct preview *preview); // displays a blank black frame
bool preview_present_framebuffer(struct preview *preview, const struct framebuffer *fb); // show framebuffer
bool preview_wait(uint32_t timeout_ms); // wait for input or a timeout without consuming an event

#endif