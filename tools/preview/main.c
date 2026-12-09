/*
Name: aad
Date: Sep12/26
Description: main file
*/

#include "preview.h"
#include "framebuffer.h"
#include "text.h"
#include "font_8x8.h"
#include "text_layout.h"
#include <stdlib.h>
#include <SDL3/SDL_main.h>
#include "preview_time.h"
#include "../../src/ui/status_bar.h"
#include "../../src/ui/text_pager.h"

// previous implementation and drawing experiments kept for reference
// int main(int argc, char** argv) {
//
// 	// init, poll, draw, wait, repeat
//
// 	(void) argc; // unused cmd line, unlike 240 and 310 projs
// 	(void) argv; // unused too
//
// 	static uint8_t pixels[((PREVIEW_WIDTH + 7U) / 8U) * PREVIEW_HEIGHT]; // reusable packed pixel storage
// 	struct framebuffer fb = {0}; // describes the pixel storage
// 	struct preview preview = {0}; // empty handles (window and renderer)
// 	int exit_status = EXIT_SUCCESS;
//
// 	int result = framebuffer_init(&fb, pixels, sizeof(pixels), PREVIEW_WIDTH, PREVIEW_HEIGHT);
//
// 	if (result != 0) {
// 		SDL_Log("Framebuffer initialization failed: %d", result);
// 		return EXIT_FAILURE;
// 	}
//
// 	result = framebuffer_clear(&fb);
//
// 	if (result != 0) {
// 		SDL_Log("Framebuffer clearing failed: %d", result);
// 		return EXIT_FAILURE;
// 	}
//
// 	//result = framebuffer_set_pixel(&fb, PREVIEW_WIDTH / 2U, PREVIEW_HEIGHT / 2U, true); // turn on any pixel near center
// 	//result = framebuffer_draw_rect(&fb, 240U, 135U, 160U, 80U, true); // draw a centered rectangle outline
// 	//result = framebuffer_fill_rect(&fb, 240U, 135U, 160U, 80U, true); // draw a solid centered rectangle
// 	/*static const uint8_t bitmap_a[] = {
// 		0x18, // ...##...
// 		0x24, // ..#..#..
// 		0x42, // .#....#.
// 		0x7E, // .######.
// 		0x42, // .#....#.
// 		0x42, // .#....#.
// 		0x42, // .#....#.
// 		0x00  // ........
// 	};*/
// 	//result = framebuffer_draw_bitmap(&fb, 316U, 171U, bitmap_a, sizeof(bitmap_a), 8U, 8U); // draw the bitmap near the center
//
// 	//result = text_draw_char(&fb, 316U, 171U, &font_8x8, 'F'); // draw a font character near the center
// 	//result = text_draw_string(&fb, 300U, 171U, &font_8x8, "HELLO", 5U); // draw a centered word
//
// 	//const struct text_box box = {272U, 159U, 96U, 32U}; // centered box with room for three lines
//     //static const char message[] = "HELLO WORLD THIS IS GLASS";
//     //result = text_draw_wrapped(&fb, &box, &font_8x8, message, sizeof(message) - 1U, 4U, TEXT_ALIGN_CENTER); // center each wrapped line
//
// 	const struct text_box box = {272U, 165U, 96U, 20U}; // centered box with room for two lines
//     static const char message[] = "HELLO WORLD THIS IS GLASS";
//     struct text_page page = {0}; // receives the page dimensions and consumed input
//
//     result = text_draw_page(&fb, &box, &font_8x8, message,
//         sizeof(message) - 1U, 4U, TEXT_ALIGN_CENTER, &page); // draw the first page
//
// 	if (result != 0) {
// 		SDL_Log("Setting framebuffer result failed: %d", result);
// 		return EXIT_FAILURE;
// 	}
//
// 	if (preview_init(&preview) == false) {
// 		return EXIT_FAILURE; // init logged and cleaned
// 	}
//
// 	while (preview_poll_events() == true) {
//
// 		if (preview_present_framebuffer(&preview, &fb) == false) {
// 			exit_status = EXIT_FAILURE;
// 			break; // continue to cleanup
// 		}
//
// 		if (SDL_WaitEvent(NULL) == false) {
// 			SDL_Log("Waiting for events failed: %s", SDL_GetError());
// 			exit_status = EXIT_FAILURE;
// 			break;
// 		}
//
// 	}
//
// 	preview_shutdown(&preview); // release resources after close or fail
// 	return exit_status;
//
// }
/*
int main(int argc, char** argv) {

    (void) argc; // unused command-line arguments
    (void) argv;

    static uint8_t pixels[((PREVIEW_WIDTH + 7U) / 8U) * PREVIEW_HEIGHT];
    static const char message[] = "HELLO WORLD THIS IS GLASS";

    const struct text_box box = {272U, 165U, 96U, 20U};
    struct framebuffer fb = {0};
    struct preview preview = {0};
    struct text_pager pager = {0};

    enum input_action action = INPUT_ACTION_NEXT;
    bool has_action = false; // action is only valid when this is true
    bool needs_redraw = true; // draw the initial page
    int exit_status = EXIT_SUCCESS;

    int result = framebuffer_init(&fb, pixels, sizeof(pixels), PREVIEW_WIDTH, PREVIEW_HEIGHT);

    if (result != 0) {
        SDL_Log("Framebuffer initialization failed: %d", result);
        return EXIT_FAILURE;
    }

    result = text_pager_init(&pager, &font_8x8, message, sizeof(message) - 1U, box.width, box.height, 4U);

    if (result != 0) {
        SDL_Log("Pager initialization failed: %d", result);
        return EXIT_FAILURE;
    }

    if (preview_init(&preview) == false) {
        return EXIT_FAILURE; // initialization already logged and cleaned up
    }

    while (preview_poll_events(&action, &has_action) == true) {

        if (has_action == true) {
            size_t previous_offset = pager.offset; // remember which page we started on
            result = 0;

            switch (action) {
                case INPUT_ACTION_NEXT:
                    result = text_pager_next(&pager);
                    break;

                case INPUT_ACTION_BACK:
                    result = text_pager_back(&pager);
                    break;

                case INPUT_ACTION_ENTER:
                case INPUT_ACTION_MIC:
                    break; // recognized actions; behavior comes later
            }

            if (result != 0) {
                SDL_Log("Page navigation failed: %d", result);
                continue; // pager preserved its state; keep the current pixels
            }

            if (pager.offset != previous_offset) {
                needs_redraw = true; // the visible page has changed
            }

            continue; // check for another action before drawing or sleeping
        }

                if (needs_redraw == true) {
            result = framebuffer_clear(&fb);

            if (result != 0) {
                SDL_Log("Framebuffer clearing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            struct text_page page = {0}; // receives the drawing result

            result = text_draw_page(&fb, &box, pager.font, pager.text + pager.offset,
                pager.length - pager.offset, pager.line_gap, TEXT_ALIGN_CENTER, &page);

            if (result != 0) {
                SDL_Log("Page drawing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            result = status_bar_draw_clock(&fb, 9U, 41U); // fixed reference time while checking the layout

            if (result != 0) {
                SDL_Log("Clock drawing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            needs_redraw = false; // pixels now contain the selected page and clock
        }

        if (preview_present_framebuffer(&preview, &fb) == false) {
            exit_status = EXIT_FAILURE;
            break;
        }

        if (SDL_WaitEvent(NULL) == false) {
            SDL_Log("Waiting for events failed: %s", SDL_GetError());
            exit_status = EXIT_FAILURE;
            break;
        }
    }

    preview_shutdown(&preview); // release resources after closing or failure
    return exit_status;
}
*/

int main(int argc, char** argv) {

    (void) argc; // unused command-line arguments
    (void) argv;

    static uint8_t pixels[((PREVIEW_WIDTH + 7U) / 8U) * PREVIEW_HEIGHT];
    static const char message[] = "HELLO WORLD THIS IS GLASS";

    const struct text_box box = {272U, 165U, 96U, 20U};
    struct framebuffer fb = {0};
    struct preview preview = {0};
    struct text_pager pager = {0};

    uint8_t displayed_hour = 0U;
    uint8_t displayed_minute = 0U;

    enum input_action action = INPUT_ACTION_NEXT;
    bool has_action = false; // action is only valid when this is true
    bool needs_redraw = true; // always draw the first frame
    int exit_status = EXIT_SUCCESS;

    int result = framebuffer_init(&fb, pixels, sizeof(pixels), PREVIEW_WIDTH, PREVIEW_HEIGHT);

    if (result != 0) {
        SDL_Log("Framebuffer initialization failed: %d", result);
        return EXIT_FAILURE;
    }

    result = text_pager_init(&pager, &font_8x8, message, sizeof(message) - 1U, box.width, box.height, 4U);

    if (result != 0) {
        SDL_Log("Pager initialization failed: %d", result);
        return EXIT_FAILURE;
    }

    if (preview_init(&preview) == false) {
        return EXIT_FAILURE; // initialization already logged and cleaned up
    }

    while (preview_poll_events(&action, &has_action) == true) {

        if (has_action == true) {
            size_t previous_offset = pager.offset;
            result = 0;

            switch (action) {
                case INPUT_ACTION_NEXT:
                    result = text_pager_next(&pager);
                    break;

                case INPUT_ACTION_BACK:
                    result = text_pager_back(&pager);
                    break;

                case INPUT_ACTION_ENTER:
                case INPUT_ACTION_MIC:
                    break; // recognized actions; behavior comes later
            }

            if (result != 0) {
                SDL_Log("Page navigation failed: %d", result);
                continue; // keep the current page after a navigation failure
            }

            if (pager.offset != previous_offset) {
                needs_redraw = true;
            }

            continue; // drain queued actions before drawing or waiting
        }

        uint8_t hour;
        uint8_t minute;

        if (preview_get_local_time(&hour, &minute) == false) {
            exit_status = EXIT_FAILURE;
            break; // time adapter already logged the failure
        }

        if (hour != displayed_hour || minute != displayed_minute) {
            needs_redraw = true; // the visible clock text has changed
        }

        if (needs_redraw == true) {
            result = framebuffer_clear(&fb);

            if (result != 0) {
                SDL_Log("Framebuffer clearing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            struct text_page page = {0};

            result = text_draw_page(&fb, &box, pager.font, pager.text + pager.offset,
                pager.length - pager.offset, pager.line_gap, TEXT_ALIGN_CENTER, &page);

            if (result != 0) {
                SDL_Log("Page drawing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            result = status_bar_draw_clock(&fb, hour, minute);

            if (result != 0) {
                SDL_Log("Clock drawing failed: %d", result);
                exit_status = EXIT_FAILURE;
                break;
            }

            displayed_hour = hour; // remember which time the pixels represent
            displayed_minute = minute;
            needs_redraw = false;
        }

        if (preview_present_framebuffer(&preview, &fb) == false) {
            exit_status = EXIT_FAILURE;
            break;
        }

        if (preview_wait(1000U) == false) {
            exit_status = EXIT_FAILURE;
            break; // wait helper already logged the failure
        }
    }

    preview_shutdown(&preview);
    return exit_status;
}