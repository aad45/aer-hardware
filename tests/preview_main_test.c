/*
Name: aad
Date: Sep12/26
Description: preview entry point tests with controlled helper results
*/

#include "preview.h"
#include "preview_time.h"
#include "framebuffer.h"
#include "text_layout.h"
#include "font_8x8.h"
#include "unity.h"
#include "../src/ui/text_pager.h"
#include "../src/ui/status_bar.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int glass_preview_main(int argc, char **argv); // actual main, renamed only in the test build

static int window_token;
static int renderer_token;
static int texture_token;
static const uint8_t sample_page[20][12] = {
    [0] = {0x00, 0x00, 0x0C, 0xCF, 0xEF, 0x0F, 0x03, 0x80, 0x0C, 0x63, 0x8F, 0xCF},
    [1] = {0x0C, 0xC6, 0x26, 0x06, 0x06, 0xC0, 0x0C, 0x66, 0xC6, 0x66, 0x06, 0xC0},
    [2] = {0x0C, 0xC6, 0x86, 0x06, 0x0C, 0x60, 0x0C, 0x6C, 0x66, 0x66, 0x06, 0x60},
    [3] = {0x0F, 0xC7, 0x86, 0x06, 0x0C, 0x60, 0x0D, 0x6C, 0x67, 0xC6, 0x06, 0x60},
    [4] = {0x0C, 0xC6, 0x86, 0x26, 0x2C, 0x60, 0x0F, 0xEC, 0x66, 0xC6, 0x26, 0x60},
    [5] = {0x0C, 0xC6, 0x26, 0x66, 0x66, 0xC0, 0x0E, 0xE6, 0xC6, 0x66, 0x66, 0xC0},
    [6] = {0x0C, 0xCF, 0xEF, 0xEF, 0xE3, 0x80, 0x0C, 0x63, 0x8E, 0x6F, 0xEF, 0x80},
    [7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    [12] = {0x00, 0x00, 0x0F, 0xCC, 0xC7, 0x87, 0x80, 0x07, 0x87, 0x80, 0x00, 0x00},
    [13] = {0x00, 0x00, 0x0B, 0x4C, 0xC3, 0x0C, 0xC0, 0x03, 0x0C, 0xC0, 0x00, 0x00},
    [14] = {0x00, 0x00, 0x03, 0x0C, 0xC3, 0x0E, 0x00, 0x03, 0x0E, 0x00, 0x00, 0x00},
    [15] = {0x00, 0x00, 0x03, 0x0F, 0xC3, 0x07, 0x00, 0x03, 0x07, 0x00, 0x00, 0x00},
    [16] = {0x00, 0x00, 0x03, 0x0C, 0xC3, 0x01, 0xC0, 0x03, 0x01, 0xC0, 0x00, 0x00},
    [17] = {0x00, 0x00, 0x03, 0x0C, 0xC3, 0x0C, 0xC0, 0x03, 0x0C, 0xC0, 0x00, 0x00},
    [18] = {0x00, 0x00, 0x07, 0x8C, 0xC7, 0x87, 0x80, 0x07, 0x87, 0x80, 0x00, 0x00},
    [19] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
}; // centered first-page line offsets: 4 and 20 pixels; gap rows remain zero
static struct {
    struct preview *owner;
    struct framebuffer *frame;
    uint8_t *pixels;
    char fail_graphics;
    char calls[256];
    struct text_pager *pager;
    const char *text;
    char fail_pager;
    int events[32];
    size_t event_count;
    size_t event_index;
    size_t drawn_offset;
    size_t presented_offsets[16];
    unsigned int draws;
    unsigned int clears;
    unsigned int fail_draw;
    unsigned int clock_draws;
    unsigned int fail_clock_draw;
    unsigned int time_reads;
    unsigned int fail_time_read;
    uint8_t times[16][2];
    size_t time_count;
    uint8_t sampled_hour;
    uint8_t sampled_minute;
    char log[128];
    size_t call_count;
    unsigned int frames;
    unsigned int polls;
    unsigned int presents;
    unsigned int waits;
    unsigned int fail_present;
    bool fail_init;
    bool fail_wait;
} fake;

static void record_call(char call) {

    TEST_ASSERT_LESS_THAN_size_t(sizeof(fake.calls) - 1U, fake.call_count);
    fake.calls[fake.call_count++] = call;
    fake.calls[fake.call_count] = '\0'; // bounded trace also catches a runaway loop
}

void setUp(void) {

    memset(&fake, 0, sizeof(fake));
}

void tearDown(void) {

    fake.owner = NULL; // never dereference main's local descriptors after it returns
    fake.frame = NULL;
    fake.pixels = NULL;
    fake.pager = NULL;
    fake.text = NULL;
}

int framebuffer_init(struct framebuffer *fb, uint8_t *pixels, size_t capacity, uint16_t width, uint16_t height) {

    record_call('F');
    TEST_ASSERT_NOT_NULL(fb);
    TEST_ASSERT_NOT_NULL(pixels);
    TEST_ASSERT_EQUAL_size_t(28000U, capacity);
    TEST_ASSERT_EQUAL_UINT16(640, width);
    TEST_ASSERT_EQUAL_UINT16(350, height);
    if (fake.fail_graphics == 'F') {
        return -71; // controlled error for entry-point propagation
    }
    fake.frame = fb;
    fake.pixels = pixels;
    *fb = (struct framebuffer){pixels, capacity, width, height, 80};
    memset(pixels, 0xA5, capacity); // force main to call clear even on repeated entry
    return 0;
}

int framebuffer_clear(struct framebuffer *fb) {

    record_call('C');
    ++fake.clears;
    TEST_ASSERT_EQUAL_PTR(fake.frame, fb);
    if (fake.fail_graphics == 'C') {
        return -72;
    }
    memset(fb->pixels, 0, fb->buffer_size);
    return 0;
}

int text_draw_page(struct framebuffer *fb, const struct text_box *box, const struct bitmap_font *font, const char *text,
    size_t length, uint16_t line_gap, enum text_alignment alignment, struct text_page *page) {

    record_call('X');
    ++fake.draws;
    TEST_ASSERT_NOT_NULL(page);
    TEST_ASSERT_EQUAL_size_t(0, page->consumed);
    TEST_ASSERT_EQUAL_UINT16(0, page->metrics.width);
    TEST_ASSERT_EQUAL_UINT16(0, page->metrics.height);
    TEST_ASSERT_EQUAL_UINT16(0, page->metrics.line_count);
    TEST_ASSERT_EQUAL_PTR(fake.frame, fb);
    TEST_ASSERT_NOT_NULL(box);
    TEST_ASSERT_EQUAL_UINT16(272, box->x);
    TEST_ASSERT_EQUAL_UINT16(165, box->y);
    TEST_ASSERT_EQUAL_UINT16(96, box->width);
    TEST_ASSERT_EQUAL_UINT16(20, box->height);
    TEST_ASSERT_EQUAL_UINT16(4, line_gap);
    TEST_ASSERT_EQUAL_INT(TEXT_ALIGN_CENTER, alignment);
    TEST_ASSERT_EQUAL_PTR(&font_8x8, font);
    TEST_ASSERT_NOT_NULL(text);
    TEST_ASSERT_EQUAL_PTR(fake.text + fake.pager->offset, text);
    TEST_ASSERT_EQUAL_size_t(25U - fake.pager->offset, length);
    TEST_ASSERT_EQUAL_MEMORY(&"HELLO WORLD THIS IS GLASS"[fake.pager->offset], text, length);
    for (size_t i = 0U; i < 28000U; ++i) {
        TEST_ASSERT_EQUAL_HEX8(0, fb->pixels[i]); // clear happened before setting the sample
    }
    if (fake.fail_graphics == 'X' || fake.draws == fake.fail_draw) {
        return -73;
    }
    // Entry fixture only; actual page rendering is exercised by text_layout_test.
    fake.drawn_offset = fake.pager->offset;
    if (fake.drawn_offset == 0U) {
        for (size_t row = 0U; row < 20U; ++row) {
            memcpy(fb->pixels + (165U + row) * 80U + 34U, sample_page[row], 12);
        }
    }
    else {
        fb->pixels[165U * 80U + 37U] = 0x5A; // distinct second-page marker; glyphs tested by layout suite
    }
    *page = fake.pager->page;
    return 0;
}

int status_bar_draw_clock(struct framebuffer *fb, uint8_t hour, uint8_t minute) {

    record_call('K');
    ++fake.clock_draws;
    TEST_ASSERT_EQUAL_PTR(fake.frame, fb);
    TEST_ASSERT_EQUAL_UINT8(fake.sampled_hour, hour);
    TEST_ASSERT_EQUAL_UINT8(fake.sampled_minute, minute);
    TEST_ASSERT_EQUAL_UINT(fake.draws, fake.clock_draws); // each completed page rebuild also draws the clock
    TEST_ASSERT_EQUAL_HEX8(0, fb->pixels[20U * 80U + 61U]); // old status pixels were cleared
    fb->pixels[20U * 80U + 61U] = 0x3C; // entry marker only; status_bar_test checks actual glyphs
    if (fake.clock_draws == fake.fail_clock_draw) {
        return -77; // even a partially changed frame must not be presented
    }
    return 0;
}

int text_pager_init(struct text_pager *pager, const struct bitmap_font *font, const char *text, size_t length, uint16_t max_width, uint16_t max_height, uint16_t line_gap) {

    record_call('G');
    TEST_ASSERT_NOT_NULL(pager);
    TEST_ASSERT_EQUAL_PTR(&font_8x8, font);
    TEST_ASSERT_EQUAL_STRING("HELLO WORLD THIS IS GLASS", text);
    TEST_ASSERT_EQUAL_size_t(25, length);
    TEST_ASSERT_EQUAL_UINT16(96, max_width);
    TEST_ASSERT_EQUAL_UINT16(20, max_height);
    TEST_ASSERT_EQUAL_UINT16(4, line_gap);
    if (fake.fail_pager == 'G') {
        return -74;
    }
    *pager = (struct text_pager){font, text, length, max_width, max_height, line_gap, 0, {20, {88, 20, 2}}};
    fake.pager = pager;
    fake.text = text;
    return 0;
}

int text_pager_next(struct text_pager *pager) {

    record_call('N');
    TEST_ASSERT_EQUAL_PTR(fake.pager, pager);
    if (fake.fail_pager == 'N') {
        return -75; // same preserve-on-failure contract as the actual pager
    }
    pager->offset = 20U;
    pager->page = (struct text_page){5, {40, 8, 1}};
    return 0;
}

int text_pager_back(struct text_pager *pager) {

    record_call('B');
    TEST_ASSERT_EQUAL_PTR(fake.pager, pager);
    if (fake.fail_pager == 'B') {
        return -76;
    }
    pager->offset = 0U;
    pager->page = (struct text_page){20, {88, 20, 2}};
    return 0;
}

bool preview_init(struct preview *preview) {

    record_call('I');
    TEST_ASSERT_NOT_NULL(preview);
    TEST_ASSERT_NULL(preview->window);
    TEST_ASSERT_NULL(preview->renderer);
    TEST_ASSERT_NULL(preview->texture);

    if (fake.fail_init == true) {
        return false; // real helper owns its failed-init cleanup and logging
    }

    fake.owner = preview;
    preview->window = (SDL_Window *)&window_token;
    preview->renderer = (SDL_Renderer *)&renderer_token;
    preview->texture = (SDL_Texture *)&texture_token;
    return true;
}

bool preview_poll_events(enum input_action *action, bool *has_action) {

    record_call('P');
    TEST_ASSERT_NOT_NULL(action);
    TEST_ASSERT_NOT_NULL(has_action);
    *has_action = false;
    if (fake.event_count != 0U) {
        TEST_ASSERT_LESS_THAN_size_t(fake.event_count, fake.event_index);
        int event = fake.events[fake.event_index++];
        if (event >= 0) {
            *action = (enum input_action) event;
            *has_action = true;
        }
        return event != -2; // -1 ends a poll batch, -2 requests close
    }
    return fake.polls++ < fake.frames; // default: idle batches followed by close
}

bool preview_present_framebuffer(struct preview *preview, const struct framebuffer *fb) {

    record_call('D');
    TEST_ASSERT_EQUAL_PTR(fake.frame, fb);
    TEST_ASSERT_EQUAL_PTR(fake.pixels, fb->pixels);
    TEST_ASSERT_EQUAL_size_t(28000U, fb->buffer_size);
    TEST_ASSERT_EQUAL_UINT16(640, fb->width);
    TEST_ASSERT_EQUAL_UINT16(350, fb->height);
    TEST_ASSERT_EQUAL_UINT16(80, fb->stride);
    for (size_t i = 0U; i < 28000U; ++i) {
        size_t row = i / 80U;
        size_t byte = i % 80U;
        uint8_t expected = 0;
        if (fake.drawn_offset == 0U && row >= 165U && row <= 184U && byte >= 34U && byte <= 45U) {
            expected = sample_page[row - 165U][byte - 34U];
        }
        if (fake.drawn_offset == 20U && i == 165U * 80U + 37U) {
            expected = 0x5A;
        }
        if (i == 20U * 80U + 61U) {
            expected = 0x3C; // clock must survive both first-frame and navigation redraws
        }
        TEST_ASSERT_EQUAL_HEX8(expected, fb->pixels[i]);
    }
    TEST_ASSERT_LESS_THAN_UINT(16U, fake.presents);
    fake.presented_offsets[fake.presents] = fake.drawn_offset;
    TEST_ASSERT_EQUAL_PTR(fake.owner, preview);
    TEST_ASSERT_EQUAL_PTR(&window_token, preview->window);
    TEST_ASSERT_EQUAL_PTR(&renderer_token, preview->renderer);
    TEST_ASSERT_EQUAL_PTR(&texture_token, preview->texture);
    ++fake.presents;
    return fake.presents != fake.fail_present;
}

bool preview_get_local_time(uint8_t *hour, uint8_t *minute) {

    record_call('T');
    TEST_ASSERT_NOT_NULL(hour);
    TEST_ASSERT_NOT_NULL(minute);
    ++fake.time_reads;
    if (fake.time_reads == fake.fail_time_read) {
        SDL_Log("Reading system time failed: injected time failure");
        return false; // production adapter preserves outputs and owns its diagnostic
    }
    size_t index = fake.time_reads - 1U;
    if (fake.time_count != 0U) {
        TEST_ASSERT_LESS_THAN_size_t(fake.time_count, index);
        fake.sampled_hour = fake.times[index][0];
        fake.sampled_minute = fake.times[index][1];
    }
    else {
        fake.sampled_hour = 9U;
        fake.sampled_minute = 41U;
    }
    *hour = fake.sampled_hour;
    *minute = fake.sampled_minute;
    return true;
}

bool preview_wait(uint32_t timeout_ms) {

    record_call('W');
    TEST_ASSERT_EQUAL_UINT32(1000U, timeout_ms);
    ++fake.waits;
    if (fake.fail_wait == true) {
        SDL_Log("Waiting for events failed: injected wait failure");
        return false; // wait helper owns its diagnostic; main must not log twice
    }
    return true;
}

void SDLCALL SDL_Log(const char *format, ...) {

    record_call('L');
    va_list args;
    va_start(args, format);
    vsnprintf(fake.log, sizeof(fake.log), format, args);
    va_end(args);
}

void preview_shutdown(struct preview *preview) {

    record_call('S');
    TEST_ASSERT_EQUAL_PTR(fake.owner, preview);
    TEST_ASSERT_NOT_NULL(preview);
    TEST_ASSERT_EQUAL_PTR(&window_token, preview->window);
    TEST_ASSERT_EQUAL_PTR(&renderer_token, preview->renderer);
    preview->window = NULL;
    preview->renderer = NULL;
    TEST_ASSERT_EQUAL_PTR(&texture_token, preview->texture);
    preview->texture = NULL;
    fake.owner = NULL;
}

static void test_main_returns_failure_when_init_fails(void) {

    fake.fail_init = true;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGI", fake.calls); // no polling, duplicate logging or shutdown
}

static void test_main_closes_before_first_frame(void) {

    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPS", fake.calls);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_presents_waits_and_closes(void) {

    fake.frames = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.waits);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_repeats_event_cycles(void) {

    fake.frames = 3U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPTDWPTDWPS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT(3U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(3U, fake.waits);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_cleans_up_after_present_failure(void) {

    fake.frames = 1U;
    fake.fail_present = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDS", fake.calls); // no wait after a failed frame
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_logs_wait_failure_before_cleanup(void) {

    fake.frames = 1U;
    fake.fail_wait = true;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWLS", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Waiting for events failed: injected wait failure", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_fails_after_an_earlier_successful_frame(void) {

    fake.frames = 3U;
    fake.fail_present = 2U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPTDS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.waits);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_stops_before_sdl_on_framebuffer_init_error(void) {

    fake.fail_graphics = 'F';
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FL", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Framebuffer initialization failed: -71", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_cleans_up_on_framebuffer_clear_error(void) {

    fake.frames = 1U;
    fake.fail_graphics = 'C';
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCLS", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Framebuffer clearing failed: -72", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_cleans_up_on_page_error(void) {

    fake.frames = 1U;
    fake.fail_graphics = 'X';
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXLS", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Page drawing failed: -73", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_resets_static_pixels_for_a_second_session(void) {

    fake.frames = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    uint8_t *first_pixels = fake.pixels; // static array remains live after main returns
    memset(first_pixels, 0xFF, 28000U);
    setUp();
    fake.frames = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_PTR(first_pixels, fake.pixels);
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPS", fake.calls);
}

static void script_events(const int *events, size_t count) {

    TEST_ASSERT_LESS_OR_EQUAL_size_t(32U, count);
    memcpy(fake.events, events, count * sizeof(*events));
    fake.event_count = count;
}

static void test_main_stops_before_sdl_on_pager_init_error(void) {

    fake.fail_pager = 'G';
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGL", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Pager initialization failed: -74", fake.log);
}

static void test_main_navigates_forward_and_back_with_clean_frames(void) {

    const int events[] = {-1, INPUT_ACTION_NEXT, -1, INPUT_ACTION_BACK, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(3, fake.draws);
    TEST_ASSERT_EQUAL_UINT(3, fake.clears);
    TEST_ASSERT_EQUAL_UINT(3, fake.waits);
    TEST_ASSERT_EQUAL_size_t(0, fake.presented_offsets[0]);
    TEST_ASSERT_EQUAL_size_t(20, fake.presented_offsets[1]);
    TEST_ASSERT_EQUAL_size_t(0, fake.presented_offsets[2]);
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPNPTCXKDWPBPTCXKDWPS", fake.calls);
}

static void test_main_drains_queued_actions_before_waiting(void) {

    const int events[] = {INPUT_ACTION_NEXT, INPUT_ACTION_BACK, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPNPBPTCXKDWPS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1, fake.draws);
    TEST_ASSERT_EQUAL_size_t(0, fake.presented_offsets[0]);
}

static void test_main_endpoint_actions_do_not_rebuild_pixels(void) {

    const int events[] = {-1, INPUT_ACTION_BACK, -1, INPUT_ACTION_NEXT, -1, INPUT_ACTION_NEXT, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(2, fake.draws);
    TEST_ASSERT_EQUAL_UINT(2, fake.clears);
    TEST_ASSERT_EQUAL_UINT(2, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT(4, fake.presents);
    TEST_ASSERT_EQUAL_size_t(0, fake.presented_offsets[1]);
    TEST_ASSERT_EQUAL_size_t(20, fake.presented_offsets[3]);
}

static void test_main_enter_and_mic_leave_page_unchanged(void) {

    const int events[] = {-1, INPUT_ACTION_ENTER, INPUT_ACTION_MIC, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(1, fake.draws);
    TEST_ASSERT_EQUAL_UINT(2, fake.presents);
    TEST_ASSERT_NULL(strchr(fake.calls, 'N'));
    TEST_ASSERT_NULL(strchr(fake.calls, 'B'));
}

static void test_main_navigation_errors_preserve_display_and_keep_running(void) {

    const int next_events[] = {-1, INPUT_ACTION_NEXT, -1, -2};
    script_events(next_events, sizeof(next_events) / sizeof(next_events[0]));
    fake.fail_pager = 'N';
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("Page navigation failed: -75", fake.log);
    TEST_ASSERT_EQUAL_UINT(1, fake.draws);
    TEST_ASSERT_EQUAL_size_t(0, fake.presented_offsets[1]);

    setUp();
    const int back_events[] = {INPUT_ACTION_NEXT, -1, INPUT_ACTION_BACK, -1, -2};
    script_events(back_events, sizeof(back_events) / sizeof(back_events[0]));
    fake.fail_pager = 'B';
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("Page navigation failed: -76", fake.log);
    TEST_ASSERT_EQUAL_UINT(1, fake.draws);
    TEST_ASSERT_EQUAL_size_t(20, fake.presented_offsets[1]);
}

static void test_main_failed_redraw_is_not_presented(void) {

    const int events[] = {-1, INPUT_ACTION_NEXT, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    fake.fail_draw = 2U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(2, fake.draws);
    TEST_ASSERT_EQUAL_UINT(1, fake.presents);
    TEST_ASSERT_EQUAL_UINT(1, fake.waits);
    TEST_ASSERT_EQUAL_STRING("Page drawing failed: -73", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_cleans_up_on_initial_clock_draw_error(void) {

    fake.frames = 1U;
    fake.fail_clock_draw = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKLS", fake.calls);
    TEST_ASSERT_EQUAL_STRING("Clock drawing failed: -77", fake.log);
    TEST_ASSERT_EQUAL_UINT(0U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(0U, fake.waits);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_failed_clock_redraw_is_not_presented(void) {

    const int events[] = {-1, INPUT_ACTION_NEXT, -1, -2};
    script_events(events, sizeof(events) / sizeof(events[0]));
    fake.fail_clock_draw = 2U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(2U, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT(1U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(1U, fake.waits);
    TEST_ASSERT_EQUAL_STRING("Clock drawing failed: -77", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_cleans_up_when_initial_time_read_fails(void) {

    fake.frames = 1U;
    fake.fail_time_read = 1U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTLS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(0U, fake.clears);
    TEST_ASSERT_EQUAL_UINT(0U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(0U, fake.waits);
    TEST_ASSERT_EQUAL_STRING("Reading system time failed: injected time failure", fake.log);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_later_time_failure_does_not_draw_or_present(void) {

    fake.frames = 2U;
    fake.fail_time_read = 2U;
    TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPTLS", fake.calls);
    TEST_ASSERT_EQUAL_UINT(1U, fake.draws);
    TEST_ASSERT_EQUAL_UINT(1U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(1U, fake.waits);
    TEST_ASSERT_NULL(fake.owner);
}

static void test_main_minute_change_redraws_without_input(void) {

    const uint8_t times[][2] = {{9U, 41U}, {9U, 41U}, {9U, 42U}};
    memcpy(fake.times, times, sizeof(times));
    fake.time_count = 3U;
    fake.frames = 3U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(3U, fake.time_reads);
    TEST_ASSERT_EQUAL_UINT(3U, fake.waits);
    TEST_ASSERT_EQUAL_UINT(2U, fake.draws);
    TEST_ASSERT_EQUAL_UINT(2U, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT8(42U, fake.sampled_minute);
    TEST_ASSERT_EQUAL_STRING("FGIPTCXKDWPTDWPTCXKDWPS", fake.calls);
}

static void test_main_hour_change_with_same_minute_redraws(void) {

    const uint8_t times[][2] = {{9U, 41U}, {10U, 41U}};
    memcpy(fake.times, times, sizeof(times));
    fake.time_count = 2U;
    fake.frames = 2U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(2U, fake.draws);
    TEST_ASSERT_EQUAL_UINT(2U, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT8(10U, fake.sampled_hour);
}

static void test_main_midnight_and_backward_corrections_redraw(void) {

    const uint8_t times[][2] = {{23U, 59U}, {0U, 0U}, {23U, 59U}};
    memcpy(fake.times, times, sizeof(times));
    fake.time_count = 3U;
    fake.frames = 3U;
    TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, glass_preview_main(0, NULL));
    TEST_ASSERT_EQUAL_UINT(3U, fake.draws);
    TEST_ASSERT_EQUAL_UINT(3U, fake.clock_draws);
    TEST_ASSERT_EQUAL_UINT(3U, fake.presents);
    TEST_ASSERT_EQUAL_UINT(3U, fake.waits);
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_main_returns_failure_when_init_fails);
    RUN_TEST(test_main_closes_before_first_frame);
    RUN_TEST(test_main_presents_waits_and_closes);
    RUN_TEST(test_main_repeats_event_cycles);
    RUN_TEST(test_main_cleans_up_after_present_failure);
    RUN_TEST(test_main_logs_wait_failure_before_cleanup);
    RUN_TEST(test_main_fails_after_an_earlier_successful_frame);

    RUN_TEST(test_main_stops_before_sdl_on_framebuffer_init_error);
    RUN_TEST(test_main_cleans_up_on_framebuffer_clear_error);
    RUN_TEST(test_main_cleans_up_on_page_error);
    RUN_TEST(test_main_resets_static_pixels_for_a_second_session);

    RUN_TEST(test_main_stops_before_sdl_on_pager_init_error);
    RUN_TEST(test_main_navigates_forward_and_back_with_clean_frames);
    RUN_TEST(test_main_drains_queued_actions_before_waiting);
    RUN_TEST(test_main_endpoint_actions_do_not_rebuild_pixels);
    RUN_TEST(test_main_enter_and_mic_leave_page_unchanged);
    RUN_TEST(test_main_navigation_errors_preserve_display_and_keep_running);
    RUN_TEST(test_main_failed_redraw_is_not_presented);
    RUN_TEST(test_main_cleans_up_on_initial_clock_draw_error);
    RUN_TEST(test_main_failed_clock_redraw_is_not_presented);
    RUN_TEST(test_main_cleans_up_when_initial_time_read_fails);
    RUN_TEST(test_main_later_time_failure_does_not_draw_or_present);
    RUN_TEST(test_main_minute_change_redraws_without_input);
    RUN_TEST(test_main_hour_change_with_same_minute_redraws);
    RUN_TEST(test_main_midnight_and_backward_corrections_redraw);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
