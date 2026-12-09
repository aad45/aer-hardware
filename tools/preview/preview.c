/*
Name: aad
Date: Sep9/26
Description: laptop preview implementation
File num 4
*/

#include "preview.h"
#include "framebuffer.h"
#include "preview_input.h"

bool preview_init(struct preview *preview) {

    if (preview == NULL) {
        SDL_Log("Preview pointer is NULL");
        return false; // invalid preview
    }

    if (preview->window != NULL || preview->renderer != NULL || preview->texture != NULL) {
        SDL_Log("Preview is already initialized");
        return false; // preserve the existing resources
    }

    if (SDL_Init(SDL_INIT_VIDEO) == false) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        SDL_Quit(); // clean up after failed initialization
        return false;
    }

    if (SDL_CreateWindowAndRenderer("Glass Preview", PREVIEW_WIDTH, PREVIEW_HEIGHT, 0, &preview->window, &preview->renderer) == false) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        SDL_Quit(); // release SDL after window or renderer creation fails
        return false;
    }

    preview->texture = SDL_CreateTexture(preview->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, PREVIEW_WIDTH, PREVIEW_HEIGHT);

    if (preview->texture == NULL) { // returns NULL if texture creation fails
        SDL_Log("Texture creation failed: %s", SDL_GetError());
        preview_shutdown(preview);
        return false;
    }

    if (SDL_SetTextureScaleMode(preview->texture, SDL_SCALEMODE_NEAREST) == false) { // request sharp pixels when scaling
        SDL_Log("Setting texture scale model failed: %s", SDL_GetError());
        preview_shutdown(preview);
        return false;
    }

    if (SDL_SetTextureBlendMode(preview->texture, SDL_BLENDMODE_NONE) == false) { // copy texture colors without blending with the background, only for dev, actual prod will need single color change
        SDL_Log("Setting texture blend mode failed: %s", SDL_GetError()); 
        preview_shutdown(preview);
        return false;
    }

    return true; // window and renderer are ready
}

void preview_shutdown(struct preview *preview) {

    if (preview == NULL) {
        return; // no preview to shut down
    }

    if (preview->texture != NULL) {
        SDL_DestroyTexture(preview->texture); // release image before its renderer
        preview->texture = NULL;
    }

    if (preview->renderer != NULL) {
        SDL_DestroyRenderer(preview->renderer); // release renderer before its window
        preview->renderer = NULL; // mark renderer as released
    }

    if (preview->window != NULL) {
        SDL_DestroyWindow(preview->window); // release the laptop window
        preview->window = NULL; // mark window as released
    }

    SDL_Quit(); // shut down SDL for this standalone preview
}

bool preview_poll_events(enum input_action *action, bool *has_action) {

    if (action == NULL || has_action == NULL) {
        SDL_Log("Input output pointer is NULL");
        return false; // caller must provide separate output storage
    }

    *has_action = false; // no action has been received yet
    SDL_Event event; // reuse storage for each pending event

    while (SDL_PollEvent(&event) == true) {

        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            return false; // tell the caller to close the preview
        }

        if (preview_input_action(&event, action) == true) {
            *has_action = true;
            return true; // let the caller process this action before reading another
        }
    }

    return true; // no action or close request remains in this batch
}

bool preview_present_blank(struct preview *preview) {

    if (preview == NULL || preview->window == NULL || preview->renderer == NULL) {
        SDL_Log("Preview is not initialized");
        return false; // invalid preview
    }

    if (SDL_SetRenderDrawColor(preview->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE) == false) {
        SDL_Log("Setting draw color failed: %s", SDL_GetError());
        return false;
    }

    if (SDL_RenderClear(preview->renderer) == false) {
        SDL_Log("Clearing preview failed: %s", SDL_GetError());
        return false;
    }

    if (SDL_RenderPresent(preview->renderer) == false) {
        SDL_Log("Presenting preview failed: %s", SDL_GetError());
        return false;
    }

    return true; // blank frame was presented
}

// sequence is lock -> write -> unlock -> clear -> draw -> present
bool preview_present_framebuffer(struct preview *preview, const struct framebuffer *fb) {

    if (preview == NULL || preview->window == NULL || preview->renderer == NULL || preview->texture == NULL) {
        SDL_Log("Preview is not initialized");
        return false;
    }

    if (fb == NULL || fb->pixels == NULL) {
        SDL_Log("Framebuffer is not initialized");
        return false;
    }

    if (fb->width != PREVIEW_WIDTH || fb->height != PREVIEW_HEIGHT || fb->stride < (PREVIEW_WIDTH + 7U) / 8U) {
        SDL_Log("Framebuffer dimensions or stride are invalid");
        return false;
    }

    size_t required_bytes = (size_t) fb->stride * fb->height;

    if (fb->buffer_size < required_bytes) {
        SDL_Log("Framebuffer storage is too small");
        return false;
    }

    void *pixels = NULL;
    int pitch = 0;

    if (SDL_LockTexture(preview->texture, NULL, &pixels, &pitch) == false) {
        SDL_Log("Locking Texture failed: %s", SDL_GetError());
        return false;
    }

    for (uint16_t y = 0U; y < fb->height; y++) {
        
        const uint8_t *source_row = fb->pixels + (size_t) y * fb->stride; // start of the packed source row
        uint8_t *target_row = (uint8_t *) pixels + (size_t) y * (size_t) pitch; // start of the sdl texture row

        for (uint16_t x = 0U; x < fb->width; x++) {
            uint8_t mask = (uint8_t)(0x80U >> (x % 8U)); // select the same source bit
            uint8_t value = (source_row[x / 8U] & mask) != 0U ? 255U : 0U; // white if set, black if off
            size_t offset = (size_t) x * 4U; // each texture pixel uses four bytes (source, R, G, B) i think

            target_row[offset] = value; // red
            target_row[offset + 1U] = value; // green
            target_row[offset + 2U] = value; // blue
            target_row[offset + 3U] = SDL_ALPHA_OPAQUE; // fully opaque
        }
    }

    SDL_UnlockTexture(preview->texture); // finish writing before rendering

    if (SDL_SetRenderDrawColor(preview->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE) == false) {
        SDL_Log("Setting draw color failed: %s", SDL_GetError());
        return false;
    }

    if (SDL_RenderClear(preview->renderer) == false) {
        SDL_Log("Clearing preview failed: %s", SDL_GetError());
        return false;
    }

    if (SDL_RenderTexture(preview->renderer, preview->texture, NULL, NULL) == false) {
        SDL_Log("Rendering framebuffer failed: %s", SDL_GetError());
        return false;
    }

    if (SDL_RenderPresent(preview->renderer) == false) {
        SDL_Log("Presenting preview failed: %s", SDL_GetError());
        return false;
    }

    return true;
}

bool preview_wait(uint32_t timeout_ms) {

    if (timeout_ms > INT32_MAX) {
        SDL_Log("Preview wait timeout is too large");
        return false; // prevent conversion into a negative SDL timeout
    }

    SDL_ClearError(); // discard old errors before checking this wait

    if (SDL_WaitEventTimeout(NULL, (Sint32) timeout_ms) == true) {
        return true; // an event is ready; leave it for the polling method
    }

    const char *error = SDL_GetError();

    if (error[0] != '\0') {
        SDL_Log("Waiting for events failed: %s", error);
        return false; // SDL reported an error during the wait
    }

    return true; // the timeout expired normally
}