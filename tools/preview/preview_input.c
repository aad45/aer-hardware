#include "preview_input.h"
#include <SDL3/SDL_keycode.h>

bool preview_input_action(const SDL_Event *event, enum input_action *action) {

    if (event == NULL || action == NULL) {
        return false; // missing event or output storage
    }

    if (event->type != SDL_EVENT_KEY_DOWN) {
        return false; // only handle key presses
    }

    if (event->key.repeat == true) {
        return false; // holding a key should not repeatedly trigger actions
    }

    switch (event->key.key) {
        case SDLK_RIGHT:
            *action = INPUT_ACTION_NEXT;
            break;

        case SDLK_LEFT:
            *action = INPUT_ACTION_BACK;
            break;

        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            *action = INPUT_ACTION_ENTER;
            break;

        case SDLK_M:
            *action = INPUT_ACTION_MIC;
            break;

        default:
            return false; // unrelated key; leave the output unchanged
    }

    return true; // the caller can now use the translated action
}
