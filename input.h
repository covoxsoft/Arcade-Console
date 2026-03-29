#pragma once

struct InputState {
    bool up, down, left, right, space, enter, ctrl, esc;
    int sliderVal;
};

extern InputState inputState;
extern InputState prevInputState;

void savePrevInput();

bool justPressedUp();
bool justPressedDown();
bool justPressedLeft();
bool justPressedRight();
bool justPressedSpace();
bool justPressedEnter();
bool justPressedCtrl();
bool justPressedEsc();
