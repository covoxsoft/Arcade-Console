#pragma once

struct InputState {
    bool up, down, left, right, space, enter, ctrl, esc;
    int sliderVal;
};

extern InputState inputStates[4];
extern InputState prevInputStates[4];

#define inputState inputStates[0]
#define prevInputState prevInputStates[0]

void savePrevInput();

bool justPressedUp(int p = 0);
bool justPressedDown(int p = 0);
bool justPressedLeft(int p = 0);
bool justPressedRight(int p = 0);
bool justPressedSpace(int p = 0);
bool justPressedEnter(int p = 0);
bool justPressedCtrl(int p = 0);
bool justPressedEsc(int p = 0);

bool autoRepeatUp(int p = 0);
bool autoRepeatDown(int p = 0);
bool autoRepeatLeft(int p = 0);
bool autoRepeatRight(int p = 0);
