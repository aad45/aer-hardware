/*
Name: aad
Description: host keyboard input translation contract tests
*/

#include "preview_input.h"
#include "unity.h"
#include <SDL3/SDL_keycode.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) {

    // each test owns its event and output
}

void tearDown(void) {

    // no SDL initialization or heap allocations
}

static void test_input_rejects_null_arguments(void) {

    SDL_Event event = {0};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_RIGHT;
    enum input_action action = INPUT_ACTION_MIC;
    TEST_ASSERT_FALSE(preview_input_action(NULL, &action));
    TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    TEST_ASSERT_FALSE(preview_input_action(&event, NULL));
    TEST_ASSERT_FALSE(preview_input_action(NULL, NULL));
}

static void test_input_maps_keys_without_changing_event(void) {

    const struct {
        SDL_Keycode key;
        enum input_action action;
    } cases[] = {
        {SDLK_RIGHT, INPUT_ACTION_NEXT},
        {SDLK_LEFT, INPUT_ACTION_BACK},
        {SDLK_RETURN, INPUT_ACTION_ENTER},
        {SDLK_KP_ENTER, INPUT_ACTION_ENTER},
        {SDLK_M, INPUT_ACTION_MIC}
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        SDL_Event event = {0};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = cases[i].key;
        unsigned char original[sizeof(event)];
        memcpy(original, &event, sizeof(event));
        enum input_action action = cases[i].action == INPUT_ACTION_MIC ? INPUT_ACTION_BACK : INPUT_ACTION_MIC;
        TEST_ASSERT_TRUE(preview_input_action(&event, &action));
        TEST_ASSERT_EQUAL_INT(cases[i].action, action);
        TEST_ASSERT_EQUAL_MEMORY(original, &event, sizeof(event));
    }
}

static void test_input_ignores_repeats_then_accepts_new_press(void) {

    const SDL_Keycode keys[] = {SDLK_RIGHT, SDLK_LEFT, SDLK_RETURN, SDLK_KP_ENTER, SDLK_M};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        SDL_Event event = {0};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = keys[i];
        event.key.repeat = true;
        enum input_action action = INPUT_ACTION_BACK;
        TEST_ASSERT_FALSE(preview_input_action(&event, &action));
        TEST_ASSERT_EQUAL_INT(INPUT_ACTION_BACK, action);
        event.key.repeat = false;
        TEST_ASSERT_TRUE(preview_input_action(&event, &action)); // rejection does not latch state
    }
}

static void test_input_ignores_other_event_types(void) {

    const Uint32 types[] = {SDL_EVENT_KEY_UP, SDL_EVENT_QUIT, SDL_EVENT_WINDOW_CLOSE_REQUESTED, SDL_EVENT_MOUSE_MOTION};
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i) {
        SDL_Event event = {0};
        event.key.key = SDLK_RIGHT;
        event.type = types[i];
        enum input_action action = INPUT_ACTION_ENTER;
        TEST_ASSERT_FALSE(preview_input_action(&event, &action));
        TEST_ASSERT_EQUAL_INT(INPUT_ACTION_ENTER, action);
    }
}

static void test_input_ignores_unmapped_keys(void) {

    const SDL_Keycode keys[] = {SDLK_UNKNOWN, SDLK_UP, SDLK_DOWN, SDLK_SPACE, SDLK_ESCAPE, SDLK_A};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        SDL_Event event = {0};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = keys[i];
        enum input_action action = INPUT_ACTION_NEXT;
        TEST_ASSERT_FALSE(preview_input_action(&event, &action));
        TEST_ASSERT_EQUAL_INT(INPUT_ACTION_NEXT, action);
    }
}

static void test_input_modifiers_do_not_change_mapping(void) {

    const SDL_Keymod modifiers[] = {SDL_KMOD_SHIFT, SDL_KMOD_CTRL, SDL_KMOD_ALT, SDL_KMOD_GUI, SDL_KMOD_CAPS};
    for (size_t i = 0; i < sizeof(modifiers) / sizeof(modifiers[0]); ++i) {
        SDL_Event event = {0};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDLK_M;
        event.key.mod = modifiers[i];
        enum input_action action = INPUT_ACTION_BACK;
        TEST_ASSERT_TRUE(preview_input_action(&event, &action));
        TEST_ASSERT_EQUAL_INT(INPUT_ACTION_MIC, action);
    }
}

int main(void) {

    UNITY_BEGIN();
    RUN_TEST(test_input_rejects_null_arguments);
    RUN_TEST(test_input_maps_keys_without_changing_event);
    RUN_TEST(test_input_ignores_repeats_then_accepts_new_press);
    RUN_TEST(test_input_ignores_other_event_types);
    RUN_TEST(test_input_ignores_unmapped_keys);
    RUN_TEST(test_input_modifiers_do_not_change_mapping);
    return UNITY_END() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
