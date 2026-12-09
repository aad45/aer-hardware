/*
Name: aad
Date: Sep11/26
Description: real SDL headless integration tests for preview lifecycle and events
*/

#include "preview.h"
#include "framebuffer.h"
#include "unity.h"

#include <stdlib.h>
#include <string.h>

static struct preview preview;
static SDL_Surface *readback;
static uint8_t frame_pixels[28000];

static void configure_headless(void) {

    TEST_ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
    TEST_ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE));
}

void setUp(void) {

    preview = (struct preview){0};
    readback = NULL;
    configure_headless(); // SDL_Quit clears hints, so restore them for every session
}

void tearDown(void) {

    SDL_DestroySurface(readback);
    readback = NULL;
    preview_shutdown(&preview); // also releases resources after a failed assertion
}

static void test_real_sdl_lifecycle_and_black_draw_state(void) {

    int width = 0;
    int height = 0;
    Uint8 r = 1U;
    Uint8 g = 1U;
    Uint8 b = 1U;
    Uint8 a = 0U;

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    TEST_ASSERT_TRUE(SDL_GetWindowSize(preview.window, &width, &height));
    TEST_ASSERT_EQUAL_INT(640, width);
    TEST_ASSERT_EQUAL_INT(350, height);
    TEST_ASSERT_TRUE(preview_present_blank(&preview));
    TEST_ASSERT_TRUE(SDL_GetRenderDrawColor(preview.renderer, &r, &g, &b, &a));
    TEST_ASSERT_EQUAL_UINT8(0U, r);
    TEST_ASSERT_EQUAL_UINT8(0U, g);
    TEST_ASSERT_EQUAL_UINT8(0U, b);
    TEST_ASSERT_EQUAL_UINT8(255U, a);
    TEST_ASSERT_TRUE(preview_present_blank(&preview));

    preview_shutdown(&preview);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
    TEST_ASSERT_NULL(preview.texture);
    TEST_ASSERT_EQUAL_UINT32(0U, SDL_WasInit(SDL_INIT_VIDEO));
    TEST_ASSERT_FALSE(preview_present_blank(&preview));
    configure_headless();
    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError()); // new session after shutdown
}

static void test_real_sdl_preserves_live_resources_on_reinit(void) {

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_Window *window = preview.window;
    SDL_Renderer *renderer = preview.renderer;
    SDL_Texture *texture = preview.texture;
    TEST_ASSERT_FALSE(preview_init(&preview));
    TEST_ASSERT_EQUAL_PTR(window, preview.window);
    TEST_ASSERT_EQUAL_PTR(renderer, preview.renderer);
    TEST_ASSERT_EQUAL_PTR(texture, preview.texture);
    TEST_ASSERT_TRUE(preview_present_blank(&preview));
}

static void test_real_sdl_events_and_window_close(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST); // remove backend startup events
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));

    SDL_Event event = {0};
    event.type = SDL_EVENT_USER;
    TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));

    event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    event.window.windowID = SDL_GetWindowID(preview.window);
    TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));

}

static void test_real_sdl_delivers_key_actions_before_close(void) {

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    const SDL_Keycode keys[] = {SDLK_RIGHT, SDLK_LEFT, SDLK_RETURN, SDLK_M};
    const enum input_action expected[] = {INPUT_ACTION_NEXT, INPUT_ACTION_BACK, INPUT_ACTION_ENTER, INPUT_ACTION_MIC};
    SDL_Event event = {0};
    event.type = SDL_EVENT_KEY_DOWN;
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        event.key.key = keys[i];
        TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    }
    event.type = SDL_EVENT_QUIT;
    TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = false;
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
        TEST_ASSERT_TRUE(has_action);
        TEST_ASSERT_EQUAL_INT(expected[i], action);
    }
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
}

static void test_real_sdl_quit_event(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_Event event = {0};
    event.type = SDL_EVENT_QUIT;
    TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
}

static void test_real_sdl_shutdown_releases_owned_texture(void) {

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    TEST_ASSERT_NOT_NULL(preview.texture); // use init's texture; do not overwrite its owning pointer
    SDL_PropertiesID properties = SDL_GetTextureProperties(preview.texture);
    TEST_ASSERT_NOT_EQUAL(0U, properties);
    TEST_ASSERT_EQUAL_INT64(640, SDL_GetNumberProperty(properties, SDL_PROP_TEXTURE_WIDTH_NUMBER, -1));
    TEST_ASSERT_EQUAL_INT64(350, SDL_GetNumberProperty(properties, SDL_PROP_TEXTURE_HEIGHT_NUMBER, -1));
    TEST_ASSERT_EQUAL_INT64(SDL_PIXELFORMAT_RGBA32, SDL_GetNumberProperty(properties, SDL_PROP_TEXTURE_FORMAT_NUMBER, -1));
    TEST_ASSERT_EQUAL_INT64(SDL_TEXTUREACCESS_STREAMING, SDL_GetNumberProperty(properties, SDL_PROP_TEXTURE_ACCESS_NUMBER, -1));
    SDL_ScaleMode scale = SDL_SCALEMODE_LINEAR;
    SDL_BlendMode blend = SDL_BLENDMODE_BLEND;
    TEST_ASSERT_TRUE(SDL_GetTextureScaleMode(preview.texture, &scale));
    TEST_ASSERT_EQUAL_INT(SDL_SCALEMODE_NEAREST, scale);
    TEST_ASSERT_TRUE(SDL_GetTextureBlendMode(preview.texture, &blend));
    TEST_ASSERT_EQUAL_INT(SDL_BLENDMODE_NONE, blend);

    preview_shutdown(&preview);
    TEST_ASSERT_NULL(preview.texture);
    TEST_ASSERT_NULL(preview.renderer);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_EQUAL_UINT32(0U, SDL_WasInit(SDL_INIT_VIDEO));
    preview_shutdown(&preview); // repeated cleanup is safe with real SDL too
}

static void test_real_sdl_framebuffer_upload_and_readback(void) {

    struct framebuffer fb;
    TEST_ASSERT_EQUAL_INT(0, framebuffer_init(&fb, frame_pixels, sizeof(frame_pixels), 640, 350));
    TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb));
    const uint16_t points[][2] = {{0, 0}, {7, 0}, {8, 0}, {639, 0}, {0, 256}, {639, 349}};
    for (size_t i = 0U; i < sizeof(points) / sizeof(points[0]); ++i) {
        TEST_ASSERT_EQUAL_INT(0, framebuffer_set_pixel(&fb, points[i][0], points[i][1], true));
    }
    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_Texture *texture = preview.texture;
    for (unsigned int pass = 0U; pass < 2U; ++pass) {
        TEST_ASSERT_TRUE_MESSAGE(preview_present_framebuffer(&preview, &fb), SDL_GetError());
        TEST_ASSERT_EQUAL_PTR(texture, preview.texture);
        // Present invalidates backbuffer contents. Draw the uploaded texture again,
        // then read before another Present; never read a streaming lock as old pixels.
        TEST_ASSERT_TRUE(SDL_RenderClear(preview.renderer));
        TEST_ASSERT_TRUE(SDL_RenderTexture(preview.renderer, preview.texture, NULL, NULL));
        readback = SDL_RenderReadPixels(preview.renderer, NULL);
        TEST_ASSERT_NOT_NULL_MESSAGE(readback, SDL_GetError());
        TEST_ASSERT_EQUAL_INT(640, readback->w);
        TEST_ASSERT_EQUAL_INT(350, readback->h);
        for (int y = 0; y < 350; ++y) {
            for (int x = 0; x < 640; ++x) {
                Uint8 expected = 0;
                if (pass == 0U) {
                    for (size_t i = 0U; i < sizeof(points) / sizeof(points[0]); ++i) {
                        if (x == points[i][0] && y == points[i][1]) {
                            expected = 255;
                        }
                    }
                }
                Uint8 r, g, b, a;
                TEST_ASSERT_TRUE(SDL_ReadSurfacePixel(readback, x, y, &r, &g, &b, &a));
                TEST_ASSERT_EQUAL_UINT8(expected, r);
                TEST_ASSERT_EQUAL_UINT8(expected, g);
                TEST_ASSERT_EQUAL_UINT8(expected, b);
                TEST_ASSERT_EQUAL_UINT8(255, a);
            }
        }
        SDL_DestroySurface(readback);
        readback = NULL;
        TEST_ASSERT_EQUAL_INT(0, framebuffer_clear(&fb)); // second presentation must erase the old white pixels
    }
}

static void test_real_sdl_wait_preserves_queued_key_for_polling(void) {

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_Event event = {0};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_RIGHT;
    TEST_ASSERT_TRUE(SDL_PushEvent(&event));
    TEST_ASSERT_TRUE(preview_wait(25U));
    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = false;
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_TRUE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_NEXT, action);
}

static void test_real_sdl_wait_accepts_idle_timeout_despite_stale_error(void) {

    TEST_ASSERT_TRUE_MESSAGE(preview_init(&preview), SDL_GetError());
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_SetError("stale diagnostic before waiting");
    TEST_ASSERT_TRUE(preview_wait(1U)); // no exact timing assertion: the OS may wake late
    TEST_ASSERT_TRUE(preview_wait(0U));
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_real_sdl_wait_preserves_queued_key_for_polling);
    RUN_TEST(test_real_sdl_wait_accepts_idle_timeout_despite_stale_error);
    RUN_TEST(test_real_sdl_lifecycle_and_black_draw_state);
    RUN_TEST(test_real_sdl_preserves_live_resources_on_reinit);
    RUN_TEST(test_real_sdl_events_and_window_close);
    RUN_TEST(test_real_sdl_quit_event);
    RUN_TEST(test_real_sdl_delivers_key_actions_before_close);
    RUN_TEST(test_real_sdl_shutdown_releases_owned_texture);

    RUN_TEST(test_real_sdl_framebuffer_upload_and_readback);

    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
