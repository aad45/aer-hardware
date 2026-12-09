#ifndef GLASS_INPUT_H
#define GLASS_INPUT_H

enum input_action {
    INPUT_ACTION_NEXT, // move forward through pages or choices
    INPUT_ACTION_BACK, // move backward through pages or choices
    INPUT_ACTION_ENTER, // activate or confirm the current choice
    INPUT_ACTION_MIC // request microphone interaction
};

#endif