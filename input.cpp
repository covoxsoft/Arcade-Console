#include "input.h"

InputState inputState = {false, false, false, false, false, false, false, false};
InputState prevInputState = {false, false, false, false, false, false, false, false};

void savePrevInput() {
    prevInputState = inputState;
}

bool justPressedUp() { return inputState.up && !prevInputState.up; }
bool justPressedDown() { return inputState.down && !prevInputState.down; }
bool justPressedLeft() { return inputState.left && !prevInputState.left; }
bool justPressedRight() { return inputState.right && !prevInputState.right; }
bool justPressedSpace() { return inputState.space && !prevInputState.space; }
bool justPressedEnter() { return inputState.enter && !prevInputState.enter; }
bool justPressedCtrl() { return inputState.ctrl && !prevInputState.ctrl; }
bool justPressedEsc() { return inputState.esc && !prevInputState.esc; }
