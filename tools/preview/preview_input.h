#ifndef GLASS_PREVIEW_INPUT_H
#define GLASS_PREVIEW_INPUT_H

#include <stdbool.h>
#include <SDL3/SDL_events.h>
#include "../../src/input/input.h"

bool preview_input_action(const SDL_Event *event, enum input_action *action); // translate one preview event into an input action

#endif
