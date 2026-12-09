/*
Name: aad
Date: Sep11/26
Description: preview contract tests with test-only SDL functions
*/

#include "preview.h"
#include "framebuffer.h"
#include "unity.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int window_token;
static int renderer_token;
static int texture_token;
#define TEST_PITCH (640 * 4 + 16)
static uint8_t texture_storage[TEST_PITCH * 350 + 2]; // guard bytes and padded destination rows
static uint8_t source_storage[82 * 350]; // two padding bytes per source row
static uint8_t source_before[sizeof(source_storage)];
static bool texture_locked;
static struct {
    char fail_call;
    char calls[64];
    size_t call_count;
    SDL_Event events[4];
    size_t event_count;
    size_t event_index;
    unsigned int log_count;
    unsigned int error_reads;
    char log[160];
    Uint8 color[4];
    const char *sdl_error;
    unsigned int error_clears;
    unsigned int waits;
    Sint32 timeout_ms;
    bool wait_event;
    bool wait_error;
} fake;

static SDL_Window *fake_window(void) {

    return (SDL_Window *)&window_token; // opaque identity only; never passed to real SDL
}

static SDL_Renderer *fake_renderer(void) {

    return (SDL_Renderer *)&renderer_token;
}

static SDL_Texture *fake_texture(void) {

    return (SDL_Texture *)&texture_token;
}

static void record_call(char call) {

    TEST_ASSERT_LESS_THAN_size_t(sizeof(fake.calls) - 1U, fake.call_count);
    fake.calls[fake.call_count++] = call;
    fake.calls[fake.call_count] = '\0';
}

static void reset_fake(void) {

    memset(&fake, 0, sizeof(fake));
    fake.sdl_error = "injected SDL failure"; // every reset restores a valid diagnostic string
}

void setUp(void) {

    reset_fake(); // each test starts with independent fake state
    memset(texture_storage, 0xA5, sizeof(texture_storage));
    memset(source_storage, 0, sizeof(source_storage));
    texture_locked = false;
}

void tearDown(void) {

    // fake handles own no external resources
}

bool SDLCALL SDL_Init(SDL_InitFlags flags) {

    record_call('I');
    TEST_ASSERT_EQUAL_UINT32(SDL_INIT_VIDEO, flags);
    return fake.fail_call != 'I';
}

bool SDLCALL SDL_CreateWindowAndRenderer(const char *title, int width, int height, SDL_WindowFlags flags, SDL_Window **window, SDL_Renderer **renderer) {

    record_call('C');
    TEST_ASSERT_EQUAL_STRING("Glass Preview", title);
    TEST_ASSERT_EQUAL_INT(640, width);
    TEST_ASSERT_EQUAL_INT(350, height);
    TEST_ASSERT_EQUAL_UINT64(0U, flags);
    TEST_ASSERT_NOT_NULL(window);
    TEST_ASSERT_NOT_NULL(renderer);
    *window = NULL;
    *renderer = NULL; // SDL's combined creator returns null outputs on failure

    if (fake.fail_call == 'C') {
        return false;
    }

    *window = fake_window();
    *renderer = fake_renderer();
    return true;
}

SDL_Texture * SDLCALL SDL_CreateTexture(SDL_Renderer *renderer, SDL_PixelFormat format, SDL_TextureAccess access, int width, int height) {

    record_call('X');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
    TEST_ASSERT_EQUAL_INT(SDL_PIXELFORMAT_RGBA32, format);
    TEST_ASSERT_EQUAL_INT(SDL_TEXTUREACCESS_STREAMING, access);
    TEST_ASSERT_EQUAL_INT(640, width);
    TEST_ASSERT_EQUAL_INT(350, height);
    return fake.fail_call == 'X' ? NULL : fake_texture();
}

bool SDLCALL SDL_SetTextureScaleMode(SDL_Texture *texture, SDL_ScaleMode mode) {

    record_call('F');
    TEST_ASSERT_EQUAL_PTR(fake_texture(), texture);
    TEST_ASSERT_EQUAL_INT(SDL_SCALEMODE_NEAREST, mode);
    return fake.fail_call != 'F';
}

bool SDLCALL SDL_SetTextureBlendMode(SDL_Texture *texture, SDL_BlendMode mode) {

    record_call('M');
    TEST_ASSERT_EQUAL_PTR(fake_texture(), texture);
    TEST_ASSERT_EQUAL_INT(SDL_BLENDMODE_NONE, mode);
    return fake.fail_call != 'M';
}

bool SDLCALL SDL_LockTexture(SDL_Texture *texture, const SDL_Rect *rect, void **pixels, int *pitch) {

    record_call('L');
    TEST_ASSERT_EQUAL_PTR(fake_texture(), texture);
    TEST_ASSERT_NULL(rect);
    TEST_ASSERT_FALSE(texture_locked);
    if (fake.fail_call == 'L') {
        return false;
    }
    *pixels = texture_storage + 1;
    *pitch = TEST_PITCH;
    texture_locked = true;
    return true;
}

void SDLCALL SDL_UnlockTexture(SDL_Texture *texture) {

    record_call('U');
    TEST_ASSERT_EQUAL_PTR(fake_texture(), texture);
    TEST_ASSERT_TRUE(texture_locked);
    texture_locked = false;
}

bool SDLCALL SDL_RenderTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_FRect *src, const SDL_FRect *dst) {

    record_call('V');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
    TEST_ASSERT_EQUAL_PTR(fake_texture(), texture);
    TEST_ASSERT_NULL(src);
    TEST_ASSERT_NULL(dst);
    TEST_ASSERT_FALSE(texture_locked);
    return fake.fail_call != 'V';
}

void SDLCALL SDL_DestroyTexture(SDL_Texture *texture) {

    record_call('T');
    TEST_ASSERT_EQUAL_PTR(&texture_token, texture);
}

void SDLCALL SDL_DestroyRenderer(SDL_Renderer *renderer) {

    record_call('R');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
}

void SDLCALL SDL_DestroyWindow(SDL_Window *window) {

    record_call('W');
    TEST_ASSERT_EQUAL_PTR(fake_window(), window);
}

void SDLCALL SDL_Quit(void) {

    record_call('Q');
}

bool SDLCALL SDL_PollEvent(SDL_Event *event) {

    record_call('E');
    TEST_ASSERT_NOT_NULL(event);

    if (fake.event_index == fake.event_count) {
        return false;
    }

    memset(event, 0, sizeof(*event));
    *event = fake.events[fake.event_index++];
    return true;
}

bool SDLCALL SDL_SetRenderDrawColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {

    record_call('S');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
    fake.color[0] = r;
    fake.color[1] = g;
    fake.color[2] = b;
    fake.color[3] = a;
    return fake.fail_call != 'S';
}

bool SDLCALL SDL_RenderClear(SDL_Renderer *renderer) {

    record_call('B');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
    return fake.fail_call != 'B';
}

bool SDLCALL SDL_RenderPresent(SDL_Renderer *renderer) {

    record_call('D');
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), renderer);
    return fake.fail_call != 'D';
}

const char * SDLCALL SDL_GetError(void) {

    ++fake.error_reads;
    return fake.sdl_error;
}

bool SDLCALL SDL_ClearError(void) {

    record_call('c');
    ++fake.error_clears;
    fake.sdl_error = "";
    return true;
}

bool SDLCALL SDL_WaitEventTimeout(SDL_Event *event, Sint32 timeout_ms) {

    record_call('w');
    TEST_ASSERT_NULL(event); // wake without removing input from the queue
    TEST_ASSERT_EQUAL_STRING("", fake.sdl_error); // discard stale errors before waiting
    ++fake.waits;
    fake.timeout_ms = timeout_ms;
    if (fake.wait_error == true) {
        fake.sdl_error = "injected wait failure";
    }
    return fake.wait_event;
}

void SDLCALL SDL_Log(const char *format, ...) {

    va_list args;
    va_start(args, format);
    vsnprintf(fake.log, sizeof(fake.log), format, args);
    va_end(args);
    ++fake.log_count;
}

static void test_init_rejects_null(void) {

    TEST_ASSERT_FALSE(preview_init(NULL));
    TEST_ASSERT_EQUAL_STRING("", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.log_count);
}

static void test_init_preserves_existing_handles(void) {

    struct preview cases[] = {
        {fake_window(), NULL, NULL},
        {NULL, fake_renderer(), NULL},
        {NULL, NULL, fake_texture()},
        {fake_window(), fake_renderer(), NULL},
        {fake_window(), NULL, fake_texture()},
        {NULL, fake_renderer(), fake_texture()},
        {fake_window(), fake_renderer(), fake_texture()}
    };

    for (size_t i = 0U; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        struct preview before = cases[i];
        TEST_ASSERT_FALSE(preview_init(&cases[i]));
        TEST_ASSERT_EQUAL_PTR(before.window, cases[i].window);
        TEST_ASSERT_EQUAL_PTR(before.renderer, cases[i].renderer);
        TEST_ASSERT_EQUAL_PTR(before.texture, cases[i].texture);
    }

    TEST_ASSERT_EQUAL_STRING("", fake.calls);
    TEST_ASSERT_EQUAL_UINT(7U, fake.log_count);
}

static void test_init_succeeds(void) {

    struct preview preview = {0};
    TEST_ASSERT_TRUE(preview_init(&preview));
    TEST_ASSERT_EQUAL_PTR(fake_window(), preview.window);
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), preview.renderer);
    TEST_ASSERT_EQUAL_PTR(fake_texture(), preview.texture);
    TEST_ASSERT_EQUAL_STRING("ICXFM", fake.calls);
    TEST_ASSERT_EQUAL_UINT(0U, fake.log_count);
}

static void test_init_cleans_up_sdl_failure(void) {

    struct preview preview = {0};
    fake.fail_call = 'I';
    TEST_ASSERT_FALSE(preview_init(&preview));
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
    TEST_ASSERT_EQUAL_STRING("IQ", fake.calls); // creation is skipped; SDL lifetime is cleaned up
    TEST_ASSERT_EQUAL_UINT(1U, fake.error_reads);
    TEST_ASSERT_NOT_NULL(strstr(fake.log, "injected SDL failure"));
}

static void test_init_cleans_up_creation_failure_and_can_retry(void) {

    struct preview preview = {0};
    fake.fail_call = 'C';
    TEST_ASSERT_FALSE(preview_init(&preview));
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
    TEST_ASSERT_EQUAL_STRING("ICQ", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.error_reads);
    TEST_ASSERT_NOT_NULL(strstr(fake.log, "injected SDL failure"));

    fake.fail_call = '\0';
    TEST_ASSERT_TRUE(preview_init(&preview));
    TEST_ASSERT_EQUAL_STRING("ICQICXFM", fake.calls);
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("ICQICXFMTRWQ", fake.calls);
}

static void test_init_cleans_up_each_texture_failure_and_can_retry(void) {

    const char stages[] = {'X', 'F', 'M'};
    const char *expected_calls[] = {"ICXRWQ", "ICXFTRWQ", "ICXFMTRWQ"};

    for (size_t i = 0U; i < sizeof(stages); ++i) {
        reset_fake();
        struct preview preview = {0};
        fake.fail_call = stages[i];
        TEST_ASSERT_FALSE(preview_init(&preview));
        TEST_ASSERT_EQUAL_STRING(expected_calls[i], fake.calls);
        TEST_ASSERT_NULL(preview.texture);
        TEST_ASSERT_NULL(preview.renderer);
        TEST_ASSERT_NULL(preview.window);
        TEST_ASSERT_EQUAL_UINT(1U, fake.log_count);
        TEST_ASSERT_EQUAL_UINT(1U, fake.error_reads);
        TEST_ASSERT_NOT_NULL(strstr(fake.log, "injected SDL failure"));

        reset_fake();
        TEST_ASSERT_TRUE(preview_init(&preview)); // same descriptor can be initialized after cleanup
        TEST_ASSERT_EQUAL_PTR(fake_texture(), preview.texture);
        preview_shutdown(&preview);
        TEST_ASSERT_EQUAL_STRING("ICXFMTRWQ", fake.calls);
        TEST_ASSERT_NULL(preview.texture);
        TEST_ASSERT_NULL(preview.renderer);
        TEST_ASSERT_NULL(preview.window);
    }
}

static void test_shutdown_accepts_null(void) {

    preview_shutdown(NULL);
    TEST_ASSERT_EQUAL_STRING("", fake.calls);
}

static void test_shutdown_handles_empty_state(void) {

    struct preview preview = {0};
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("Q", fake.calls);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
}

static void test_shutdown_handles_window_only(void) {

    struct preview preview = {fake_window(), NULL, NULL};
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("WQ", fake.calls);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
}

static void test_shutdown_handles_renderer_only(void) {

    struct preview preview = {NULL, fake_renderer(), NULL};
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("RQ", fake.calls);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
}

static void test_shutdown_releases_in_order_and_is_repeatable(void) {

    struct preview preview = {fake_window(), fake_renderer(), NULL};
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("RWQ", fake.calls);
    TEST_ASSERT_NULL(preview.window);
    TEST_ASSERT_NULL(preview.renderer);
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("RWQQ", fake.calls); // no second destruction of released handles
}

static void test_shutdown_releases_texture_before_renderer_and_is_repeatable(void) {

    struct preview preview = {fake_window(), fake_renderer(), (SDL_Texture *)&texture_token};
    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("TRWQ", fake.calls);
    TEST_ASSERT_NULL(preview.texture);
    TEST_ASSERT_NULL(preview.renderer);
    TEST_ASSERT_NULL(preview.window);

    preview_shutdown(&preview);
    TEST_ASSERT_EQUAL_STRING("TRWQQ", fake.calls); // cleared handles are not destroyed twice
}

static void test_poll_accepts_empty_queue(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_EQUAL_UINT(0U, fake.error_reads);
    TEST_ASSERT_EQUAL_UINT(0U, fake.log_count);
}

static void test_poll_drains_unrelated_events(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    fake.events[0].type = SDL_EVENT_KEY_DOWN;
    fake.events[1].type = SDL_EVENT_WINDOW_EXPOSED;
    fake.events[2].type = SDL_EVENT_USER;
    fake.event_count = 3U;
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_EQUAL_size_t(3U, fake.event_index);
    TEST_ASSERT_EQUAL_STRING("EEEE", fake.calls);
}

static void test_poll_stops_at_quit(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    fake.events[0].type = SDL_EVENT_KEY_DOWN;
    fake.events[1].type = SDL_EVENT_QUIT;
    fake.events[2].type = SDL_EVENT_USER;
    fake.event_count = 3U;
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_EQUAL_size_t(2U, fake.event_index); // returns as soon as quit is received
}

static void test_poll_stops_at_window_close(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = true;
    fake.events[0].type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    fake.event_count = 1U;
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_EQUAL_size_t(1U, fake.event_index);
}

static void test_poll_rejects_null_outputs_without_consuming_events(void) {

    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = false;
    TEST_ASSERT_FALSE(preview_poll_events(NULL, &has_action));
    TEST_ASSERT_FALSE(preview_poll_events(&action, NULL));
    TEST_ASSERT_FALSE(preview_poll_events(NULL, NULL));
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_EQUAL_size_t(0, fake.event_index);
    TEST_ASSERT_EQUAL_UINT(3, fake.log_count);
    TEST_ASSERT_EQUAL_STRING("Input output pointer is NULL", fake.log);
    TEST_ASSERT_NULL(strchr(fake.calls, 'E')); // no SDL polling on invalid arguments
}

static void test_poll_delivers_actions_in_order_before_close(void) {

    fake.events[0].type = SDL_EVENT_KEY_DOWN;
    fake.events[0].key.key = SDLK_RIGHT;
    fake.events[1].type = SDL_EVENT_KEY_DOWN;
    fake.events[1].key.key = SDLK_LEFT;
    fake.events[2].type = SDL_EVENT_QUIT;
    fake.events[3].type = SDL_EVENT_KEY_DOWN;
    fake.events[3].key.key = SDLK_M;
    fake.event_count = 4U;
    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = false;

    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_TRUE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_NEXT, action);
    TEST_ASSERT_EQUAL_size_t(1, fake.event_index);
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_TRUE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_BACK, action);
    TEST_ASSERT_EQUAL_size_t(2, fake.event_index);
    TEST_ASSERT_FALSE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_BACK, action);
    TEST_ASSERT_EQUAL_size_t(3, fake.event_index); // leave events after close untouched
}

static void test_poll_skips_repeats_and_key_up_then_resets_availability(void) {

    fake.events[0].type = SDL_EVENT_KEY_DOWN;
    fake.events[0].key.key = SDLK_RIGHT;
    fake.events[0].key.repeat = true;
    fake.events[1].type = SDL_EVENT_KEY_UP;
    fake.events[1].key.key = SDLK_LEFT;
    fake.events[2].type = SDL_EVENT_KEY_DOWN;
    fake.events[2].key.key = SDLK_KP_ENTER;
    fake.event_count = 3U;
    enum input_action action = INPUT_ACTION_MIC;
    bool has_action = false;

    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_TRUE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_ENTER, action);
    TEST_ASSERT_EQUAL_size_t(3, fake.event_index);
    TEST_ASSERT_TRUE(preview_poll_events(&action, &has_action));
    TEST_ASSERT_FALSE(has_action);
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_ENTER, action); // unavailable output is preserved
}

static void test_present_rejects_missing_handles(void) {

    struct preview cases[] = {{NULL, NULL, NULL}, {fake_window(), NULL, NULL}, {NULL, fake_renderer(), NULL}};
    TEST_ASSERT_FALSE(preview_present_blank(NULL));

    for (size_t i = 0U; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        TEST_ASSERT_FALSE(preview_present_blank(&cases[i]));
    }

    TEST_ASSERT_EQUAL_STRING("", fake.calls);
    TEST_ASSERT_EQUAL_UINT(4U, fake.log_count);
}

static void test_present_sets_opaque_black_and_reuses_state(void) {

    struct preview preview = {fake_window(), fake_renderer(), NULL};
    const Uint8 expected[] = {0U, 0U, 0U, 255U};
    TEST_ASSERT_TRUE(preview_present_blank(&preview));
    TEST_ASSERT_EQUAL_STRING("SBD", fake.calls);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, fake.color, sizeof(expected));
    TEST_ASSERT_TRUE(preview_present_blank(&preview));
    TEST_ASSERT_EQUAL_STRING("SBDSBD", fake.calls);
    TEST_ASSERT_EQUAL_PTR(fake_window(), preview.window);
    TEST_ASSERT_EQUAL_PTR(fake_renderer(), preview.renderer);
    TEST_ASSERT_EQUAL_UINT(0U, fake.log_count);
}

static void test_present_stops_and_logs_each_failure(void) {

    const char stages[] = {'S', 'B', 'D'};
    const char *expected_calls[] = {"S", "SB", "SBD"};
    struct preview preview = {fake_window(), fake_renderer(), NULL};

    for (size_t i = 0U; i < sizeof(stages); ++i) {
        reset_fake();
        fake.fail_call = stages[i];
        TEST_ASSERT_FALSE(preview_present_blank(&preview));
        TEST_ASSERT_EQUAL_STRING(expected_calls[i], fake.calls);
        TEST_ASSERT_EQUAL_UINT(1U, fake.log_count);
        TEST_ASSERT_EQUAL_UINT(1U, fake.error_reads);
        TEST_ASSERT_NOT_NULL(strstr(fake.log, "injected SDL failure"));
        TEST_ASSERT_EQUAL_PTR(fake_window(), preview.window);
        TEST_ASSERT_EQUAL_PTR(fake_renderer(), preview.renderer);
    }
}

static struct framebuffer test_framebuffer(void) {

    return (struct framebuffer){source_storage, sizeof(source_storage), 640, 350, 82};
}

static void test_frame_rejects_invalid_inputs_before_lock(void) {

    struct preview preview = {fake_window(), fake_renderer(), fake_texture()};
    struct framebuffer fb = test_framebuffer();
    TEST_ASSERT_FALSE(preview_present_framebuffer(NULL, &fb));
    for (unsigned int bits = 0U; bits < 7U; ++bits) {
        struct preview missing = {bits & 1U ? fake_window() : NULL, bits & 2U ? fake_renderer() : NULL, bits & 4U ? fake_texture() : NULL};
        TEST_ASSERT_FALSE(preview_present_framebuffer(&missing, &fb));
    }
    TEST_ASSERT_FALSE(preview_present_framebuffer(&preview, NULL));
    struct framebuffer bad[] = {fb, fb, fb, fb, fb, fb, fb};
    bad[0].pixels = NULL;
    bad[1].width = 350; // catches width compared against the height constant
    bad[2].width = 641;
    bad[3].height = 349;
    bad[4].height = 351;
    bad[5].stride = 79;
    bad[6].buffer_size = sizeof(source_storage) - 1U;
    for (size_t i = 0U; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        TEST_ASSERT_FALSE(preview_present_framebuffer(&preview, &bad[i]));
    }
    TEST_ASSERT_EQUAL_STRING("", fake.calls);
    TEST_ASSERT_EQUAL_UINT(16U, fake.log_count);
    TEST_ASSERT_EQUAL_UINT(0U, fake.error_reads);
}

static void test_frame_expands_all_bits_preserves_source_and_pitch_padding(void) {

    struct preview preview = {fake_window(), fake_renderer(), fake_texture()};
    struct framebuffer fb = test_framebuffer();
    // Distinct byte values exercise every bit, row 256+, and both screen edges.
    for (size_t i = 0U; i < sizeof(source_storage); ++i) {
        source_storage[i] = (uint8_t)(i * 37U + 13U);
    }
    memcpy(source_before, source_storage, sizeof(source_storage));
    TEST_ASSERT_TRUE(preview_present_framebuffer(&preview, &fb));
    TEST_ASSERT_EQUAL_STRING("LUSBVD", fake.calls);
    const uint8_t weights[] = {128, 64, 32, 16, 8, 4, 2, 1};
    for (size_t y = 0U; y < 350U; ++y) {
        for (size_t byte = 0U; byte < 80U; ++byte) {
            for (size_t bit = 0U; bit < 8U; ++bit) {
                uint8_t expected = (source_before[y * 82U + byte] / weights[bit]) % 2U ? 255U : 0U;
                const uint8_t rgba[] = {expected, expected, expected, 255U};
                TEST_ASSERT_EQUAL_HEX8_ARRAY(rgba, texture_storage + 1U + y * TEST_PITCH + (byte * 8U + bit) * 4U, 4U);
            }
        }
        for (size_t pad = 2560U; pad < TEST_PITCH; ++pad) {
            TEST_ASSERT_EQUAL_HEX8(0xA5, texture_storage[1U + y * TEST_PITCH + pad]);
        }
    }
    TEST_ASSERT_EQUAL_HEX8(0xA5, texture_storage[0]);
    TEST_ASSERT_EQUAL_HEX8(0xA5, texture_storage[sizeof(texture_storage) - 1U]);
    TEST_ASSERT_EQUAL_MEMORY(source_before, source_storage, sizeof(source_storage));
    TEST_ASSERT_EQUAL_size_t(sizeof(source_storage), fb.buffer_size);
    TEST_ASSERT_EQUAL_UINT16(82, fb.stride);
    TEST_ASSERT_EQUAL_UINT(0U, fake.log_count);
}

static void test_frame_rewrites_old_pixels_without_recreating_texture(void) {

    struct preview preview = {fake_window(), fake_renderer(), fake_texture()};
    struct framebuffer fb = test_framebuffer();
    fb.stride = 80;
    fb.buffer_size = 28000; // exact minimum accepted
    memset(source_storage, 0xFF, sizeof(source_storage));
    TEST_ASSERT_TRUE(preview_present_framebuffer(&preview, &fb));
    memset(source_storage, 0, sizeof(source_storage));
    TEST_ASSERT_TRUE(preview_present_framebuffer(&preview, &fb));
    TEST_ASSERT_EQUAL_STRING("LUSBVDLUSBVD", fake.calls);
    const uint8_t black[] = {0, 0, 0, 255};
    for (size_t y = 0U; y < 350U; ++y) {
        for (size_t x = 0U; x < 640U; ++x) {
            TEST_ASSERT_EQUAL_HEX8_ARRAY(black, texture_storage + 1U + y * TEST_PITCH + x * 4U, 4U);
        }
    }
    TEST_ASSERT_EQUAL_PTR(fake_texture(), preview.texture);
}

static void test_frame_logs_failures_unlocks_and_allows_retry(void) {

    const char stages[] = {'L', 'S', 'B', 'V', 'D'};
    const char *traces[] = {"L", "LUS", "LUSB", "LUSBV", "LUSBVD"};
    struct preview preview = {fake_window(), fake_renderer(), fake_texture()};
    struct framebuffer fb = test_framebuffer();
    for (size_t i = 0U; i < sizeof(stages); ++i) {
        setUp();
        fake.fail_call = stages[i];
        TEST_ASSERT_FALSE(preview_present_framebuffer(&preview, &fb));
        TEST_ASSERT_EQUAL_STRING(traces[i], fake.calls);
        TEST_ASSERT_FALSE(texture_locked);
        TEST_ASSERT_EQUAL_UINT(1U, fake.log_count);
        TEST_ASSERT_EQUAL_UINT(1U, fake.error_reads);
        TEST_ASSERT_NOT_NULL(strstr(fake.log, "injected SDL failure"));
        TEST_ASSERT_EQUAL_PTR(fake_texture(), preview.texture);
        TEST_ASSERT_EQUAL_PTR(fake_window(), preview.window);
        TEST_ASSERT_EQUAL_PTR(fake_renderer(), preview.renderer);
        for (size_t j = 0U; j < sizeof(source_storage); ++j) {
            TEST_ASSERT_EQUAL_HEX8(0, source_storage[j]);
        }
        if (stages[i] == 'L') {
            for (size_t j = 0U; j < sizeof(texture_storage); ++j) {
                TEST_ASSERT_EQUAL_HEX8(0xA5, texture_storage[j]);
            }
        }
        reset_fake();
        TEST_ASSERT_TRUE(preview_present_framebuffer(&preview, &fb));
        TEST_ASSERT_EQUAL_STRING("LUSBVD", fake.calls);
    }
}

static void test_wait_accepts_event_and_does_not_inspect_success_error_string(void) {

    fake.wait_event = true;
    fake.wait_error = true; // SDL may leave diagnostic text even when a call succeeds
    TEST_ASSERT_TRUE(preview_wait(650U));
    TEST_ASSERT_EQUAL_INT32(650, fake.timeout_ms);
    TEST_ASSERT_EQUAL_UINT(1, fake.error_clears);
    TEST_ASSERT_EQUAL_UINT(1, fake.waits);
    TEST_ASSERT_EQUAL_UINT(0, fake.error_reads);
    TEST_ASSERT_EQUAL_UINT(0, fake.log_count);
    TEST_ASSERT_EQUAL_STRING("cw", fake.calls);
}

static void test_wait_accepts_timeout_and_clears_stale_errors(void) {

    TEST_ASSERT_TRUE(preview_wait(1000U));
    TEST_ASSERT_EQUAL_INT32(1000, fake.timeout_ms);
    TEST_ASSERT_EQUAL_UINT(1, fake.error_clears);
    TEST_ASSERT_EQUAL_UINT(1, fake.error_reads);
    TEST_ASSERT_EQUAL_UINT(0, fake.log_count);
    TEST_ASSERT_TRUE(preview_wait(0U)); // nonblocking wait is allowed
    TEST_ASSERT_EQUAL_INT32(0, fake.timeout_ms);
    TEST_ASSERT_TRUE(preview_wait(INT32_MAX));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, fake.timeout_ms);
}

static void test_wait_rejects_timeout_outside_sdl_signed_range(void) {

    TEST_ASSERT_FALSE(preview_wait((uint32_t) INT32_MAX + 1U));
    TEST_ASSERT_FALSE(preview_wait(UINT32_MAX));
    TEST_ASSERT_EQUAL_UINT(0, fake.waits);
    TEST_ASSERT_EQUAL_UINT(0, fake.error_clears);
    TEST_ASSERT_EQUAL_UINT(0, fake.error_reads);
    TEST_ASSERT_EQUAL_UINT(2, fake.log_count);
    TEST_ASSERT_EQUAL_STRING("Preview wait timeout is too large", fake.log);
}

static void test_wait_logs_new_error_and_allows_a_later_retry(void) {

    fake.wait_error = true;
    TEST_ASSERT_FALSE(preview_wait(20U));
    TEST_ASSERT_EQUAL_STRING("Waiting for events failed: injected wait failure", fake.log);
    TEST_ASSERT_EQUAL_UINT(1, fake.log_count);
    TEST_ASSERT_EQUAL_UINT(1, fake.error_reads);
    fake.wait_error = false;
    TEST_ASSERT_TRUE(preview_wait(20U)); // the previous failure must not poison a normal timeout
    TEST_ASSERT_EQUAL_UINT(2, fake.waits);
    TEST_ASSERT_EQUAL_UINT(2, fake.error_clears);
    TEST_ASSERT_EQUAL_UINT(1, fake.log_count);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_wait_accepts_event_and_does_not_inspect_success_error_string);
    RUN_TEST(test_wait_accepts_timeout_and_clears_stale_errors);
    RUN_TEST(test_wait_rejects_timeout_outside_sdl_signed_range);
    RUN_TEST(test_wait_logs_new_error_and_allows_a_later_retry);
    RUN_TEST(test_init_rejects_null);
    RUN_TEST(test_init_preserves_existing_handles);
    RUN_TEST(test_init_succeeds);
    RUN_TEST(test_init_cleans_up_sdl_failure);
    RUN_TEST(test_init_cleans_up_creation_failure_and_can_retry);
    RUN_TEST(test_init_cleans_up_each_texture_failure_and_can_retry);
    RUN_TEST(test_shutdown_accepts_null);
    RUN_TEST(test_shutdown_handles_empty_state);
    RUN_TEST(test_shutdown_handles_window_only);
    RUN_TEST(test_shutdown_handles_renderer_only);
    RUN_TEST(test_shutdown_releases_in_order_and_is_repeatable);
    RUN_TEST(test_shutdown_releases_texture_before_renderer_and_is_repeatable);
    RUN_TEST(test_poll_rejects_null_outputs_without_consuming_events);
    RUN_TEST(test_poll_delivers_actions_in_order_before_close);
    RUN_TEST(test_poll_skips_repeats_and_key_up_then_resets_availability);
    RUN_TEST(test_poll_accepts_empty_queue);
    RUN_TEST(test_poll_drains_unrelated_events);
    RUN_TEST(test_poll_stops_at_quit);
    RUN_TEST(test_poll_stops_at_window_close);
    RUN_TEST(test_present_rejects_missing_handles);
    RUN_TEST(test_present_sets_opaque_black_and_reuses_state);
    RUN_TEST(test_present_stops_and_logs_each_failure);

    RUN_TEST(test_frame_rejects_invalid_inputs_before_lock);
    RUN_TEST(test_frame_expands_all_bits_preserves_source_and_pitch_padding);
    RUN_TEST(test_frame_rewrites_old_pixels_without_recreating_texture);
    RUN_TEST(test_frame_logs_failures_unlocks_and_allows_retry);

    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
